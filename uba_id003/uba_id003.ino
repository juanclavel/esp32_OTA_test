// uba_id003.ino - ESP32 como host de un validador JCM UBA-10 por ID-003
//
// Conexión (ver README.md):
//   ESP32 GPIO17 (TX2) -> adaptador -> RXD del UBA
//   ESP32 GPIO16 (RX2) <- adaptador <- TXD del UBA
//   GND común. El UBA se alimenta aparte (normalmente 12 V).
//
// Monitor serie USB a 115200. Comandos de prueba (terminar con Enter):
//   on     habilitar aceptación de billetes
//   off    inhibir aceptación
//   reset  enviar RESET al UBA
//   ver    pedir versión / moneda
//   auto   aceptar automáticamente los billetes en escrow (por defecto)
//   manual preguntar: en escrow escribir "s" (stack) o "r" (devolver)

#include "id003.h"
using namespace id003;

// ---------------- Configuración ----------------
const int UBA_RX_PIN = 16;
const int UBA_TX_PIN = 17;
const unsigned long POLL_MS = 200;        // intervalo de sondeo
const unsigned long RESP_TIMEOUT_MS = 300;

// Valor de cada denominación (códigos 0x61..0x68). Depende de la moneda
// configurada en el UBA: escribe "ver" para verla y ajusta esta tabla.
// 0 = desconocido (se imprime solo el código).
const int DENOM_VALUE[8] = {0, 0, 0, 0, 0, 0, 0, 0};

// Máscara de denominaciones deshabilitadas (bit a 1 = rechazar).
const uint8_t DENOM_DISABLE_MASK[2] = {0x00, 0x00};

// ---------------- Estado ----------------
HardwareSerial &uba = Serial2;
Parser parser;

bool wantEnabled = true;     // queremos aceptar billetes
bool autoStack = true;       // aceptar automáticamente en escrow
bool configured = false;     // ajustes enviados tras el reset
bool creditPending = false;  // escrow aceptado, esperando VEND VALID
uint8_t escrowCode = 0;
char manualDecision = 0;     // 's' / 'r' en modo manual
uint8_t lastStatus = 0xFF;
unsigned long lastPoll = 0;
unsigned long lastRx = 0;
long totalCredit = 0;
bool linkUp = false;

// ---------------- Bajo nivel ----------------
void printHex(const uint8_t *p, size_t n) {
  for (size_t i = 0; i < n; i++) Serial.printf("%02X ", p[i]);
}

void sendFrame(uint8_t cmd, const uint8_t *data = nullptr, size_t len = 0) {
  uint8_t f[MAX_FRAME];
  size_t n = buildFrame(cmd, data, len, f, sizeof(f));
  while (uba.available()) uba.read();  // descartar basura antigua
  parser.reset();
  uba.write(f, n);
  uba.flush();
}

// Espera una trama válida. true si llegó antes del timeout.
bool waitFrame(unsigned long timeout = RESP_TIMEOUT_MS) {
  unsigned long t0 = millis();
  while (millis() - t0 < timeout) {
    while (uba.available()) {
      if (parser.feed((uint8_t)uba.read())) {
        lastRx = millis();
        return true;
      }
    }
    delay(1);
  }
  return false;
}

// Envía un comando y espera respuesta (un reintento).
bool transact(uint8_t cmd, const uint8_t *data = nullptr, size_t len = 0) {
  for (int intento = 0; intento < 2; intento++) {
    sendFrame(cmd, data, len);
    if (waitFrame()) return true;
  }
  return false;
}

// Los comandos de ajuste se confirman con un eco del mismo comando.
bool setting(uint8_t cmd, const uint8_t *data, size_t len, const char *name) {
  if (transact(cmd, data, len) && parser.cmd() == cmd) {
    Serial.printf("  ajuste %s OK\n", name);
    return true;
  }
  Serial.printf("  ajuste %s FALLO\n", name);
  return false;
}

// Los comandos de operación se confirman con ACK (0x50).
bool operation(uint8_t cmd, const char *name) {
  if (transact(cmd) && parser.cmd() == CMD_ACK) return true;
  Serial.printf("  %s sin ACK\n", name);
  return false;
}

// ---------------- Alto nivel ----------------
void sendInhibit(bool inhibit) {
  uint8_t v = inhibit ? 0x01 : 0x00;
  setting(CMD_SET_INHIBIT, &v, 1, inhibit ? "INHIBIT=1" : "INHIBIT=0");
}

void configure() {
  Serial.println("Enviando ajustes...");
  uint8_t sec[2] = {0x00, 0x00};
  uint8_t zero = 0x00;
  uint8_t opt[2] = {0x00, 0x00};
  bool ok = setting(CMD_SET_DENOM, DENOM_DISABLE_MASK, 2, "denominaciones");
  ok &= setting(CMD_SET_SECURITY, sec, 2, "seguridad");
  ok &= setting(CMD_SET_COMM, &zero, 1, "modo polling");
  ok &= setting(CMD_SET_DIR, &zero, 1, "direccion");
  ok &= setting(CMD_SET_OPTFUNC, opt, 2, "funciones opcionales");
  sendInhibit(!wantEnabled);
  configured = ok;
}

void requestVersion() {
  if (transact(CMD_VERSION_REQ) && parser.cmd() == CMD_VERSION_REQ) {
    Serial.print("Version UBA: ");
    for (size_t i = 0; i < parser.dataLen(); i++) Serial.write(parser.data()[i]);
    Serial.println();
  } else {
    Serial.println("Sin respuesta a peticion de version");
  }
}

void doReset() {
  Serial.println("RESET -> UBA");
  configured = false;
  creditPending = false;
  if (operation(CMD_RESET, "RESET")) Serial.println("  RESET aceptado");
}

void stackOrReturn(bool accept) {
  if (accept) {
    if (operation(CMD_STACK1, "STACK-1")) {
      creditPending = true;
      Serial.println("  -> STACK-1 (aceptar)");
    }
  } else {
    if (operation(CMD_RETURN, "RETURN")) Serial.println("  -> RETURN (devolver)");
  }
}

// Modo manual: retener el billete (HOLD) hasta que el usuario decida.
void manualStep() {
  if (manualDecision) {
    bool accept = (manualDecision == 's');
    manualDecision = 0;
    stackOrReturn(accept);
  } else {
    operation(CMD_HOLD, "HOLD");  // cada HOLD alarga la retención
  }
}

void onEscrow(uint8_t code) {
  int idx = code - 0x61;
  int value = (idx >= 0 && idx < 8) ? DENOM_VALUE[idx] : 0;
  Serial.printf("Billete en ESCROW: codigo 0x%02X", code);
  if (value) Serial.printf(" (valor %d)", value);
  Serial.println();
  escrowCode = code;

  if (autoStack) {
    stackOrReturn(true);
  } else {
    Serial.println("  Escribe 's' para aceptar o 'r' para devolver");
    manualStep();
  }
}

void onVendValid() {
  // ACK obligatorio; el UBA repite VEND VALID hasta recibirlo.
  sendFrame(CMD_ACK);
  if (creditPending) {  // dar crédito una sola vez por billete
    creditPending = false;
    int idx = escrowCode - 0x61;
    int value = (idx >= 0 && idx < 8) ? DENOM_VALUE[idx] : 0;
    totalCredit += value;
    Serial.printf(">>> CREDITO: billete 0x%02X valor %d  | total %ld\n",
                  escrowCode, value, totalCredit);
  }
}

void handleStatus() {
  uint8_t st = parser.cmd();
  const uint8_t *d = parser.data();
  size_t dl = parser.dataLen();

  if (st != lastStatus) {
    Serial.printf("Estado: 0x%02X %s", st, statusName(st));
    if (dl) { Serial.print("  datos: "); printHex(d, dl); }
    Serial.println();
    lastStatus = st;
  }

  switch (st) {
    case ST_POWER_UP:
    case ST_POWER_UP_ACC:
    case ST_POWER_UP_STK:
      doReset();
      break;

    case ST_INITIALIZE:
    case ST_DISABLED:
      if (!configured) configure();
      else if (st == ST_DISABLED && wantEnabled) sendInhibit(false);
      break;

    case ST_IDLING:
      if (!configured) configure();
      else if (!wantEnabled) sendInhibit(true);
      break;

    case ST_ESCROW:
      if (dl) onEscrow(d[0]);
      break;

    case ST_VEND_VALID:
      onVendValid();
      break;

    case ST_HOLDING:
      if (!autoStack) manualStep();
      else stackOrReturn(true);
      break;

    case ST_REJECTING:  // el motivo ya se imprimió arriba
    case ST_RETURNING:
      creditPending = false;
      break;

    case ST_COMM_ERROR:
    case ST_INVALID_CMD:
      break;

    default:
      break;
  }
}

void poll() {
  if (transact(CMD_STATUS_REQ)) {
    if (!linkUp) { Serial.println("Comunicacion con UBA OK"); linkUp = true; }
    handleStatus();
  } else if (linkUp || lastStatus == 0xFF) {
    Serial.println("UBA no responde (revisa cableado, 9600 8E1, alimentacion)");
    linkUp = false;
    lastStatus = 0xFE;
    configured = false;
  }
}

void handleConsole() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') { line += c; continue; }
    line.trim();
    line.toLowerCase();
    if (line == "on")          { wantEnabled = true;  sendInhibit(false); }
    else if (line == "off")    { wantEnabled = false; sendInhibit(true); }
    else if (line == "reset")  doReset();
    else if (line == "ver")    requestVersion();
    else if (line == "auto")   { autoStack = true;  Serial.println("Modo auto"); }
    else if (line == "manual") { autoStack = false; Serial.println("Modo manual"); }
    else if (line == "s" || line == "r") manualDecision = line[0];
    else if (line.length())    Serial.println("Comandos: on off reset ver auto manual s r");
    line = "";
  }
}

void setup() {
  Serial.begin(115200);
  uba.begin(9600, SERIAL_8E1, UBA_RX_PIN, UBA_TX_PIN);  // ID-003: 9600 8E1
  delay(500);
  Serial.println("\nHost ID-003 para UBA-10");
  requestVersion();
}

void loop() {
  handleConsole();
  if (millis() - lastPoll >= POLL_MS) {
    lastPoll = millis();
    poll();
  }
}

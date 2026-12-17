/*
  Challenge Arena · Pregunta Rápida
  Dos pulsadores tipo "buzzer" con ESP32-S3.

  El ESP32 decide quién pulsó primero (interrupciones + micros()), así el
  retraso del USB o de la computadora no afecta la justicia del juego.
  Se comunica con la página web (pregunta_rapida.html) por USB serie, 115200 baudios.

  Conexión (ver README.md):
    Botón 1  -> GPIO 4  y GND     LED 1 -> GPIO 6 -> resistencia 220 Ω -> GND
    Botón 2  -> GPIO 5  y GND     LED 2 -> GPIO 7 -> resistencia 220 Ω -> GND
    Zumbador pasivo (opcional) -> GPIO 15 y GND

  Protocolo (una orden por línea):
    PC -> ESP32
      ARM        abre ambos botones
      ARM 1      abre solo el botón 1   (rebote: el otro equipo ya falló)
      ARM 2      abre solo el botón 2
      RESET      cierra los botones y apaga los LEDs
      PING       responde PONG
    ESP32 -> PC
      HELLO BUZZER 1.0
      STATE IDLE | ARMED <máscara> | LOCKED
      WIN <n>          el botón n pulsó primero
      LATE <n> <us>    el otro botón llegó <us> microsegundos después
      EARLY <n>        botón n pulsado con los botones cerrados (anticipación)
      PONG

  Si no recibe ninguna orden en los primeros 5 s, entra en "modo prueba":
  se abre solo, enciende el LED del ganador 3 s y vuelve a abrirse.
*/

#include <Arduino.h>

// ---------- Pines (cámbialos si tu placa lo requiere) ----------
const uint8_t BTN_PIN[2] = {4, 5};
const uint8_t LED_PIN[2] = {6, 7};
#define USE_BUZZER 1
const uint8_t BUZZER_PIN = 15;

// ---------- Ajustes ----------
const uint32_t DEBOUNCE_US     = 30000;  // ignora rebotes del mismo botón durante 30 ms
const uint32_t EARLY_REPEAT_MS = 400;    // no repetir EARLY del mismo botón más seguido
const uint32_t TEST_MODE_WAIT_MS = 5000;
const char *FW_VERSION = "1.0";

// ---------- Estado compartido con las interrupciones ----------
enum State : uint8_t { ST_IDLE, ST_ARMED, ST_LOCKED };
enum EventKind : uint8_t { EV_WIN, EV_LATE, EV_EARLY };

struct Event {
  uint8_t btn;
  uint8_t kind;
  uint32_t value;  // para LATE: microsegundos detrás del ganador
};

volatile uint8_t state = ST_IDLE;
volatile uint8_t armedMask = 0;     // bit0 = botón 1, bit1 = botón 2
volatile int8_t winner = -1;
volatile uint32_t winTime = 0;
volatile bool lateReported = false;
volatile uint32_t lastEdge[2] = {0, 0};

const uint8_t QSIZE = 16;
volatile Event queue[QSIZE];
volatile uint8_t qHead = 0, qTail = 0;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static inline void IRAM_ATTR pushEvent(uint8_t btn, uint8_t kind, uint32_t value) {
  uint8_t next = (qHead + 1) % QSIZE;
  if (next == qTail) return;  // cola llena: se descarta
  queue[qHead].btn = btn;
  queue[qHead].kind = kind;
  queue[qHead].value = value;
  qHead = next;
}

static void IRAM_ATTR handlePress(uint8_t i) {
  uint32_t t = micros();
  portENTER_CRITICAL_ISR(&mux);
  if ((uint32_t)(t - lastEdge[i]) >= DEBOUNCE_US) {
    lastEdge[i] = t;
    if (state == ST_ARMED && (armedMask & (1 << i))) {
      state = ST_LOCKED;
      winner = i;
      winTime = t;
      lateReported = false;
      pushEvent(i, EV_WIN, 0);
    } else if (state == ST_LOCKED && winner >= 0 && i != (uint8_t)winner && !lateReported) {
      lateReported = true;
      pushEvent(i, EV_LATE, t - winTime);
    } else if (state == ST_IDLE) {
      pushEvent(i, EV_EARLY, 0);
    }
  }
  portEXIT_CRITICAL_ISR(&mux);
}

void IRAM_ATTR isrBtn0() { handlePress(0); }
void IRAM_ATTR isrBtn1() { handlePress(1); }

// ---------- Utilidades ----------
bool testMode = false;
bool gotCommand = false;
uint32_t lockedAtMs = 0;
uint32_t lastEarlyMs[2] = {0, 0};
String rxLine;

void beep(uint16_t freq, uint16_t ms) {
#if USE_BUZZER
  tone(BUZZER_PIN, freq, ms);
#endif
}

void sendState() {
  portENTER_CRITICAL(&mux);
  uint8_t s = state, m = armedMask;
  portEXIT_CRITICAL(&mux);
  if (s == ST_IDLE) Serial.println("STATE IDLE");
  else if (s == ST_ARMED) { Serial.print("STATE ARMED "); Serial.println(m); }
  else Serial.println("STATE LOCKED");
}

void arm(uint8_t mask) {
  portENTER_CRITICAL(&mux);
  winner = -1;
  lateReported = false;
  armedMask = mask;
  state = ST_ARMED;
  qHead = qTail = 0;  // descarta eventos viejos
  portEXIT_CRITICAL(&mux);
  sendState();
}

void resetAll() {
  portENTER_CRITICAL(&mux);
  state = ST_IDLE;
  armedMask = 0;
  winner = -1;
  qHead = qTail = 0;
  portEXIT_CRITICAL(&mux);
  sendState();
}

void updateLeds() {
  portENTER_CRITICAL(&mux);
  uint8_t s = state, m = armedMask;
  int8_t w = winner;
  portEXIT_CRITICAL(&mux);
  uint32_t now = millis();
  for (uint8_t i = 0; i < 2; i++) {
    bool on = false;
    if (s == ST_ARMED) {
      on = (m & (1 << i)) && ((now / 500) % 2 == 0);    // parpadeo lento: listo para pulsar
    } else if (s == ST_LOCKED && w == i) {
      on = (now - lockedAtMs < 1000) ? ((now / 80) % 2 == 0) : true;  // parpadeo rápido y luego fijo
    }
    digitalWrite(LED_PIN[i], on ? HIGH : LOW);
  }
}

void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;
  if (!gotCommand) {
    gotCommand = true;
    testMode = false;
  }
  if (cmd == "ARM") arm(0b11);
  else if (cmd == "ARM 1") arm(0b01);
  else if (cmd == "ARM 2") arm(0b10);
  else if (cmd == "RESET") resetAll();
  else if (cmd == "PING") Serial.println("PONG");
  else if (cmd == "STATE") sendState();
  else if (cmd == "HELLO") { Serial.print("HELLO BUZZER "); Serial.println(FW_VERSION); sendState(); }
  else { Serial.print("ERR "); Serial.println(cmd); }
}

// ---------- Programa principal ----------
void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 2; i++) {
    pinMode(BTN_PIN[i], INPUT_PULLUP);
    pinMode(LED_PIN[i], OUTPUT);
    digitalWrite(LED_PIN[i], LOW);
  }
#if USE_BUZZER
  pinMode(BUZZER_PIN, OUTPUT);
#endif
  attachInterrupt(digitalPinToInterrupt(BTN_PIN[0]), isrBtn0, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN[1]), isrBtn1, FALLING);

  // Saludo con los LEDs
  for (uint8_t k = 0; k < 2; k++) {
    digitalWrite(LED_PIN[0], HIGH); delay(120); digitalWrite(LED_PIN[0], LOW);
    digitalWrite(LED_PIN[1], HIGH); delay(120); digitalWrite(LED_PIN[1], LOW);
  }
  Serial.print("HELLO BUZZER ");
  Serial.println(FW_VERSION);
  sendState();
}

void loop() {
  // 1) Órdenes desde la PC
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      handleCommand(rxLine);
      rxLine = "";
    } else if (rxLine.length() < 32) {
      rxLine += c;
    }
  }

  // 2) Modo prueba si nadie se conecta
  if (!gotCommand && !testMode && millis() > TEST_MODE_WAIT_MS) {
    testMode = true;
    Serial.println("INFO modo prueba: sin PC, los botones se abren solos");
    arm(0b11);
  }

  // 3) Eventos de los botones
  while (true) {
    Event ev;
    bool has = false;
    portENTER_CRITICAL(&mux);
    if (qTail != qHead) {
      ev.btn = queue[qTail].btn;
      ev.kind = queue[qTail].kind;
      ev.value = queue[qTail].value;
      qTail = (qTail + 1) % QSIZE;
      has = true;
    }
    portEXIT_CRITICAL(&mux);
    if (!has) break;

    uint8_t n = ev.btn + 1;
    if (ev.kind == EV_WIN) {
      lockedAtMs = millis();
      Serial.print("WIN ");
      Serial.println(n);
      beep(ev.btn == 0 ? 880 : 660, 250);
    } else if (ev.kind == EV_LATE) {
      Serial.print("LATE ");
      Serial.print(n);
      Serial.print(' ');
      Serial.println(ev.value);
    } else if (ev.kind == EV_EARLY) {
      uint32_t now = millis();
      if (now - lastEarlyMs[ev.btn] >= EARLY_REPEAT_MS) {
        lastEarlyMs[ev.btn] = now;
        Serial.print("EARLY ");
        Serial.println(n);
      }
    }
  }

  // 4) En modo prueba, se vuelve a abrir solo tras 3 s
  if (testMode && state == ST_LOCKED && millis() - lockedAtMs > 3000) {
    arm(0b11);
  }

  updateLeds();
}

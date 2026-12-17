/*
  Challenge Arena · Botones para los retos (KinCony S3 · ESP32-S3 + W5500)

  Hasta 4 pulsadores conectados a las entradas A1..A4 para tres juegos:
    - Pregunta Rápida : quién pulsa primero responde.
    - 10 segundos     : cada jugador arranca y detiene su propio cronómetro
                        (también "Memoria de tiempo" y "Tiempo aleatorio").
    - Reflejos        : reaccionar cuando se encienden los LEDs / la pantalla se pone verde.

  Todas las mediciones de tiempo se hacen aquí, así el retraso de la red, de la
  computadora o del proyector no afecta los resultados.

  Conexión por red (puerto Ethernet):
    - La placa sirve la página del juego:  http://arena.local/  (o http://<IP>/)
    - La página habla con la placa por WebSocket en  ws://<IP>/ws
  También funciona por USB serie (115200) con el mismo protocolo.

  Conexión de los botones (ver README.md):
    Cada botón entre el borne 3V3 y su entrada:  A1 (GPIO7)  A2 (GPIO6)  A3 (GPIO5)  A4 (GPIO4)
    Los puentes (jumpers) de A1..A4 deben estar en modo voltaje (0-5 V), no 4-20 mA.
    Las entradas se leen con el ADC cada 0,5 ms y se calibran al encender: no pulses
    ningún botón durante los primeros 2 segundos.

  LEDs y zumbador opcionales en el conector P1 (GPIO libres):
    LED 1..4 -> GPIO10, GPIO11, GPIO12, GPIO13 (cada uno con resistencia de 220 Ω a GND)
    Zumbador pasivo -> GPIO14

  Protocolo (una orden por línea). <m> es una máscara de jugadores:
  1 = J1, 2 = J2, 4 = J3, 8 = J4 (se suman; 15 = los cuatro). Si se omite, son todos.
    PC -> placa
      ARM [m]                    Pregunta Rápida: abre los botones de la máscara
      TIMER [m]                  10 segundos: 1.ª pulsación arranca, 2.ª detiene
      REFLEX <min> <max> [m]     Reflejos: espera aleatoria entre min y max ms y luego GO
      RESET                      cierra todo y apaga los LEDs
      PING | STATE | HELLO | RAW | CAL   diagnóstico (RAW = lecturas del ADC, CAL = recalibrar)
    placa -> PC
      HELLO BUZZER <versión> <número de botones>
      STATE IDLE | ARMED <m> | LOCKED | TIMER <m> | REFLEX <m>
      WIN <n>          el jugador n pulsó primero
      LATE <n> <us>    el jugador n llegó <us> microsegundos después del ganador
      EARLY <n>        pulsó con los botones cerrados
      TSTART <n>       arrancó su cronómetro
      TSTOP <n> <us>   lo detuvo; <us> = tiempo medido
      GO               Reflejos: ¡ya!
      FALSE <n>        Reflejos: se anticipó (intento nulo)
      REACT <n> <us>   Reflejos: tiempo de reacción
      PONG | RAW ... | INFO ...

  Requiere: soporte "esp32" de Espressif versión 3.x y las bibliotecas
  "Async TCP" y "ESP Async WebServer" (de ESP32Async).
*/

#include <Arduino.h>
#include <ETH.h>
#include <SPI.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include "esp_timer.h"
#include "page_gz.h"   // página web comprimida (se genera con tools/embed_page.py)
#include "kincony_s3_pins.h"   // mapa completo de pines de la placa

// ---------- Botones: entradas A1..A4 ----------
const uint8_t NBTN = 4;
const uint8_t BTN_PIN[NBTN] = {ANALOG_A1, ANALOG_A2, ANALOG_A3, ANALOG_A4};
const int PRESS_DELTA   = 600;    // sobre la lectura en reposo (0..4095) para considerar "pulsado"
const int RELEASE_DELTA = 300;    // por debajo de esto vuelve a "suelto" (histéresis)
const uint32_t SAMPLE_US = 500;   // periodo de muestreo del ADC

// ---------- LEDs y zumbador (opcionales, conector P1) ----------
const int8_t LED_PIN[NBTN] = {FREE_GPIO10, FREE_GPIO11, FREE_GPIO12, FREE_GPIO13};   // pon -1 si no usas LED en ese jugador
#define USE_BUZZER 1
const uint8_t BUZZER_PIN = FREE_GPIO14;

// ---------- Ethernet W5500 de la KinCony S3 ----------
#define ETH_TYPE ETH_PHY_W5500
#define ETH_ADDR 1
#define ETH_CS   ETH_CS_PIN
#define ETH_IRQ  ETH_INT_PIN
#define ETH_RST  ETH_RST_PIN
#define ETH_SCK  ETH_CLK_PIN
#define ETH_MISO ETH_MISO_PIN
#define ETH_MOSI ETH_MOSI_PIN
const char *HOSTNAME = "arena";   // http://arena.local/

// IP fija (opcional). Con 0 se usa DHCP (el router asigna la IP).
#define USE_STATIC_IP 0
IPAddress STATIC_IP(192, 168, 1, 50);
IPAddress STATIC_GW(192, 168, 1, 1);
IPAddress STATIC_MASK(255, 255, 255, 0);
IPAddress STATIC_DNS(192, 168, 1, 1);

// ---------- Ajustes ----------
const uint32_t DEBOUNCE_US       = 30000;   // tras un cambio, se ignoran cambios durante 30 ms
const uint32_t MIN_TIMER_US      = 200000;  // 10 segundos: no se puede detener antes de 0,2 s
const uint32_t EARLY_REPEAT_MS   = 400;
const uint32_t TEST_MODE_WAIT_MS = 8000;
const char *FW_VERSION = "2.0";
const uint8_t ALL_MASK = (1 << NBTN) - 1;

// ---------- Estado compartido con el muestreo ----------
enum Mode : uint8_t { M_BUZZER, M_TIMER, M_REFLEX };
enum State : uint8_t { ST_IDLE, ST_ARMED, ST_LOCKED };              // Pregunta Rápida
enum PState : uint8_t { P_WAIT, P_RUNNING, P_DONE, P_FALSE };       // 10 segundos y Reflejos
enum RPhase : uint8_t { R_OFF, R_WAIT, R_GO };                      // Reflejos
enum EventKind : uint8_t { EV_WIN, EV_LATE, EV_EARLY, EV_TSTART, EV_TSTOP, EV_FALSE, EV_REACT };

struct Event {
  uint8_t btn;
  uint8_t kind;
  uint32_t value;  // microsegundos (LATE, TSTOP, REACT)
};

volatile uint8_t mode = M_BUZZER;
volatile uint8_t mask = 0;

volatile uint8_t state = ST_IDLE;
volatile int8_t winner = -1;
volatile uint32_t winTime = 0;
volatile uint8_t lateMask = 0;

volatile uint8_t pState[NBTN];
volatile uint32_t pStart[NBTN];
volatile uint8_t rPhase = R_OFF;
volatile uint32_t goTime = 0;

// Lectura de botones
volatile int baseline[NBTN];
volatile int lastRaw[NBTN];
volatile bool pressed[NBTN];
volatile uint32_t lastChange[NBTN];
volatile bool sampling = false;

const uint8_t QSIZE = 32;
volatile Event queue[QSIZE];
volatile uint8_t qHead = 0, qTail = 0;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// Órdenes que llegan por la red (se procesan en loop)
struct CmdMsg { char s[48]; };
QueueHandle_t cmdQueue;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

static inline void pushEvent(uint8_t btn, uint8_t kind, uint32_t value) {
  uint8_t next = (qHead + 1) % QSIZE;
  if (next == qTail) return;  // cola llena: se descarta
  queue[qHead].btn = btn;
  queue[qHead].kind = kind;
  queue[qHead].value = value;
  qHead = next;
}

// Se llama (con la sección crítica tomada) cuando el botón i pasa a "pulsado".
static void onPress(uint8_t i, uint32_t t) {
  uint8_t bit = 1 << i;
  switch (mode) {
    case M_BUZZER:
      if (state == ST_ARMED && (mask & bit)) {
        state = ST_LOCKED;
        winner = i;
        winTime = t;
        lateMask = bit;
        pushEvent(i, EV_WIN, 0);
      } else if (state == ST_LOCKED && !(lateMask & bit) && (mask & bit)) {
        lateMask |= bit;
        pushEvent(i, EV_LATE, t - winTime);
      } else if (state == ST_IDLE) {
        pushEvent(i, EV_EARLY, 0);
      }
      break;

    case M_TIMER:
      if (!(mask & bit)) break;
      if (pState[i] == P_WAIT) {
        pState[i] = P_RUNNING;
        pStart[i] = t;
        pushEvent(i, EV_TSTART, 0);
      } else if (pState[i] == P_RUNNING && (uint32_t)(t - pStart[i]) >= MIN_TIMER_US) {
        pState[i] = P_DONE;
        pushEvent(i, EV_TSTOP, t - pStart[i]);
      }
      break;

    case M_REFLEX:
      if (!(mask & bit) || pState[i] != P_WAIT) break;
      if (rPhase == R_WAIT) {
        pState[i] = P_FALSE;
        pushEvent(i, EV_FALSE, 0);
      } else if (rPhase == R_GO) {
        pState[i] = P_DONE;
        pushEvent(i, EV_REACT, t - goTime);
      }
      break;
  }
}

// Muestreo periódico (tarea de esp_timer, cada 0,5 ms)
static void sampleButtons(void *) {
  if (!sampling) return;
  for (uint8_t i = 0; i < NBTN; i++) {
    int raw = analogRead(BTN_PIN[i]);
    uint32_t t = micros();
    lastRaw[i] = raw;
    bool now = pressed[i] ? (raw > baseline[i] + RELEASE_DELTA) : (raw > baseline[i] + PRESS_DELTA);
    if (now != pressed[i] && (uint32_t)(t - lastChange[i]) >= DEBOUNCE_US) {
      portENTER_CRITICAL(&mux);
      pressed[i] = now;
      lastChange[i] = t;
      if (now) onPress(i, t);
      portEXIT_CRITICAL(&mux);
    }
  }
}

void calibrate() {
  sampling = false;
  delay(5);
  for (uint8_t i = 0; i < NBTN; i++) {
    long sum = 0;
    for (int k = 0; k < 32; k++) { sum += analogRead(BTN_PIN[i]); delay(2); }
    baseline[i] = sum / 32;
    pressed[i] = false;
    lastChange[i] = micros();
  }
  sampling = true;
}

// ---------- Salida a USB y a la red ----------
void out(const String &line) {
  Serial.println(line);
  ws.textAll(line);
}

// ---------- Utilidades ----------
bool testMode = false;
bool gotCommand = false;
bool mdnsPending = false;
uint32_t lockedAtMs = 0;
uint32_t goAtMs = 0;
uint32_t lastEarlyMs[NBTN];
String rxLine;

void beep(uint16_t freq, uint16_t ms) {
#if USE_BUZZER
  tone(BUZZER_PIN, freq, ms);
#endif
}

String stateLine() {
  portENTER_CRITICAL(&mux);
  uint8_t md = mode, s = state, m = mask;
  portEXIT_CRITICAL(&mux);
  if (md == M_TIMER) return "STATE TIMER " + String(m);
  if (md == M_REFLEX) return "STATE REFLEX " + String(m);
  if (s == ST_IDLE) return "STATE IDLE";
  if (s == ST_ARMED) return "STATE ARMED " + String(m);
  return "STATE LOCKED";
}

String helloLine() { return String("HELLO BUZZER ") + FW_VERSION + " " + NBTN; }

// Deja todo cerrado. Llamar con la sección crítica tomada.
void clearAllLocked() {
  mode = M_BUZZER;
  state = ST_IDLE;
  mask = 0;
  winner = -1;
  lateMask = 0;
  rPhase = R_OFF;
  for (uint8_t i = 0; i < NBTN; i++) pState[i] = P_WAIT;
  qHead = 0;  // descarta eventos viejos
  qTail = 0;
}

void resetAll() {
  portENTER_CRITICAL(&mux);
  clearAllLocked();
  portEXIT_CRITICAL(&mux);
  out(stateLine());
}

void armBuzzer(uint8_t m) {
  portENTER_CRITICAL(&mux);
  clearAllLocked();
  mask = m;
  state = ST_ARMED;
  portEXIT_CRITICAL(&mux);
  out(stateLine());
}

void startTimer(uint8_t m) {
  portENTER_CRITICAL(&mux);
  clearAllLocked();
  mode = M_TIMER;
  mask = m;
  portEXIT_CRITICAL(&mux);
  out(stateLine());
}

void startReflex(uint32_t minMs, uint32_t maxMs, uint8_t m) {
  if (maxMs < minMs) maxMs = minMs;
  uint32_t wait = minMs + (esp_random() % (maxMs - minMs + 1));
  portENTER_CRITICAL(&mux);
  clearAllLocked();
  mode = M_REFLEX;
  mask = m;
  rPhase = R_WAIT;
  portEXIT_CRITICAL(&mux);
  goAtMs = millis() + wait;
  out(stateLine());
}

uint8_t parseMask(const String &arg, uint8_t def) {
  long v = arg.toInt();
  if (v >= 1 && v <= ALL_MASK) return (uint8_t)v;
  return def;
}

void updateLeds() {
  portENTER_CRITICAL(&mux);
  uint8_t md = mode, s = state, m = mask, rp = rPhase;
  uint8_t ps[NBTN];
  for (uint8_t i = 0; i < NBTN; i++) ps[i] = pState[i];
  int8_t w = winner;
  portEXIT_CRITICAL(&mux);
  uint32_t now = millis();
  bool slow = (now / 500) % 2 == 0;
  bool fast = (now / 80) % 2 == 0;
  for (uint8_t i = 0; i < NBTN; i++) {
    if (LED_PIN[i] < 0) continue;
    bool in = m & (1 << i);
    bool on = false;
    if (md == M_BUZZER) {
      if (s == ST_ARMED) on = in && slow;                                     // listo para pulsar
      else if (s == ST_LOCKED && w == i) on = (now - lockedAtMs < 1000) ? fast : true;
    } else if (md == M_TIMER) {
      if (in && ps[i] == P_WAIT) on = slow;                                   // listo para arrancar
      else if (ps[i] == P_RUNNING) on = true;                                 // contando
    } else if (md == M_REFLEX) {
      if (ps[i] == P_FALSE) on = fast;                                        // se anticipó
      else if (in && rp == R_GO) on = true;                                   // ¡ya!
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
  int sp = cmd.indexOf(' ');
  String word = sp < 0 ? cmd : cmd.substring(0, sp);
  String args = sp < 0 ? "" : cmd.substring(sp + 1);
  args.trim();

  if (word == "ARM") armBuzzer(parseMask(args, ALL_MASK));
  else if (word == "TIMER") startTimer(parseMask(args, ALL_MASK));
  else if (word == "REFLEX") {
    unsigned long mn = 2000, mx = 6000, m = ALL_MASK;
    sscanf(args.c_str(), "%lu %lu %lu", &mn, &mx, &m);
    if (mn > 60000) mn = 60000;
    if (mx > 60000) mx = 60000;
    startReflex(mn, mx, (m >= 1 && m <= ALL_MASK) ? m : ALL_MASK);
  }
  else if (word == "RESET") resetAll();
  else if (word == "PING") out("PONG");
  else if (word == "STATE") out(stateLine());
  else if (word == "HELLO") { out(helloLine()); out(stateLine()); }
  else if (word == "CAL") { calibrate(); out("INFO calibrado"); }
  else if (word == "RAW") {
    String s = "RAW";
    for (uint8_t i = 0; i < NBTN; i++) s += " " + String(lastRaw[i]) + "/" + String(baseline[i]);
    out(s);
  }
  else out("ERR " + cmd);
}

// ---------- Red ----------
void onNetEvent(arduino_event_id_t event, arduino_event_info_t info) {
  switch (event) {
    case ARDUINO_EVENT_ETH_START:     ETH.setHostname(HOSTNAME); break;
    case ARDUINO_EVENT_ETH_CONNECTED: Serial.println("INFO cable de red conectado"); break;
    case ARDUINO_EVENT_ETH_GOT_IP:    mdnsPending = true; break;
    case ARDUINO_EVENT_ETH_DISCONNECTED: Serial.println("INFO cable de red desconectado"); break;
    default: break;
  }
}

void onWsEvent(AsyncWebSocket *, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    client->text(helloLine());
  } else if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo *)arg;
    if (!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT) return;
    CmdMsg msg;
    size_t n = 0;
    for (size_t k = 0; k <= len; k++) {
      char c = k < len ? (char)data[k] : '\n';
      if (c == '\n' || c == '\r') {
        if (n) { msg.s[n] = 0; xQueueSend(cmdQueue, &msg, 0); n = 0; }
      } else if (n < sizeof(msg.s) - 1) {
        msg.s[n++] = c;
      }
    }
  }
}

void setupNetwork() {
  Network.onEvent(onNetEvent);
  ETH.begin(ETH_TYPE, ETH_ADDR, ETH_CS, ETH_IRQ, ETH_RST, SPI2_HOST, ETH_SCK, ETH_MISO, ETH_MOSI);
#if USE_STATIC_IP
  ETH.config(STATIC_IP, STATIC_GW, STATIC_MASK, STATIC_DNS);
#endif
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
    AsyncWebServerResponse *res = req->beginResponse(200, "text/html", PAGE_GZ, PAGE_GZ_LEN);
    res->addHeader("Content-Encoding", "gzip");
    res->addHeader("Cache-Control", "no-cache");
    req->send(res);
  });
  server.onNotFound([](AsyncWebServerRequest *req) { req->redirect("/"); });
  server.begin();
}

// ---------- Programa principal ----------
void setup() {
  Serial.begin(115200);
  cmdQueue = xQueueCreate(16, sizeof(CmdMsg));
  for (uint8_t i = 0; i < NBTN; i++) {
    pState[i] = P_WAIT;
    lastEarlyMs[i] = 0;
    pinMode(BTN_PIN[i], INPUT);
    if (LED_PIN[i] >= 0) { pinMode(LED_PIN[i], OUTPUT); digitalWrite(LED_PIN[i], LOW); }
  }
  analogReadResolution(12);
#if USE_BUZZER
  pinMode(BUZZER_PIN, OUTPUT);
#endif

  // Saludo con los LEDs (y tiempo para que nadie toque los botones)
  for (uint8_t i = 0; i < NBTN; i++) {
    if (LED_PIN[i] < 0) continue;
    digitalWrite(LED_PIN[i], HIGH); delay(150); digitalWrite(LED_PIN[i], LOW);
  }
  calibrate();

  esp_timer_create_args_t args = {};
  args.callback = &sampleButtons;
  args.name = "botones";
  esp_timer_handle_t timer;
  esp_timer_create(&args, &timer);
  esp_timer_start_periodic(timer, SAMPLE_US);

  setupNetwork();

  out(helloLine());
  Serial.print("INFO reposo de A1..A4:");
  for (uint8_t i = 0; i < NBTN; i++) { Serial.print(' '); Serial.print(baseline[i]); }
  Serial.println();
  out(stateLine());
}

void loop() {
  // 1) Órdenes por USB
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      handleCommand(rxLine);
      rxLine = "";
    } else if (rxLine.length() < 47) {
      rxLine += c;
    }
  }
  // 2) Órdenes por la red
  CmdMsg msg;
  while (xQueueReceive(cmdQueue, &msg, 0) == pdTRUE) handleCommand(String(msg.s));

  // 3) Red lista: anunciar http://arena.local/
  if (mdnsPending) {
    mdnsPending = false;
    if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
    out("INFO red lista: abre http://" + ETH.localIP().toString() + "/  o  http://" + HOSTNAME + ".local/");
  }

  // 4) Modo prueba si nadie se conecta
  if (!gotCommand && !testMode && millis() > TEST_MODE_WAIT_MS) {
    testMode = true;
    out("INFO modo prueba: sin aplicación, los botones se abren solos");
    armBuzzer(ALL_MASK);
  }

  // 5) Reflejos: ¿llegó el momento de encender los LEDs?
  if (rPhase == R_WAIT && (int32_t)(millis() - goAtMs) >= 0) {
    bool still;
    portENTER_CRITICAL(&mux);
    still = (mode == M_REFLEX && rPhase == R_WAIT);
    if (still) {
      for (uint8_t i = 0; i < NBTN; i++) {
        if (LED_PIN[i] < 0) continue;
        bool on = (mask & (1 << i)) && pState[i] == P_WAIT;
        digitalWrite(LED_PIN[i], on ? HIGH : LOW);   // se encienden justo en el instante medido
      }
      goTime = micros();
      rPhase = R_GO;
    }
    portEXIT_CRITICAL(&mux);
    if (still) out("GO");
  }

  // 6) Eventos de los botones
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

    String n = String(ev.btn + 1);
    switch (ev.kind) {
      case EV_WIN:
        lockedAtMs = millis();
        out("WIN " + n);
        beep(600 + 120 * ev.btn, 250);
        break;
      case EV_LATE:   out("LATE " + n + " " + String(ev.value)); break;
      case EV_EARLY: {
        uint32_t now = millis();
        if (now - lastEarlyMs[ev.btn] >= EARLY_REPEAT_MS) {
          lastEarlyMs[ev.btn] = now;
          out("EARLY " + n);
        }
        break;
      }
      case EV_TSTART: out("TSTART " + n); break;
      case EV_TSTOP:  out("TSTOP " + n + " " + String(ev.value)); break;
      case EV_FALSE:  out("FALSE " + n); beep(150, 300); break;
      case EV_REACT:  out("REACT " + n + " " + String(ev.value)); break;
    }
  }

  // 7) En modo prueba, se vuelve a abrir solo tras 3 s
  if (testMode && mode == M_BUZZER && state == ST_LOCKED && millis() - lockedAtMs > 3000) {
    armBuzzer(ALL_MASK);
  }

  updateLeds();
  ws.cleanupClients();
  delay(1);
}

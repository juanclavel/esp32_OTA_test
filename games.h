// Juegos por WiFi: el ESP32 sirve una página web y cada jugador entra
// desde el navegador de su móvil (http://familia.local o la IP del monitor serie).
//
// Este archivo tiene lo común (jugadores, puntos, récords, servidor web) y
// cada juego está en su propio game_*.h.
#pragma once

#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

namespace games {

WebServer server(80);
Preferences prefs;

enum Game { G_FAMILIA, G_REFLEJOS, G_MORSE, G_NUMERO, G_TRES, G_TRIVIA, G_MELODIA, G_SIMON, G_ESQUIVAR, G_COUNT };
const char *GAME_IDS[G_COUNT] = {"familia", "reflejos", "morse", "numero", "tres",
                                 "trivia", "melodia", "simon", "esquivar"};
const int MENU = -1;
int mode = MENU;

// ---------- Jugadores ----------
const int MAX_PLAYERS = 12;
const int MAX_NAME_LEN = 16;

struct Player {
  String id;
  String name;
  int pts[G_COUNT];
};
Player players[MAX_PLAYERS];
int playerCount = 0;

int findPlayer(const String &id) {
  for (int i = 0; i < playerCount; i++)
    if (players[i].id == id) return i;
  return -1;
}

int playerFromRequest() { return findPlayer(server.arg("id")); }

void award(int p, Game g) {
  if (p >= 0 && p < playerCount) players[p].pts[g]++;
}

// ---------- Récords (se guardan en la flash y sobreviven a reinicios) ----------
struct Record {
  const char *key;
  bool lowerIsBetter;
  long value;  // 0 = sin récord
  String name;
};
enum { REC_REFLEJOS, REC_SIMON, REC_ESQUIVAR, REC_COUNT };
Record records[REC_COUNT] = {
  {"reflejos", true, 0, ""},
  {"simon", false, 0, ""},
  {"esquivar", false, 0, ""},
};

void loadRecords() {
  prefs.begin("juegos", false);
  for (auto &r : records) {
    r.value = prefs.getLong((String(r.key) + "_v").c_str(), 0);
    r.name = prefs.getString((String(r.key) + "_n").c_str(), "");
  }
}

bool submitRecord(int idx, long value, const String &name) {
  Record &r = records[idx];
  bool better = r.value == 0 || (r.lowerIsBetter ? value < r.value : value > r.value);
  if (!better) return false;
  r.value = value;
  r.name = name;
  prefs.putLong((String(r.key) + "_v").c_str(), value);
  prefs.putString((String(r.key) + "_n").c_str(), name);
  return true;
}

// ---------- Utilidades ----------

// Minúsculas, sin acentos, sin signos y con un solo espacio entre palabras.
String normalize(const String &in) {
  String out;
  bool pendingSpace = false;
  for (size_t i = 0; i < in.length(); i++) {
    uint8_t c = in[i];
    char r = 0;
    if (c == 0xC3 && i + 1 < in.length()) {
      uint8_t d = in[++i];
      if (d < 0xA0) d += 0x20;  // mayúscula -> minúscula (Latin-1)
      if (d >= 0xA0 && d <= 0xA5) r = 'a';
      else if (d == 0xA7) r = 'c';
      else if (d >= 0xA8 && d <= 0xAB) r = 'e';
      else if (d >= 0xAC && d <= 0xAF) r = 'i';
      else if (d == 0xB1) r = 'n';
      else if (d >= 0xB2 && d <= 0xB6) r = 'o';
      else if (d >= 0xB9 && d <= 0xBC) r = 'u';
      else if (d == 0xBD || d == 0xBF) r = 'y';
    } else if (isalnum(c)) {
      r = tolower(c);
    } else if (c == ' ' || c == '-' || c == '.' || c == '\'' || c == '\t') {
      if (out.length() > 0) pendingSpace = true;
      continue;
    }
    if (r) {
      if (pendingSpace) out += ' ';
      pendingSpace = false;
      out += r;
    }
  }
  return out;
}

String jsonStr(const String &s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o + "\"";
}

const char *jsonBool(bool b) { return b ? "true" : "false"; }

void sendJson(const String &body) { server.send(200, "application/json", body); }

void sendResult(bool ok, const String &msg) {
  sendJson(String("{\"ok\":") + jsonBool(ok) + ",\"msg\":" + jsonStr(msg) + "}");
}

// Comprueba que quien llama es un jugador y que su juego está activo.
int requirePlayer(Game g) {
  int p = playerFromRequest();
  if (p < 0) sendResult(false, "Primero escribe tu nombre");
  else if (mode != g) { sendResult(false, "Ese juego ya no está activo"); p = -1; }
  return p;
}

void shuffle(int *a, int n) {
  for (int i = n - 1; i > 0; i--) {
    int k = random(i + 1);
    int t = a[i]; a[i] = a[k]; a[k] = t;
  }
}

// Rondas con fase de pregunta (con o sin límite de tiempo) y fase de respuesta.
enum { RT_NONE, RT_REVEALED, RT_NEXT };
struct Rounds {
  int phase = 0;  // 0 sin empezar, 1 preguntando, 2 mostrando respuesta
  int round = 0;
  unsigned long start = 0;
  unsigned long askMs, revealMs;
  String winner;
  Rounds(unsigned long ask, unsigned long reveal) : askMs(ask), revealMs(reveal) {}
  void begin() { round++; phase = 1; start = millis(); winner = ""; }
  void reveal() { phase = 2; start = millis(); }
  int tick(unsigned long now) {
    if (phase == 1 && askMs && now - start >= askMs) { reveal(); return RT_REVEALED; }
    if (phase == 2 && now - start >= revealMs) return RT_NEXT;
    return RT_NONE;
  }
  void json(String &j) {
    long left = phase == 1 && askMs ? ((long)askMs - (long)(millis() - start)) / 1000 : 0;
    j += String("\"phase\":\"") + (phase == 1 ? "ask" : phase == 2 ? "reveal" : "idle") + "\"";
    j += ",\"round\":" + String(round) + ",\"left\":" + String(left < 0 ? 0 : left);
    j += ",\"winner\":" + jsonStr(winner);
  }
};

}  // namespace games

// Cada juego, en su archivo.
#include "game_familia.h"
#include "game_reflejos.h"
#include "game_morse.h"
#include "game_numero.h"
#include "game_tres.h"
#include "game_trivia.h"
#include "game_melodia.h"
#include "game_page.h"

namespace games {

// Simón y Esquivar se juegan en cada móvil; el ESP32 solo guarda los récords.
void handleRecord() {
  int p = playerFromRequest();
  if (p < 0) return sendResult(false, "Primero escribe tu nombre");
  String g = server.arg("game");
  long score = server.arg("score").toInt();
  int idx = g == "simon" ? REC_SIMON : g == "esquivar" ? REC_ESQUIVAR : -1;
  if (idx < 0 || score <= 0 || score > 1000000) return sendResult(false, "");
  bool isNew = submitRecord(idx, score, players[p].name);
  sendResult(isNew, isNew ? "¡Nuevo récord!" : "");
}

void handleJoin() {
  String id = server.arg("id");
  String name = server.arg("name");
  name.trim();
  if (name.length() > MAX_NAME_LEN) name = name.substring(0, MAX_NAME_LEN);
  if (id.length() == 0 || id.length() > 32 || name.length() == 0)
    return sendResult(false, "Falta el nombre");
  int p = findPlayer(id);
  if (p < 0) {
    if (playerCount >= MAX_PLAYERS) return sendResult(false, "No caben más jugadores");
    p = playerCount++;
    players[p] = Player{id, name, {}};
  } else {
    players[p].name = name;
  }
  sendResult(true, "");
}

void handleMode() {
  String m = server.arg("m");
  int next = MENU;
  for (int g = 0; g < G_COUNT; g++)
    if (m == GAME_IDS[g]) next = g;
  mode = next;
  digitalWrite(LED_BUILTIN, LOW);
  switch (mode) {
    case G_FAMILIA: familiaStart(); break;
    case G_MORSE: morseStart(); break;
    case G_NUMERO: numeroStart(); break;
    case G_TRIVIA: triviaStart(); break;
    case G_MELODIA: melodiaStart(); break;
    default: break;
  }
  sendResult(true, "");
}

void handleReset() {
  for (int i = 0; i < playerCount; i++)
    for (int g = 0; g < G_COUNT; g++) players[i].pts[g] = 0;
  sendResult(true, "");
}

void handleState() {
  int me = playerFromRequest();
  String j = "{\"mode\":\"";
  j += mode == MENU ? "menu" : GAME_IDS[mode];
  j += String("\",\"joined\":") + jsonBool(me >= 0) + ",\"players\":[";
  for (int i = 0; i < playerCount; i++) {
    if (i) j += ',';
    j += "{\"name\":" + jsonStr(players[i].name) + ",\"me\":" + jsonBool(i == me) + ",\"pts\":[";
    for (int g = 0; g < G_COUNT; g++) {
      if (g) j += ',';
      j += players[i].pts[g];
    }
    j += "]}";
  }
  j += "],\"records\":{";
  for (int r = 0; r < REC_COUNT; r++) {
    if (r) j += ',';
    j += String("\"") + records[r].key + "\":{\"value\":" + String(records[r].value) +
         ",\"name\":" + jsonStr(records[r].name) + "}";
  }
  j += "},\"game\":{";
  switch (mode) {
    case G_FAMILIA: familiaState(j, me); break;
    case G_REFLEJOS: reflejosState(j, me); break;
    case G_MORSE: morseState(j, me); break;
    case G_NUMERO: numeroState(j, me); break;
    case G_TRES: tresState(j, me); break;
    case G_TRIVIA: triviaState(j, me); break;
    case G_MELODIA: melodiaState(j, me); break;
    default: break;
  }
  j += "}}";
  sendJson(j);
}

void setup() {
  randomSeed(esp_random());
  loadRecords();
  if (MDNS.begin("familia")) MDNS.addService("http", "tcp", 80);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", GAME_PAGE); });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/join", HTTP_POST, handleJoin);
  server.on("/api/mode", HTTP_POST, handleMode);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.on("/api/record", HTTP_POST, handleRecord);
  familiaRoutes();
  reflejosRoutes();
  morseRoutes();
  numeroRoutes();
  tresRoutes();
  triviaRoutes();
  melodiaRoutes();
  server.onNotFound([] { server.send(404, "text/plain", "No encontrado"); });
  server.begin();
  Serial.print("Juegos: abre http://familia.local o http://");
  Serial.println(WiFi.localIP());
}

void loop() {
  server.handleClient();
  unsigned long now = millis();
  switch (mode) {
    case G_FAMILIA: familiaTick(now); break;
    case G_REFLEJOS: reflejosTick(now); break;
    case G_MORSE: morseTick(now); break;
    case G_NUMERO: numeroTick(now); break;
    case G_TRIVIA: triviaTick(now); break;
    case G_MELODIA: melodiaTick(now); break;
    default: break;
  }
}

}  // namespace games

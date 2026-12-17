// Juegos por WiFi: el ESP32 sirve una página web y cada jugador entra
// desde el navegador de su móvil (http://familia.local o la IP del monitor serie).
//
//  - "Apodos": aparece el apodo de un familiar; el primero que escribe
//    su nombre completo gana un punto.
//  - "Reflejos": la pantalla se pone verde en un momento al azar; el que
//    toque más rápido gana un punto. Tocar antes de tiempo te descalifica
//    de esa ronda. El LED de la placa se enciende mientras está en verde.
#pragma once

#include <WebServer.h>
#include <ESPmDNS.h>
#include "family.h"  // ver family.example.h
#include "game_page.h"

namespace games {

WebServer server(80);

const int MAX_PLAYERS = 12;
const int MAX_NAME_LEN = 16;

struct Player {
  String id;
  String name;
  int famPts;
  int refPts;
};
Player players[MAX_PLAYERS];
int playerCount = 0;

enum Mode { MENU, FAMILIA, REFLEJOS };
Mode mode = MENU;

// ---- Apodos ----
const int FAMILY_COUNT = sizeof(FAMILY) / sizeof(FAMILY[0]);
const unsigned long FAM_TIMEOUT = 30000;  // tiempo para responder
const unsigned long FAM_REVEAL = 5000;    // tiempo mostrando la respuesta
enum FamPhase { F_IDLE, F_ASK, F_REVEAL };
FamPhase famPhase = F_IDLE;
int famIdx = -1;
int famRound = 0;
unsigned long famPhaseStart = 0;
String famWinner;

// ---- Reflejos ----
const unsigned long REF_WINDOW = 3000;  // tiempo para tocar tras ponerse verde
enum RefPhase { R_IDLE, R_WAIT, R_GO, R_RESULT };
RefPhase refPhase = R_IDLE;
int refRound = 0;
unsigned long refGoAt = 0;
bool refEarly[MAX_PLAYERS];
bool refTapped[MAX_PLAYERS];
int refBest = -1;  // índice del jugador más rápido
long refBestMs = 0;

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

int findPlayer(const String &id) {
  for (int i = 0; i < playerCount; i++)
    if (players[i].id == id) return i;
  return -1;
}

void sendJson(const String &body, int code = 200) {
  server.send(code, "application/json", body);
}

void sendResult(bool ok, const String &msg) {
  sendJson(String("{\"ok\":") + (ok ? "true" : "false") + ",\"msg\":" + jsonStr(msg) + "}");
}

int playerFromRequest() {
  return findPlayer(server.arg("id"));
}

// ---- Apodos ----
void famNextRound() {
  if (FAMILY_COUNT == 0) return;
  int next = random(FAMILY_COUNT);
  if (FAMILY_COUNT > 1)
    while (next == famIdx) next = random(FAMILY_COUNT);
  famIdx = next;
  famRound++;
  famWinner = "";
  famPhase = F_ASK;
  famPhaseStart = millis();
}

void famTick(unsigned long now) {
  if (famPhase == F_ASK && now - famPhaseStart >= FAM_TIMEOUT) {
    famPhase = F_REVEAL;  // nadie acertó
    famPhaseStart = now;
  } else if (famPhase == F_REVEAL && now - famPhaseStart >= FAM_REVEAL) {
    famNextRound();
  }
}

// ---- Reflejos ----
void refStartRound() {
  refRound++;
  refBest = -1;
  refBestMs = 0;
  for (int i = 0; i < MAX_PLAYERS; i++) refEarly[i] = refTapped[i] = false;
  refGoAt = millis() + random(2000, 6000);
  refPhase = R_WAIT;
}

void refTick(unsigned long now) {
  if (refPhase == R_WAIT && (long)(now - refGoAt) >= 0) {
    refPhase = R_GO;
    digitalWrite(LED_BUILTIN, HIGH);
  } else if (refPhase == R_GO && now - refGoAt >= REF_WINDOW) {
    refPhase = R_RESULT;
    digitalWrite(LED_BUILTIN, LOW);
    if (refBest >= 0) players[refBest].refPts++;
  }
}

// ---- Rutas HTTP ----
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
    players[p] = {id, name, 0, 0};
  } else {
    players[p].name = name;
  }
  sendResult(true, "");
}

void handleMode() {
  String m = server.arg("m");
  if (m == "familia") {
    mode = FAMILIA;
    if (famPhase == F_IDLE) famNextRound();
  } else if (m == "reflejos") {
    mode = REFLEJOS;
  } else {
    mode = MENU;
  }
  sendResult(true, "");
}

void handleAnswer() {
  int p = playerFromRequest();
  if (p < 0) return sendResult(false, "Primero escribe tu nombre");
  if (mode != FAMILIA || famPhase != F_ASK) return sendResult(false, "Espera a la siguiente ronda");
  if (normalize(server.arg("text")) == normalize(FAMILY[famIdx].fullName)) {
    players[p].famPts++;
    famWinner = players[p].name;
    famPhase = F_REVEAL;
    famPhaseStart = millis();
    return sendResult(true, "¡Correcto! +1 punto");
  }
  sendResult(false, "No es ese, sigue intentando");
}

void handleTap() {
  int p = playerFromRequest();
  if (p < 0) return sendResult(false, "Primero escribe tu nombre");
  if (mode != REFLEJOS || server.arg("round").toInt() != refRound)
    return sendResult(false, "");
  if (refPhase == R_WAIT) {
    refEarly[p] = true;
    return sendResult(false, "¡Demasiado pronto! Fuera esta ronda");
  }
  if (refPhase != R_GO || refEarly[p] || refTapped[p]) return sendResult(false, "");
  long ms = server.arg("ms").toInt();
  if (ms < 50 || ms > (long)REF_WINDOW) return sendResult(false, "");
  refTapped[p] = true;
  if (refBest < 0 || ms < refBestMs) {
    refBest = p;
    refBestMs = ms;
  }
  sendResult(true, String(ms) + " ms");
}

void handleRefStart() {
  if (mode == REFLEJOS && (refPhase == R_IDLE || refPhase == R_RESULT)) refStartRound();
  sendResult(true, "");
}

void handleReset() {
  for (int i = 0; i < playerCount; i++) players[i].famPts = players[i].refPts = 0;
  sendResult(true, "");
}

void handleState() {
  static const char *modes[] = {"menu", "familia", "reflejos"};
  static const char *famPhases[] = {"idle", "ask", "reveal"};
  static const char *refPhases[] = {"idle", "wait", "go", "result"};
  unsigned long now = millis();
  int me = playerFromRequest();

  String j = "{\"mode\":\"";
  j += modes[mode];
  j += "\",\"joined\":";
  j += me >= 0 ? "true" : "false";
  j += ",\"players\":[";
  for (int i = 0; i < playerCount; i++) {
    if (i) j += ',';
    j += "{\"name\":" + jsonStr(players[i].name) + ",\"fam\":" + players[i].famPts +
         ",\"ref\":" + players[i].refPts + ",\"me\":" + (i == me ? "true" : "false") + "}";
  }
  j += "],\"fam\":{\"phase\":\"";
  j += famPhases[famPhase];
  j += "\",\"round\":" + String(famRound);
  j += ",\"count\":" + String(FAMILY_COUNT);
  if (famIdx >= 0) {
    j += ",\"nickname\":" + jsonStr(FAMILY[famIdx].nickname);
    if (famPhase == F_REVEAL) j += ",\"answer\":" + jsonStr(FAMILY[famIdx].fullName);
  }
  j += ",\"winner\":" + jsonStr(famWinner);
  long left = famPhase == F_ASK ? (long)(FAM_TIMEOUT - (now - famPhaseStart)) / 1000 : 0;
  j += ",\"left\":" + String(left < 0 ? 0 : left);
  j += "},\"ref\":{\"phase\":\"";
  j += refPhases[refPhase];
  j += "\",\"round\":" + String(refRound);
  if (refPhase == R_RESULT && refBest >= 0)
    j += ",\"winner\":" + jsonStr(players[refBest].name) + ",\"winnerMs\":" + String(refBestMs);
  if (me >= 0)
    j += String(",\"early\":") + (refEarly[me] ? "true" : "false") +
         ",\"tapped\":" + (refTapped[me] ? "true" : "false");
  j += "}}";
  sendJson(j);
}

void setup() {
  randomSeed(esp_random());
  if (MDNS.begin("familia")) MDNS.addService("http", "tcp", 80);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", GAME_PAGE); });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/join", HTTP_POST, handleJoin);
  server.on("/api/mode", HTTP_POST, handleMode);
  server.on("/api/answer", HTTP_POST, handleAnswer);
  server.on("/api/tap", HTTP_POST, handleTap);
  server.on("/api/ref/start", HTTP_POST, handleRefStart);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.onNotFound([] { server.send(404, "text/plain", "No encontrado"); });
  server.begin();
  Serial.print("Juegos: abre http://familia.local o http://");
  Serial.println(WiFi.localIP());
}

void loop() {
  server.handleClient();
  unsigned long now = millis();
  if (mode == FAMILIA) famTick(now);
  refTick(now);
}

}  // namespace games

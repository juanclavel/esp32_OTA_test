// Reflejos: el botón se pone verde en un momento al azar y gana el que
// toque más rápido. Tocar antes de tiempo deja fuera de esa ronda.
// El LED de la placa se enciende mientras está en verde.
#pragma once

namespace games {

const unsigned long REF_WINDOW = 3000;  // tiempo para tocar tras ponerse verde
enum RefPhase { REF_IDLE, REF_WAIT, REF_GO, REF_RESULT };
RefPhase refPhase = REF_IDLE;
int refRound = 0;
unsigned long refGoAt = 0;
bool refEarly[MAX_PLAYERS];
bool refTapped[MAX_PLAYERS];
int refBest = -1;  // jugador más rápido
long refBestMs = 0;
bool refNewRecord = false;

void reflejosStartRound() {
  refRound++;
  refBest = -1;
  refBestMs = 0;
  refNewRecord = false;
  for (int i = 0; i < MAX_PLAYERS; i++) refEarly[i] = refTapped[i] = false;
  refGoAt = millis() + random(2000, 6000);
  refPhase = REF_WAIT;
}

void reflejosTick(unsigned long now) {
  if (refPhase == REF_WAIT && (long)(now - refGoAt) >= 0) {
    refPhase = REF_GO;
    digitalWrite(LED_BUILTIN, HIGH);
  } else if (refPhase == REF_GO && now - refGoAt >= REF_WINDOW) {
    refPhase = REF_RESULT;
    digitalWrite(LED_BUILTIN, LOW);
    if (refBest >= 0) {
      award(refBest, G_REFLEJOS);
      refNewRecord = submitRecord(REC_REFLEJOS, refBestMs, players[refBest].name);
    }
  }
}

void reflejosState(String &j, int me) {
  static const char *phases[] = {"idle", "wait", "go", "result"};
  j += String("\"phase\":\"") + phases[refPhase] + "\",\"round\":" + String(refRound);
  if (refPhase == REF_RESULT && refBest >= 0)
    j += ",\"winner\":" + jsonStr(players[refBest].name) + ",\"winnerMs\":" + String(refBestMs) +
         ",\"newRecord\":" + jsonBool(refNewRecord);
  if (me >= 0)
    j += String(",\"early\":") + jsonBool(refEarly[me]) + ",\"tapped\":" + jsonBool(refTapped[me]);
}

void reflejosTap() {
  int p = requirePlayer(G_REFLEJOS);
  if (p < 0) return;
  if (server.arg("round").toInt() != refRound) return sendResult(false, "");
  if (refPhase == REF_WAIT) {
    refEarly[p] = true;
    return sendResult(false, "¡Demasiado pronto! Fuera esta ronda");
  }
  if (refPhase != REF_GO || refEarly[p] || refTapped[p]) return sendResult(false, "");
  long ms = server.arg("ms").toInt();
  if (ms < 50 || ms > (long)REF_WINDOW) return sendResult(false, "");
  refTapped[p] = true;
  if (refBest < 0 || ms < refBestMs) {
    refBest = p;
    refBestMs = ms;
  }
  sendResult(true, String(ms) + " ms");
}

void reflejosStart() {
  if (mode == G_REFLEJOS && (refPhase == REF_IDLE || refPhase == REF_RESULT)) reflejosStartRound();
  sendResult(true, "");
}

void reflejosRoutes() {
  server.on("/api/reflejos/tap", HTTP_POST, reflejosTap);
  server.on("/api/reflejos/start", HTTP_POST, reflejosStart);
}

}  // namespace games

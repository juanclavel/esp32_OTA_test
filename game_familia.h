// Apodos: aparece el apodo de un familiar y el primero que escribe su
// nombre completo gana un punto. No importan mayúsculas ni acentos.
#pragma once
#include "family.h"  // ver family.example.h

namespace games {

const int FAMILY_COUNT = sizeof(FAMILY) / sizeof(FAMILY[0]);
Rounds famR(30000, 5000);
int famIdx = -1;

void familiaNext() {
  int next = random(FAMILY_COUNT);
  if (FAMILY_COUNT > 1)
    while (next == famIdx) next = random(FAMILY_COUNT);
  famIdx = next;
  famR.begin();
}

void familiaStart() {
  if (famR.phase == 0) familiaNext();
}

void familiaTick(unsigned long now) {
  if (famR.tick(now) == RT_NEXT) familiaNext();
}

void familiaState(String &j, int) {
  famR.json(j);
  if (famIdx < 0) return;
  j += ",\"nickname\":" + jsonStr(FAMILY[famIdx].nickname);
  if (famR.phase == 2) j += ",\"answer\":" + jsonStr(FAMILY[famIdx].fullName);
}

void familiaAnswer() {
  int p = requirePlayer(G_FAMILIA);
  if (p < 0) return;
  if (famR.phase != 1) return sendResult(false, "Espera a la siguiente ronda");
  if (normalize(server.arg("text")) != normalize(FAMILY[famIdx].fullName))
    return sendResult(false, "No es ese, sigue intentando");
  award(p, G_FAMILIA);
  famR.winner = players[p].name;
  famR.reveal();
  sendResult(true, "¡Correcto! +1 punto");
}

void familiaRoutes() { server.on("/api/familia/answer", HTTP_POST, familiaAnswer); }

}  // namespace games

// Adivina la melodía: cada móvil toca la canción (botón "Escuchar") y hay
// que elegir el título entre cuatro. El primero que acierta gana un punto;
// quien falla queda fuera de esa ronda.
#pragma once
#include "melodies.h"

namespace games {

const int MELODY_COUNT = sizeof(MELODIES) / sizeof(MELODIES[0]);
Rounds melR(30000, 5000);
int melIdx = -1;
int melOpts[4];  // índices de MELODIES que salen como opciones
bool melOut[MAX_PLAYERS];

void melodiaNext() {
  int next = random(MELODY_COUNT);
  while (MELODY_COUNT > 1 && next == melIdx) next = random(MELODY_COUNT);
  melIdx = next;
  int all[MELODY_COUNT];
  for (int i = 0; i < MELODY_COUNT; i++) all[i] = i;
  shuffle(all, MELODY_COUNT);
  int n = 0;
  melOpts[n++] = melIdx;
  for (int i = 0; i < MELODY_COUNT && n < 4; i++)
    if (all[i] != melIdx) melOpts[n++] = all[i];
  shuffle(melOpts, 4);
  for (int i = 0; i < MAX_PLAYERS; i++) melOut[i] = false;
  melR.begin();
}

void melodiaStart() {
  if (melR.phase == 0) melodiaNext();
}

void melodiaTick(unsigned long now) {
  if (melR.tick(now) == RT_NEXT) melodiaNext();
}

void melodiaState(String &j, int me) {
  melR.json(j);
  if (melIdx < 0) return;
  j += ",\"bpm\":" + String(MELODIES[melIdx].bpm) + ",\"notes\":" + jsonStr(MELODIES[melIdx].notes) + ",\"opts\":[";
  for (int i = 0; i < 4; i++) {
    if (i) j += ',';
    j += jsonStr(MELODIES[melOpts[i]].title);
  }
  j += String("],\"out\":") + jsonBool(me >= 0 && melOut[me]);
  if (melR.phase == 2) {
    for (int i = 0; i < 4; i++)
      if (melOpts[i] == melIdx) j += ",\"correct\":" + String(i);
  }
}

void melodiaAnswer() {
  int p = requirePlayer(G_MELODIA);
  if (p < 0) return;
  int pos = server.arg("opt").toInt();
  if (melR.phase != 1 || pos < 0 || pos > 3) return sendResult(false, "Espera a la siguiente canción");
  if (melOut[p]) return sendResult(false, "Ya fallaste esta ronda");
  if (melOpts[pos] != melIdx) {
    melOut[p] = true;
    return sendResult(false, "No es esa. Fuera esta ronda");
  }
  award(p, G_MELODIA);
  melR.winner = players[p].name;
  melR.reveal();
  sendResult(true, "¡Correcto! +1 punto");
}

void melodiaRoutes() { server.on("/api/melodia/answer", HTTP_POST, melodiaAnswer); }

}  // namespace games

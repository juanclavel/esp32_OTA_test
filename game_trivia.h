// Preguntas y respuestas: todos contestan a la vez (una sola respuesta
// por persona) y cada acierto vale un punto.
#pragma once
#include "trivia_questions.h"

namespace games {

const int TRIVIA_COUNT = sizeof(TRIVIA) / sizeof(TRIVIA[0]);
Rounds trivR(20000, 5000);
int trivIdx = -1;
int trivOrder[4];               // trivOrder[posición en pantalla] = opción original
int trivAnswer[MAX_PLAYERS];    // posición elegida, -1 si no ha contestado
bool trivUsed[TRIVIA_COUNT];
int trivUsedCount = 0;

void triviaNext() {
  if (trivUsedCount >= TRIVIA_COUNT) {
    for (int i = 0; i < TRIVIA_COUNT; i++) trivUsed[i] = false;
    trivUsedCount = 0;
  }
  do trivIdx = random(TRIVIA_COUNT); while (trivUsed[trivIdx]);
  trivUsed[trivIdx] = true;
  trivUsedCount++;
  for (int i = 0; i < 4; i++) trivOrder[i] = i;
  shuffle(trivOrder, 4);
  for (int i = 0; i < MAX_PLAYERS; i++) trivAnswer[i] = -1;
  trivR.begin();
}

int triviaCorrectPos() {
  for (int i = 0; i < 4; i++)
    if (trivOrder[i] == 0) return i;
  return -1;
}

void triviaReveal() {
  int ok = triviaCorrectPos();
  String winners;
  for (int p = 0; p < playerCount; p++) {
    if (trivAnswer[p] != ok) continue;
    award(p, G_TRIVIA);
    if (winners.length()) winners += ", ";
    winners += players[p].name;
  }
  trivR.reveal();
  trivR.winner = winners;
}

void triviaStart() {
  if (trivR.phase == 0) triviaNext();
}

void triviaTick(unsigned long now) {
  if (trivR.phase == 1 && now - trivR.start >= trivR.askMs) triviaReveal();
  else if (trivR.tick(now) == RT_NEXT) triviaNext();
}

void triviaState(String &j, int me) {
  trivR.json(j);
  if (trivIdx < 0) return;
  const TriviaQuestion &t = TRIVIA[trivIdx];
  j += ",\"question\":" + jsonStr(t.q) + ",\"opts\":[";
  for (int i = 0; i < 4; i++) {
    if (i) j += ',';
    j += jsonStr(t.opts[trivOrder[i]]);
  }
  int answered = 0;
  for (int p = 0; p < playerCount; p++)
    if (trivAnswer[p] >= 0) answered++;
  j += "],\"answered\":" + String(answered) + ",\"total\":" + String(playerCount);
  j += ",\"mine\":" + String(me >= 0 ? trivAnswer[me] : -1);
  if (trivR.phase == 2) j += ",\"correct\":" + String(triviaCorrectPos());
}

void triviaAnswer() {
  int p = requirePlayer(G_TRIVIA);
  if (p < 0) return;
  int pos = server.arg("opt").toInt();
  if (trivR.phase != 1 || pos < 0 || pos > 3) return sendResult(false, "Espera a la siguiente pregunta");
  if (trivAnswer[p] >= 0) return sendResult(false, "Ya contestaste");
  trivAnswer[p] = pos;
  bool all = true;
  for (int i = 0; i < playerCount; i++)
    if (trivAnswer[i] < 0) all = false;
  if (all) triviaReveal();  // todos contestaron: no hace falta esperar
  sendResult(true, "Respuesta guardada");
}

void triviaRoutes() { server.on("/api/trivia/answer", HTTP_POST, triviaAnswer); }

}  // namespace games

// Adivina el número: el ESP32 piensa un número del 1 al 100. Todos ven
// las pistas de los demás ("es mayor que 50"). El que lo acierta gana un punto.
#pragma once

namespace games {

const int NUM_MAX = 100;
const int NUM_LOG = 8;
Rounds numR(0, 5000);  // sin límite de tiempo
int numSecret = 0;
int numLo = 1, numHi = NUM_MAX;

struct NumGuess {
  String name;
  int value;
  int cmp;  // 1: el número es mayor, -1: es menor, 0: acertó
};
NumGuess numLog[NUM_LOG];
int numLogCount = 0;

void numeroNext() {
  numSecret = random(1, NUM_MAX + 1);
  numLo = 1;
  numHi = NUM_MAX;
  numLogCount = 0;
  numR.begin();
}

void numeroStart() {
  if (numR.phase == 0) numeroNext();
}

void numeroTick(unsigned long now) {
  if (numR.tick(now) == RT_NEXT) numeroNext();
}

void numeroState(String &j, int) {
  numR.json(j);
  j += ",\"lo\":" + String(numLo) + ",\"hi\":" + String(numHi) + ",\"log\":[";
  for (int i = 0; i < numLogCount; i++) {
    if (i) j += ',';
    j += "{\"name\":" + jsonStr(numLog[i].name) + ",\"v\":" + String(numLog[i].value) +
         ",\"cmp\":" + String(numLog[i].cmp) + "}";
  }
  j += "]";
  if (numR.phase == 2) j += ",\"answer\":" + String(numSecret);
}

void numeroGuess() {
  int p = requirePlayer(G_NUMERO);
  if (p < 0) return;
  if (numR.phase != 1) return sendResult(false, "Espera al siguiente número");
  int v = server.arg("v").toInt();
  if (v < 1 || v > NUM_MAX) return sendResult(false, "Tiene que ser del 1 al 100");
  int cmp = numSecret > v ? 1 : numSecret < v ? -1 : 0;
  if (cmp > 0 && v + 1 > numLo) numLo = v + 1;
  if (cmp < 0 && v - 1 < numHi) numHi = v - 1;
  // Lo más reciente va primero.
  if (numLogCount < NUM_LOG) numLogCount++;
  for (int i = numLogCount - 1; i > 0; i--) numLog[i] = numLog[i - 1];
  numLog[0] = {players[p].name, v, cmp};
  if (cmp == 0) {
    award(p, G_NUMERO);
    numR.winner = players[p].name;
    numR.reveal();
    return sendResult(true, "¡Acertaste! +1 punto");
  }
  sendResult(false, cmp > 0 ? "Es mayor" : "Es menor");
}

void numeroRoutes() { server.on("/api/numero/guess", HTTP_POST, numeroGuess); }

}  // namespace games

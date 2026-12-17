// Morse: el LED de la placa (y la luz de la pantalla) parpadea una letra
// en código Morse. El primero que escribe la letra gana un punto.
#pragma once

namespace games {

const char *MORSE_CODE[26] = {
  ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--",
  "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..",
};
const unsigned long MORSE_UNIT = 250;  // ms de un punto
Rounds morR(45000, 4000);
int morIdx = -1;

// Punto = 1 unidad encendido, raya = 3, 1 unidad apagado entre símbolos
// y 7 apagado antes de repetir la letra.
unsigned long morseCycleUnits(const char *p) {
  unsigned long n = 0;
  for (; *p; p++) n += (*p == '-' ? 3 : 1) + 1;
  return n + 6;
}

bool morseLedOn(const char *p, unsigned long unit) {
  unsigned long pos = 0;
  for (; *p; p++) {
    unsigned long len = *p == '-' ? 3 : 1;
    if (unit < pos + len) return true;
    pos += len + 1;
    if (unit < pos) return false;
  }
  return false;
}

void morseNext() {
  int next = random(26);
  while (next == morIdx) next = random(26);
  morIdx = next;
  morR.begin();
}

void morseStart() {
  if (morR.phase == 0) morseNext();
}

void morseTick(unsigned long now) {
  if (morR.tick(now) == RT_NEXT) morseNext();
  bool on = false;
  if (morR.phase == 1) {
    const char *p = MORSE_CODE[morIdx];
    on = morseLedOn(p, ((now - morR.start) / MORSE_UNIT) % morseCycleUnits(p));
  }
  digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
}

void morseState(String &j, int) {
  morR.json(j);
  if (morIdx < 0) return;
  j += String(",\"code\":\"") + MORSE_CODE[morIdx] + "\",\"unit\":" + String(MORSE_UNIT);
  if (morR.phase == 2) j += String(",\"answer\":\"") + char('A' + morIdx) + "\"";
}

void morseAnswer() {
  int p = requirePlayer(G_MORSE);
  if (p < 0) return;
  if (morR.phase != 1) return sendResult(false, "Espera a la siguiente letra");
  String a = normalize(server.arg("text"));
  if (a.length() != 1 || a[0] != char('a' + morIdx)) return sendResult(false, "No es esa");
  award(p, G_MORSE);
  morR.winner = players[p].name;
  morR.reveal();
  sendResult(true, "¡Correcto! +1 punto");
}

void morseRoutes() { server.on("/api/morse/answer", HTTP_POST, morseAnswer); }

}  // namespace games

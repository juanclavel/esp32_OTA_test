// Melodías del juego "Adivina la melodía" (canciones populares).
// Cada nota es NOTA+OCTAVA:DURACIÓN en tiempos, por ejemplo "C4:1" (do central,
// un tiempo) o "F#4:0.5". "R:1" es un silencio de un tiempo.
// Nombres de nota: C=do D=re E=mi F=fa G=sol A=la B=si.
#pragma once

struct Melody {
  const char *title;
  int bpm;
  const char *notes;
};

const Melody MELODIES[] = {
  {"Estrellita, ¿dónde estás?", 110,
   "C4:1 C4:1 G4:1 G4:1 A4:1 A4:1 G4:2 F4:1 F4:1 E4:1 E4:1 D4:1 D4:1 C4:2"},
  {"Cumpleaños feliz", 120,
   "G4:0.75 G4:0.25 A4:1 G4:1 C5:1 B4:2 G4:0.75 G4:0.25 A4:1 G4:1 D5:1 C5:2 "
   "G4:0.75 G4:0.25 G5:1 E5:1 C5:1 B4:1 A4:2 F5:0.75 F5:0.25 E5:1 C5:1 D5:1 C5:2"},
  {"Martinillo", 120,
   "C4:1 D4:1 E4:1 C4:1 C4:1 D4:1 E4:1 C4:1 E4:1 F4:1 G4:2 E4:1 F4:1 G4:2 "
   "G4:0.5 A4:0.5 G4:0.5 F4:0.5 E4:1 C4:1 G4:0.5 A4:0.5 G4:0.5 F4:0.5 E4:1 C4:1 "
   "C4:1 G3:1 C4:2 C4:1 G3:1 C4:2"},
  {"Himno de la alegría", 120,
   "E4:1 E4:1 F4:1 G4:1 G4:1 F4:1 E4:1 D4:1 C4:1 C4:1 D4:1 E4:1 E4:1.5 D4:0.5 D4:2 "
   "E4:1 E4:1 F4:1 G4:1 G4:1 F4:1 E4:1 D4:1 C4:1 C4:1 D4:1 E4:1 D4:1.5 C4:0.5 C4:2"},
  {"Navidad, Navidad (Jingle Bells)", 160,
   "E4:1 E4:1 E4:2 E4:1 E4:1 E4:2 E4:1 G4:1 C4:1.5 D4:0.5 E4:4 "
   "F4:1 F4:1 F4:1.5 F4:0.5 F4:1 E4:1 E4:1 E4:0.5 E4:0.5 E4:1 D4:1 D4:1 E4:1 D4:2 G4:2"},
  {"La cucaracha", 140,
   "C4:0.5 C4:0.5 C4:0.5 F4:1.5 A4:1 R:1 C4:0.5 C4:0.5 C4:0.5 F4:1.5 A4:1 R:1 "
   "F4:1 F4:0.5 E4:0.5 E4:0.5 D4:0.5 D4:0.5 C4:2"},
  {"Mary tenía un corderito", 120,
   "E4:1 D4:1 C4:1 D4:1 E4:1 E4:1 E4:2 D4:1 D4:1 D4:2 E4:1 G4:1 G4:2 "
   "E4:1 D4:1 C4:1 D4:1 E4:1 E4:1 E4:1 E4:1 D4:1 D4:1 E4:1 D4:1 C4:4"},
};

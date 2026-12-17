// Copia este archivo como family.h y pon los apodos y nombres de tu familia.
// family.h está en .gitignore: los nombres reales no se suben al repositorio.
//
// Las respuestas no distinguen mayúsculas ni acentos:
// "jose perez garcia" cuenta como "José Pérez García".
#pragma once

struct FamilyMember {
  const char *nickname;  // lo que aparece en pantalla
  const char *fullName;  // lo que hay que escribir para ganar
};

const FamilyMember FAMILY[] = {
  {"Pepe",  "José Pérez García"},
  {"Lola",  "Dolores Pérez García"},
  {"Paco",  "Francisco Pérez López"},
  {"Chema", "José María García Ruiz"},
};

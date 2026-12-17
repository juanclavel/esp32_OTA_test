// Preguntas del juego de preguntas y respuestas.
// La respuesta correcta va SIEMPRE en la primera opción: el juego
// las desordena en cada ronda. Puedes añadir las tuyas.
#pragma once

struct TriviaQuestion {
  const char *q;
  const char *opts[4];  // opts[0] es la correcta
};

const TriviaQuestion TRIVIA[] = {
  {"¿Cuál es el planeta más grande del sistema solar?", {"Júpiter", "Saturno", "Neptuno", "La Tierra"}},
  {"¿Cuántas patas tiene una araña?", {"8", "6", "10", "12"}},
  {"¿En qué continente está Egipto?", {"África", "Asia", "Europa", "Oceanía"}},
  {"¿Cuál es el océano más grande?", {"Pacífico", "Atlántico", "Índico", "Ártico"}},
  {"¿Quién escribió «Don Quijote de la Mancha»?", {"Miguel de Cervantes", "Lope de Vega", "Francisco de Quevedo", "Gabriel García Márquez"}},
  {"¿Qué gas toman las plantas del aire para hacer la fotosíntesis?", {"Dióxido de carbono", "Oxígeno", "Nitrógeno", "Helio"}},
  {"¿Cuál es el animal terrestre más rápido?", {"Guepardo", "León", "Caballo", "Gacela"}},
  {"¿Cuántos lados tiene un hexágono?", {"6", "5", "7", "8"}},
  {"¿Cuál es la capital de Italia?", {"Roma", "Milán", "Venecia", "Nápoles"}},
  {"¿Qué color sale al mezclar azul y amarillo?", {"Verde", "Morado", "Naranja", "Marrón"}},
  {"¿Cuál es el río más largo de Sudamérica?", {"Amazonas", "Paraná", "Orinoco", "Magdalena"}},
  {"¿Cuántos huesos tiene el cuerpo humano adulto?", {"206", "106", "306", "186"}},
  {"¿En qué año llegó Cristóbal Colón a América?", {"1492", "1500", "1452", "1519"}},
  {"¿Qué instrumento tiene normalmente 88 teclas?", {"Piano", "Acordeón", "Órgano de boca", "Xilófono"}},
  {"¿Qué metal tiene el símbolo químico Au?", {"Oro", "Plata", "Cobre", "Aluminio"}},
  {"¿Cuántos jugadores de un equipo de fútbol están en el campo?", {"11", "10", "9", "12"}},
  {"¿Qué planeta es conocido como el planeta rojo?", {"Marte", "Venus", "Mercurio", "Júpiter"}},
  {"¿Cuál es el animal más grande del mundo?", {"Ballena azul", "Elefante africano", "Jirafa", "Tiburón blanco"}},
  {"¿Cuántos días tiene un año bisiesto?", {"366", "365", "364", "367"}},
  {"¿Qué país tiene forma de bota en el mapa?", {"Italia", "Grecia", "Portugal", "Chile"}},
  {"¿Cuántos colores tiene el arcoíris?", {"7", "6", "5", "8"}},
  {"¿Cuál es el hueso más largo del cuerpo humano?", {"Fémur", "Húmero", "Tibia", "Columna"}},
  {"¿Qué animal pone los huevos más grandes?", {"Avestruz", "Gallina", "Cocodrilo", "Pingüino"}},
  {"¿A qué temperatura hierve el agua al nivel del mar?", {"100 °C", "90 °C", "120 °C", "80 °C"}},
};

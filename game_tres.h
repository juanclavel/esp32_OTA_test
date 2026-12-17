// Tres en raya: los dos primeros que se sientan juegan (X y O) y el resto
// mira la partida. El que gana se lleva un punto.
#pragma once

namespace games {

char tresBoard[9];
int tresSeat[2] = {-1, -1};  // jugador con X y jugador con O
int tresTurn = 0;            // 0: X, 1: O
int tresFirst = 0;           // quién empieza (se alterna)
int tresStatus = 0;          // 0 jugando, 1 hay ganador, 2 empate
int tresWinSeat = -1;
int tresLine[3] = {-1, -1, -1};

const int TRES_LINES[8][3] = {
  {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6},
};

void tresNewGame() {
  for (int i = 0; i < 9; i++) tresBoard[i] = ' ';
  tresFirst ^= 1;
  tresTurn = tresFirst;
  tresStatus = 0;
  tresWinSeat = -1;
  tresLine[0] = tresLine[1] = tresLine[2] = -1;
}

int tresSeatOf(int p) {
  return p < 0 ? -1 : tresSeat[0] == p ? 0 : tresSeat[1] == p ? 1 : -1;
}

void tresState(String &j, int me) {
  if (tresBoard[0] == 0) tresNewGame();
  j += "\"board\":\"";
  for (int i = 0; i < 9; i++) j += tresBoard[i];
  j += "\",\"seats\":[";
  for (int s = 0; s < 2; s++) {
    if (s) j += ',';
    j += tresSeat[s] >= 0 ? jsonStr(players[tresSeat[s]].name) : String("null");
  }
  j += "],\"turn\":" + String(tresTurn) + ",\"status\":" + String(tresStatus) +
       ",\"winSeat\":" + String(tresWinSeat) + ",\"mySeat\":" + String(tresSeatOf(me)) + ",\"line\":[" +
       String(tresLine[0]) + "," + String(tresLine[1]) + "," + String(tresLine[2]) + "]";
}

void tresSit() {
  int p = requirePlayer(G_TRES);
  if (p < 0) return;
  int s = server.arg("seat").toInt();
  if (s < 0 || s > 1 || tresSeat[s] >= 0 || tresSeatOf(p) >= 0) return sendResult(false, "Ese sitio está ocupado");
  tresSeat[s] = p;
  tresFirst = 1;  // así la primera partida la empieza X
  tresNewGame();
  sendResult(true, "");
}

void tresLeave() {
  int p = requirePlayer(G_TRES);
  if (p < 0) return;
  int s = tresSeatOf(p);
  if (s >= 0) {
    tresSeat[s] = -1;
    tresNewGame();
  }
  sendResult(true, "");
}

void tresMove() {
  int p = requirePlayer(G_TRES);
  if (p < 0) return;
  int c = server.arg("cell").toInt();
  if (tresSeat[0] < 0 || tresSeat[1] < 0) return sendResult(false, "Falta un jugador");
  if (tresStatus != 0 || tresSeatOf(p) != tresTurn) return sendResult(false, "No es tu turno");
  if (c < 0 || c > 8 || tresBoard[c] != ' ') return sendResult(false, "Casilla ocupada");
  char mark = tresTurn == 0 ? 'X' : 'O';
  tresBoard[c] = mark;
  for (auto &l : TRES_LINES) {
    if (tresBoard[l[0]] == mark && tresBoard[l[1]] == mark && tresBoard[l[2]] == mark) {
      tresStatus = 1;
      tresWinSeat = tresTurn;
      for (int k = 0; k < 3; k++) tresLine[k] = l[k];
      award(p, G_TRES);
      return sendResult(true, "¡Ganaste! +1 punto");
    }
  }
  bool full = true;
  for (int i = 0; i < 9; i++)
    if (tresBoard[i] == ' ') full = false;
  if (full) tresStatus = 2;
  else tresTurn ^= 1;
  sendResult(true, "");
}

void tresNew() {
  if (requirePlayer(G_TRES) < 0) return;
  if (tresStatus != 0) tresNewGame();
  sendResult(true, "");
}

void tresRoutes() {
  server.on("/api/tres/sit", HTTP_POST, tresSit);
  server.on("/api/tres/leave", HTTP_POST, tresLeave);
  server.on("/api/tres/move", HTTP_POST, tresMove);
  server.on("/api/tres/new", HTTP_POST, tresNew);
}

}  // namespace games

#include "joc.h"
#include <string.h>

void Joc::start(Mode m, uint8_t reg) {
  mode = m;
  regulation = reg;
  shooter = 0;
  memset(kicks, 0, sizeof(kicks));
  memset(goals, 0, sizeof(goals));
  memset(history, 0, sizeof(history));
  over = false;
  winner = -1;
}

void Joc::record(bool goal) {
  if (over) return;
  uint8_t p = shooter;
  if (kicks[p] < MAX_HISTORY) history[p][kicks[p]] = goal ? 1 : 0;
  kicks[p]++;
  if (goal) goals[p]++;

  if (mode == MODE_SINGLE) {
    over = kicks[0] >= regulation;
    return;
  }

  int k0 = kicks[0], k1 = kicks[1], g0 = goals[0], g1 = goals[1];
  if (k0 <= regulation && k1 <= regulation) {
    // Seria normală: se termină devreme când unul nu mai poate fi ajuns din urmă.
    int left0 = regulation - k0, left1 = regulation - k1;
    if (g0 > g1 + left1) { over = true; winner = 0; }
    else if (g1 > g0 + left0) { over = true; winner = 1; }
  } else if (k0 == k1 && g0 != g1) {
    // Moarte subită: după fiecare pereche de șuturi, dacă unul e în față, a câștigat.
    over = true;
    winner = g0 > g1 ? 0 : 1;
  }

  if (!over) shooter ^= 1;
}

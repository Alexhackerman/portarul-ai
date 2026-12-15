// Regulile jocului: single player și 1v1 cu regulile de la loviturile de departajare.
// Nu depinde de Arduino, ca să poată fi testat și pe calculator (vezi teste/test_logica).
#pragma once
#include <stdint.h>

enum Mode : uint8_t { MODE_SINGLE, MODE_VERSUS };

#define MAX_HISTORY 32

class Joc {
public:
  // regulation = câte penalty-uri are fiecare jucător înainte de moartea subită
  void start(Mode mode, uint8_t regulation);
  // Înregistrează șutul jucătorului curent și trece la următorul.
  void record(bool goal);

  // Al doilea jucător și-a terminat cele 5 și tot e egal: urmează sau e în curs moartea subită.
  bool suddenDeath() const { return mode == MODE_VERSUS && kicks[1] >= regulation; }
  uint8_t players() const { return mode == MODE_VERSUS ? 2 : 1; }

  Mode mode;
  uint8_t regulation;
  uint8_t shooter;                  // cine trage acum: 0 sau 1
  uint8_t kicks[2];
  uint8_t goals[2];
  int8_t history[2][MAX_HISTORY];   // 1 = gol, 0 = fără gol
  bool over;
  int8_t winner;                    // 0 / 1, sau -1 în single player
};

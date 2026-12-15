// Sunetele, redate pe un buzzer pasiv (KY-006). Merg singure pe un timer, nu blochează jocul.
#pragma once
#include <stdint.h>

enum Track : uint8_t {
  SND_NONE = 0,
  SND_WHISTLE,   // fluierul arbitrului
  SND_CROWD,     // ritm de galerie, la începutul meciului
  SND_GOAL,      // gol
  SND_SAVE,      // „ooh” la paradă
  SND_ANTHEM,    // Marșul toreadorului (Bizet), pentru câștigător sau record
  SND_FINAL,     // trei fluiere, la final
  SND_COUNT
};

void sunetInit();
void sunetPlay(Track track);
void sunetStop();

// „Creierul” portarului: învață unde trage fiecare jucător și alege plonjonul.
// Nu depinde de Arduino, ca să poată fi testat și pe calculator (vezi teste/test_logica).
#pragma once
#include <stdint.h>
#include "protocol.h"

class PortarAI {
public:
  // cover[d] = zonele acoperite de plonjonul d (bitul z = zona z)
  explicit PortarAI(const uint8_t* cover);

  // Uită ce a învățat în jocul curent (memoria globală rămâne).
  void resetSession();
  // Uită tot, inclusiv memoria globală.
  void resetAll();

  // Probabilitatea ca jucătorul să tragă în fiecare zonă (suma = 1).
  void predict(uint8_t player, float out[NUM_ZONES]) const;

  // Alege plonjonul pe baza predicției. r1, r2 = numere aleatoare din [0, 1).
  uint8_t chooseDive(const float probs[NUM_ZONES], float r1, float r2) const;

  // Învață din rezultat. Întoarce zona folosită pentru învățare sau -1 (ratare).
  int8_t learn(uint8_t player, Outcome outcome, int8_t goalZone, uint8_t dive,
               const float probs[NUM_ZONES]);

  // Memoria lungă: câte șuturi a văzut în fiecare zonă, din toate jocurile.
  // poarta.ino o salvează în memoria ESP32 ca să rămână după oprire.
  float global[NUM_ZONES];
  uint32_t globalShots;

private:
  struct Player {
    float freq[NUM_ZONES];
    float trans[NUM_ZONES][NUM_ZONES];  // trans[a][b] = de câte ori a tras în b după a
    int8_t last;
  };
  const uint8_t* cover;
  Player players[2];
};

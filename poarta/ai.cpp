#include "ai.h"
#include <math.h>
#include <string.h>

// ---------------- Parametrii modelului ----------------
// Netezire: câte „șuturi imaginare” pune în fiecare zonă, ca să nu fie nicio zonă la 0%.
static const float PRIOR_GLOBAL = 2.0f;
static const float PRIOR_PLAYER = 0.5f;
// Cât de repede începe să conteze ce face jucătorul față de memoria globală:
// după K_PLAYER șuturi, jucătorul și memoria globală contează la fel.
static const float K_PLAYER = 2.0f;
// La fel pentru tiparul „după zona X trage în Y”, care nu trece niciodată de MAX_TRANS.
static const float K_TRANS = 1.5f;
static const float MAX_TRANS = 0.6f;
// Memoria globală uită încet, ca să se adapteze la jucătorii noi.
static const float GLOBAL_DECAY = 0.98f;
// Alegerea plonjonului: cât de „sigur pe el” e portarul și cât de des sare la întâmplare.
static const float SHARPNESS = 2.0f;
static const float RANDOM_DIVE = 0.10f;

PortarAI::PortarAI(const uint8_t* cover) : cover(cover) { resetAll(); }

void PortarAI::resetSession() {
  memset(players, 0, sizeof(players));
  players[0].last = players[1].last = -1;
}

void PortarAI::resetAll() {
  resetSession();
  memset(global, 0, sizeof(global));
  globalShots = 0;
}

void PortarAI::predict(uint8_t player, float out[NUM_ZONES]) const {
  const Player& p = players[player & 1];

  // 1. Memoria globală: unde trag oamenii în general.
  float sumG = 0;
  for (int z = 0; z < NUM_ZONES; z++) sumG += global[z];
  for (int z = 0; z < NUM_ZONES; z++)
    out[z] = (global[z] + PRIOR_GLOBAL) / (sumG + PRIOR_GLOBAL * NUM_ZONES);

  // 2. Ce a făcut jucătorul ăsta în jocul curent.
  float n = 0;
  for (int z = 0; z < NUM_ZONES; z++) n += p.freq[z];
  if (n > 0) {
    float w = n / (n + K_PLAYER);
    for (int z = 0; z < NUM_ZONES; z++) {
      float pz = (p.freq[z] + PRIOR_PLAYER) / (n + PRIOR_PLAYER * NUM_ZONES);
      out[z] = (1 - w) * out[z] + w * pz;
    }
  }

  // 3. Tiparul după ultimul șut (lanț Markov).
  if (p.last >= 0) {
    const float* row = p.trans[p.last];
    float st = 0;
    for (int z = 0; z < NUM_ZONES; z++) st += row[z];
    if (st > 0) {
      float w = MAX_TRANS * st / (st + K_TRANS);
      for (int z = 0; z < NUM_ZONES; z++) {
        float pz = (row[z] + PRIOR_PLAYER) / (st + PRIOR_PLAYER * NUM_ZONES);
        out[z] = (1 - w) * out[z] + w * pz;
      }
    }
  }
}

uint8_t PortarAI::chooseDive(const float probs[NUM_ZONES], float r1, float r2) const {
  if (r1 < RANDOM_DIVE) {
    uint8_t d = (uint8_t)(r2 * NUM_DIVES);
    return d < NUM_DIVES ? d : NUM_DIVES - 1;
  }

  // Scorul unui plonjon = șansa ca mingea să vină într-o zonă pe care o acoperă.
  float weight[NUM_DIVES], total = 0;
  for (int d = 0; d < NUM_DIVES; d++) {
    float s = 0;
    for (int z = 0; z < NUM_ZONES; z++)
      if (cover[d] & (1 << z)) s += probs[z];
    weight[d] = powf(s, SHARPNESS);
    total += weight[d];
  }

  float r = r2 * total;
  for (int d = 0; d < NUM_DIVES; d++) {
    r -= weight[d];
    if (r < 0) return d;
  }
  return DIVE_CENTER;
}

int8_t PortarAI::learn(uint8_t player, Outcome outcome, int8_t goalZone, uint8_t dive,
                       const float probs[NUM_ZONES]) {
  int8_t zone = -1;
  if (outcome == OUT_GOAL) {
    zone = goalZone;
  } else if (outcome == OUT_SAVE) {
    // Nu știm exact zona, doar că a fost una dintre cele acoperite de plonjon:
    // o presupunem pe cea mai probabilă.
    float best = -1;
    for (int z = 0; z < NUM_ZONES; z++)
      if ((cover[dive] & (1 << z)) && probs[z] > best) { best = probs[z]; zone = z; }
  }
  if (zone < 0 || zone >= NUM_ZONES) return -1;   // ratare: nu avem ce învăța

  Player& p = players[player & 1];
  p.freq[zone] += 1;
  if (p.last >= 0) p.trans[p.last][zone] += 1;
  p.last = zone;

  for (int z = 0; z < NUM_ZONES; z++) global[z] *= GLOBAL_DECAY;
  global[zone] += 1;
  globalShots++;
  return zone;
}

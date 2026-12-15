// Reglajele porții (placa #1). Tot ce se schimbă la machetă se schimbă aici.
#pragma once
#include <Arduino.h>
#include "protocol.h"

// ---------------- Pini ----------------
// Senzorii SW-420 din spatele porții, în ordinea zonelor din protocol.h:
//   stânga-sus, centru-sus, dreapta-sus, stânga-jos, centru-jos, dreapta-jos
const uint8_t PIN_ZONE[NUM_ZONES] = {32, 33, 25, 26, 27, 14};
const uint8_t PIN_KEEPER_HIT = 13;   // SW-420 lipit pe portar
const uint8_t PIN_BALL       = 34;   // TCRT5000 sub punctul de penalty (34 e doar intrare, e ok)
const uint8_t PIN_SERVO      = 18;
const uint8_t PIN_LED        = 2;    // LED-ul albastru de pe placă: aprins = portar armat

// ---------------- Senzori ----------------
// SW-420 dă HIGH când simte vibrație. Dacă ale voastre fac invers, puneți FALLING.
const int SENSOR_HIT_EDGE = RISING;
// TCRT5000 dă LOW când vede ceva aproape (mingea pe punct). Dacă al vostru face invers, puneți HIGH.
const int BALL_PRESENT_LEVEL = LOW;

// ---------------- Portarul ----------------
// Unghiurile servo pentru fiecare plonjon. „Stânga/dreapta” = din perspectiva celui care șutează.
// Se reglează cu teste/test_servo după ce montați portarul.
//                                     CENTRU  ST-SUS  ST-JOS  DR-SUS  DR-JOS
const uint8_t DIVE_ANGLE[NUM_DIVES] = {90,     125,    160,    55,     20};

// Ce zone acoperă fiecare plonjon (bitul z = zona z).
const uint8_t DIVE_COVER[NUM_DIVES] = {
  (1 << 1) | (1 << 4),  // centru: centru-sus + centru-jos
  (1 << 0),             // stânga-sus
  (1 << 3),             // stânga-jos
  (1 << 2),             // dreapta-sus
  (1 << 5),             // dreapta-jos
};

// ---------------- Timpi ----------------
const uint32_t BALL_STABLE_MS   = 500;   // cât timp trebuie să stea mingea pe punct ca să se armeze
const uint32_t SHOT_WINDOW_MS   = 1200;  // după cât timp fără nicio lovitură e „ratat”
const uint32_t SAVE_CONFIRM_MS  = 300;   // după ce mingea lovește portarul, mai așteptăm un gol din ricoșeu
const uint32_t KEEPER_IGNORE_MS = 220;   // senzorul de pe portar vibrează singur cât timp se mișcă servo-ul
const uint32_t ZONE_IGNORE_MS   = 0;     // creșteți dacă plonjonul zguduie cutia și dă goluri false
const uint32_t RESET_DELAY_MS   = 1500;  // după cât timp se ridică portarul
const uint32_t HEARTBEAT_MS     = 1000;

// Distanța de la punctul de penalty până la peretele din spate al porții (pentru viteza șutului).
const float SHOT_DISTANCE_M = 0.40f;

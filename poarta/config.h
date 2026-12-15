// Reglajele porții (placa #1). Tot ce se schimbă la machetă se schimbă aici.
#pragma once
#include <Arduino.h>
#include "protocol.h"

// ---------------- Pini ----------------
// Senzorii SW-420 lipiți pe „plasă” (cartonul din spatele porții). O rafală de vibrații = GOL (vezi GOAL_MIN_PULSES).
// Nu lăsați aici pini fără senzor legat: un pin în aer dă goluri false.
const uint8_t PIN_GOAL[] = {32, 33};
const uint8_t PIN_BALL       = 34;   // TCRT5000 sub punctul de penalty (34 e doar intrare, e ok)
const uint8_t PIN_SERVO      = 18;
const uint8_t PIN_LED        = 2;    // LED-ul albastru de pe placă: aprins = portar armat

// ---------------- Senzori ----------------
// SW-420 dă HIGH când simte vibrație. Dacă ale voastre fac invers, puneți FALLING.
const int SENSOR_HIT_EDGE = RISING;
// Modulul nostru („Tracker Sensor”) dă HIGH când vede mingea. Alte module TCRT5000 dau LOW.
const int BALL_PRESENT_LEVEL = HIGH;

// ---------------- Portarul ----------------
// Unghiurile servo pentru fiecare plonjon. „Stânga/dreapta” = din perspectiva celui care șutează.
// Se reglează cu teste/test_servo după ce montați portarul.
//                                     CENTRU  ST-SUS  ST-JOS  DR-SUS  DR-JOS
const uint8_t DIVE_ANGLE[NUM_DIVES] = {90,     125,    160,    55,     20};

// Servo de rotație continuă (360°): se comandă cu timp, nu cu unghi.
// Puneți false dacă montați un servo normal de 180° (atunci contează DIVE_ANGLE de mai sus).
const bool KEEPER_CONTINUOUS = true;
const int SERVO_STOP  = 90;    // comanda la care stă pe loc
// Câte milisecunde se mișcă (+ = stânga, - = dreapta). Și dusul, și întorsul trebuie să fie
// multipli de 20: servo-ul primește comenzi doar o dată la 20 ms, altfel nu revine la centru.
// Se reglează cu teste/test_servo_360.
//                               CENTRU  ST-SUS  ST-JOS  DR-SUS  DR-JOS
const int DIVE_MS[NUM_DIVES] = {0,      80,     120,    -40,    -60};
const int DIVE_SPEED[NUM_DIVES] = {0,   30,     30,     30,     40};
// Întoarcerea la centru, separat pentru fiecare plonjon (spre dreapta merge de ~2 ori mai repede).
// Nu ajunge la centru: creșteți viteza cu 2-4. Trece de centru: scădeți-o.
const int RETURN_MS[NUM_DIVES]    = {0, -40,    -60,    80,     120};
const int RETURN_SPEED[NUM_DIVES] = {0,  30,     40,    25,      30};

// ---------------- Timpi ----------------
const uint32_t BALL_STABLE_MS   = 1500;  // cât timp trebuie să stea mingea pe punct ca să se armeze
const uint32_t BALL_GONE_MS     = 8;     // mingea trebuie să lipsească atât ca să fie șut, nu doar un tremurat
const uint32_t SHOT_WINDOW_MS   = 1200;  // după cât timp fără nicio lovitură în plasă nu e gol
// Câte vibrații în GOAL_BURST_MS înseamnă gol. Goluri false: creșteți. Goluri nevăzute: scădeți.
// Pe Serial, după fiecare șut, apare „forta” = cel mai mare număr de vibrații simțit.
const uint16_t GOAL_MIN_PULSES  = 5;
const uint32_t GOAL_BURST_MS    = 100;
// Imediat după șut vibrează degetul și plonjonul, deci atunci cerem o lovitură mult mai tare.
const uint32_t GOAL_EARLY_MS     = 130;
const uint16_t GOAL_EARLY_PULSES = 20;
const uint32_t RESET_DELAY_MS   = 1500;  // după cât timp se ridică portarul
const uint32_t HEARTBEAT_MS     = 1000;

// Distanța de la punctul de penalty până la peretele din spate al porții (pentru viteza șutului).
const float SHOT_DISTANCE_M = 0.40f;

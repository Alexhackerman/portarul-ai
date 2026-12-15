// Toate ecranele de pe display (320x240, orizontal).
// Fontul din bibliotecă nu are diacritice, de aceea textele sunt scrise fără ele.
#pragma once
#include <stdint.h>
#include "protocol.h"
#include "joc.h"

#define MENU_ITEMS 3

void ecranInit();
void ecranMeniu(uint8_t selected, bool linkOk);
void ecranAsteapta(const Joc& joc);                  // „Portarul se gandeste...”
void ecranSuteaza(const Joc& joc);                   // „SUTEAZA!”
// Animația de gol / paradă / ratare. Durează ~1.5 s; tick() e chemat des (pentru LED-uri).
void ecranAnimatie(Outcome outcome, float speedKmh, void (*tick)());
void ecranAnaliza(const Joc& joc, const Msg& result);
void ecranFinal(const Joc& joc, bool newRecord, uint8_t record);
void ecranStatistici(const float probs[NUM_ZONES], uint32_t shots, uint8_t record);
void ecranMesaj(const char* title, const char* line1, const char* line2);

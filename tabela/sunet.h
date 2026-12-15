// Sunetele, redate de modulul DY-SV8F prin UART.
#pragma once
#include <stdint.h>

// Numărul melodiei = numele fișierului de pe modul (00001.mp3, 00002.mp3, ...). Vezi sunete/README.md.
enum Track : uint16_t {
  SND_WHISTLE = 1,   // fluierul arbitrului
  SND_CROWD,         // galerie, la începutul meciului
  SND_GOAL,          // „GOOOL!”
  SND_SAVE,          // „ooh” la paradă
  SND_MISS,          // ratare
  SND_ANTHEM,        // fragment din imn, la final pentru câștigător
  SND_FINAL,         // fluierul final, când nu e câștigător de sărbătorit
};

void sunetInit();
void sunetPlay(Track track);
void sunetStop();

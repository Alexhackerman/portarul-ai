// Protocolul ESP-NOW dintre poartă (placa #1) și tabelă (placa #2).
// Fișierul trebuie să fie IDENTIC în poarta/ și în tabela/.
#pragma once
#include <stdint.h>

// Schimbați valoarea dacă mai e o echipă în laborator care folosește tot codul ăsta.
#define PAIR_ID 0xBA12

#define NUM_DIVES 5
enum Dive : uint8_t {
  DIVE_CENTER = 0,
  DIVE_LEFT_HIGH,
  DIVE_LEFT_LOW,
  DIVE_RIGHT_HIGH,
  DIVE_RIGHT_LOW,
};

enum MsgType : uint8_t {
  MSG_ARM = 1,     // tabelă -> poartă: pregătește un penalty (player, seq)
  MSG_ABORT,       // tabelă -> poartă: anulează penalty-ul curent
  MSG_READY,       // poartă -> tabelă: portarul a ales colțul, se poate șuta
  MSG_RESULT,      // poartă -> tabelă: rezultatul penalty-ului
  MSG_HEARTBEAT,   // poartă -> tabelă: „sunt aici”, o dată pe secundă
};

enum Outcome : uint8_t { OUT_GOAL = 0, OUT_SAVE };   // OUT_SAVE = mingea n-a ajuns în plasă

// Nu e „packed”: ambele plăci sunt ESP32 cu același compilator, deci structura arată la fel,
// iar float-urile rămân aliniate (citirea lor nealiniată poate bloca ESP32-ul).
struct Msg {
  uint16_t pair;
  uint8_t type;
  uint8_t player;            // 0 sau 1 (în single player e mereu 0)
  uint8_t seq;               // numărul penalty-ului, ca să recunoaștem mesajele repetate
  uint8_t outcome;
  uint8_t dive;              // plonjonul ales de portar
  float speedKmh;
};

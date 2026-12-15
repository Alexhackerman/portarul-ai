// Protocolul ESP-NOW dintre poartă (placa #1) și tabelă (placa #2).
// Fișierul trebuie să fie IDENTIC în poarta/ și în tabela/.
#pragma once
#include <stdint.h>

// Schimbați valoarea dacă mai e o echipă în laborator care folosește tot codul ăsta.
#define PAIR_ID 0xBA12

#define NUM_ZONES 6
// Zonele porții, văzute din perspectiva celui care șutează:
//   0 stânga-sus   1 centru-sus   2 dreapta-sus
//   3 stânga-jos   4 centru-jos   5 dreapta-jos

#define NUM_DIVES 5
enum Dive : uint8_t {
  DIVE_CENTER = 0,
  DIVE_LEFT_HIGH,
  DIVE_LEFT_LOW,
  DIVE_RIGHT_HIGH,
  DIVE_RIGHT_LOW,
};

enum MsgType : uint8_t {
  MSG_ARM = 1,     // tabelă -> poartă: pregătește un penalty (player, seq, flags)
  MSG_ABORT,       // tabelă -> poartă: anulează penalty-ul curent
  MSG_STATS_REQ,   // tabelă -> poartă: trimite ce a învățat AI-ul în total
  MSG_READY,       // poartă -> tabelă: portarul a ales colțul, se poate șuta
  MSG_RESULT,      // poartă -> tabelă: rezultatul penalty-ului
  MSG_STATS,       // poartă -> tabelă: probs = memoria globală, shots = câte șuturi a văzut
  MSG_HEARTBEAT,   // poartă -> tabelă: „sunt aici”, o dată pe secundă
};

// Flag pentru MSG_ARM: e primul șut dintr-un joc nou, AI-ul uită sesiunea trecută.
#define ARM_NEW_GAME 0x01

enum Outcome : uint8_t { OUT_GOAL = 0, OUT_SAVE, OUT_MISS };

// Nu e „packed”: ambele plăci sunt ESP32 cu același compilator, deci structura arată la fel,
// iar float-urile rămân aliniate (citirea lor nealiniată poate bloca ESP32-ul).
struct Msg {
  uint16_t pair;
  uint8_t type;
  uint8_t player;            // 0 sau 1 (în single player e mereu 0)
  uint8_t seq;               // numărul penalty-ului, ca să recunoaștem mesajele repetate
  uint8_t flags;
  uint8_t outcome;
  int8_t zone;               // zona șutului, -1 = necunoscută (ratare)
  uint8_t dive;              // plonjonul ales de portar
  float probs[NUM_ZONES];    // ce a prezis AI-ul înainte de șut
  float speedKmh;
  uint32_t shots;
};

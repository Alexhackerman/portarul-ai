// Reglajele tabelei (placa #2).
#pragma once
#include <Arduino.h>

// ---------------- Pini ----------------
// Display ILI9341 pe SPI (VSPI): SCK 18, MOSI 23, MISO 19 sunt fixați de bibliotecă.
const uint8_t PIN_TFT_CS  = 15;
const uint8_t PIN_TFT_DC  = 2;
const uint8_t PIN_TFT_RST = 4;

const uint8_t PIN_BUZZER = 13;     // S de la buzzerul pasiv (KY-006); pinul "-" la GND, cel din mijloc liber

// Touchscreen-ul, pe pinii T_... ai display-ului.
const uint8_t PIN_T_CLK = 25;
const uint8_t PIN_T_CS  = 26;
const uint8_t PIN_T_DIN = 27;
const uint8_t PIN_T_DO  = 14;
// Valorile brute la marginea de sus și de jos a ecranului (din teste/test_touch).
const bool TOUCH_USE_X_FOR_VERTICAL = true;
const int TOUCH_TOP = 3730, TOUCH_BOTTOM = 290;

const uint8_t PIN_BOOT = 0;   // butonul BOOT de pe placă, rezervă pentru touch

// ---------------- Joc ----------------
const uint8_t SINGLE_KICKS  = 5;   // penalty-uri în single player
const uint8_t VERSUS_KICKS  = 5;   // penalty-uri de jucător în 1v1, înainte de moartea subită


// ---------------- Timpi ----------------
const uint32_t ARM_RETRY_MS     = 400;   // retrimitem cererea dacă poarta n-a răspuns
const uint32_t ARM_TIMEOUT_MS   = 3000;  // după atât, „Poarta nu raspunde”
const uint32_t LINK_TIMEOUT_MS  = 3000;  // fără heartbeat atâta timp = poarta e offline
const uint32_t LONG_PRESS_MS    = 1500;  // START ținut apăsat = înapoi la meniu

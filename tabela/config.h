// Reglajele tabelei (placa #2).
#pragma once
#include <Arduino.h>

// ---------------- Pini ----------------
// Display ILI9341 pe SPI (VSPI): SCK 18, MOSI 23, MISO 19 sunt fixați de bibliotecă.
const uint8_t PIN_TFT_CS  = 15;
const uint8_t PIN_TFT_DC  = 2;
const uint8_t PIN_TFT_RST = 4;

// DY-SV8F pe UART2. TX-ul ESP32 merge în RX-ul modulului.
const uint8_t PIN_SOUND_TX = 17;
const uint8_t PIN_SOUND_RX = 16;   // NU legați TX-ul modulului aici: alimentat la 5V, poate scoate 5V

const uint8_t PIN_LEDS = 13;       // prin rezistență de 330Ω la DIN-ul benzii

// Butoanele se leagă între pin și GND (pull-up intern).
const uint8_t PIN_BTN_UP    = 25;
const uint8_t PIN_BTN_DOWN  = 26;
const uint8_t PIN_BTN_START = 27;

// ---------------- Joc ----------------
const uint8_t SINGLE_KICKS  = 5;   // penalty-uri în single player
const uint8_t VERSUS_KICKS  = 5;   // penalty-uri de jucător în 1v1, înainte de moartea subită

// ---------------- Lumini și sunet ----------------
const uint8_t NUM_LEDS       = 30;
const uint8_t LED_BRIGHTNESS = 60;   // 0..255; mai mult cere mai mult curent de la sursă
const uint8_t SOUND_VOLUME   = 22;   // 0..30

// ---------------- Timpi ----------------
const uint32_t ARM_RETRY_MS     = 400;   // retrimitem cererea dacă poarta n-a răspuns
const uint32_t ARM_TIMEOUT_MS   = 3000;  // după atât, „Poarta nu raspunde”
const uint32_t LINK_TIMEOUT_MS  = 3000;  // fără heartbeat atâta timp = poarta e offline
const uint32_t ANALYSIS_MS      = 4000;  // cât stă ecranul cu analiza AI
const uint32_t LONG_PRESS_MS    = 1500;  // START ținut apăsat = înapoi la meniu

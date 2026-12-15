// Touchscreen-ul display-ului (cip XPT2046), citit direct, fără bibliotecă.
#pragma once
#include <Arduino.h>

class Touch {
 public:
  Touch(uint8_t clk, uint8_t cs, uint8_t din, uint8_t dout) : clk(clk), cs(cs), din(din), dout(dout) {}

  void begin() {
    pinMode(clk, OUTPUT);
    pinMode(cs, OUTPUT);
    pinMode(din, OUTPUT);
    pinMode(dout, INPUT_PULLDOWN);   // dacă nu e legat, citim 0 = neatins
    digitalWrite(cs, HIGH);
    digitalWrite(clk, LOW);
  }

  // true = ecranul e atins; rawX, rawY = valori brute 0..4095
  bool read(int& rawX, int& rawY) {
    digitalWrite(cs, LOW);
    int z1 = transfer(0xB1), z2 = transfer(0xC1);
    transfer(0x91);                  // prima citire după presiune e instabilă
    rawY = transfer(0x91);
    rawX = transfer(0xD1);
    transfer(0xD0);                  // oprește cipul până la următoarea citire
    digitalWrite(cs, HIGH);
    return z1 > 100 && z2 < 4000 && z1 + 4095 - z2 > 500;
  }

 private:
  int transfer(uint8_t cmd) {
    for (int8_t i = 7; i >= 0; i--) {
      digitalWrite(din, (cmd >> i) & 1);
      pulse();
    }
    digitalWrite(din, LOW);
    pulse();                         // un ceas de așteptare
    int v = 0;
    for (uint8_t i = 0; i < 12; i++) {
      v = (v << 1) | digitalRead(dout);
      pulse();
    }
    for (uint8_t i = 0; i < 3; i++) pulse();
    return v;
  }
  void pulse() {
    digitalWrite(clk, HIGH);
    delayMicroseconds(1);
    digitalWrite(clk, LOW);
    delayMicroseconds(1);
  }
  uint8_t clk, cs, din, dout;
};

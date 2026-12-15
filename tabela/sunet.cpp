#include <Arduino.h>
#include "sunet.h"
#include "config.h"

// Comenzile DY-SV8F: AA <comandă> <lungime> <date...> <suma tuturor octeților, pe 8 biți>
static void send(uint8_t cmd, const uint8_t* data, uint8_t len) {
  uint8_t sum = 0xAA + cmd + len;
  Serial2.write(0xAA);
  Serial2.write(cmd);
  Serial2.write(len);
  for (uint8_t i = 0; i < len; i++) {
    Serial2.write(data[i]);
    sum += data[i];
  }
  Serial2.write(sum);
}

void sunetInit() {
  Serial2.begin(9600, SERIAL_8N1, PIN_SOUND_RX, PIN_SOUND_TX);
  delay(300);   // modulul are nevoie de puțin timp după pornire
  uint8_t vol = SOUND_VOLUME;
  send(0x13, &vol, 1);
}

void sunetPlay(Track track) {
  uint8_t d[2] = {(uint8_t)(track >> 8), (uint8_t)track};
  send(0x07, d, 2);
}

void sunetStop() { send(0x04, nullptr, 0); }

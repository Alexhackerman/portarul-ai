// TEST SUNET (placa tabelei): buzzer pasiv KY-006. S -> D13, "-" -> GND, pinul din mijloc liber.
// Redă pe rând toate cele 6 sunete, la nesfârșit. Dacă toate sună ca același „biiip”, buzzerul e activ, nu pasiv.
#include "sunet.h"

const char* NAME[SND_COUNT] = {"", "fluier", "galerie", "gol", "parada", "castigator", "final"};

void setup() {
  Serial.begin(115200);
  sunetInit();
}

void loop() {
  for (int i = 1; i < SND_COUNT; i++) {
    Serial.println(NAME[i]);
    sunetPlay((Track)i);
    delay(i == SND_ANTHEM ? 6500 : 3500);
  }
}

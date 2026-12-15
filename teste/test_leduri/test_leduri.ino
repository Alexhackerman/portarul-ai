// TEST BANDĂ LED WS2812B (placa tabelei)
// 5V de la SURSĂ la +5V al benzii, GND comun, DIN prin rezistență de 330Ω la GPIO 13.
// Atenție la săgețile de pe bandă: firul de date intră pe capătul cu săgeata pornind de la el.
// Ar trebui să vedeți dungi albastru-grena care se rotesc.
#include <Adafruit_NeoPixel.h>

const uint8_t PIN_LEDS = 13;
const uint8_t NUM_LEDS = 30;

Adafruit_NeoPixel leds(NUM_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);

void setup() {
  leds.begin();
  leds.setBrightness(60);
}

void loop() {
  uint32_t t = millis() / 80;
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    bool blue = ((i + t) / 3) % 2;
    leds.setPixelColor(i, blue ? leds.Color(0, 77, 152) : leds.Color(165, 0, 68));
  }
  leds.show();
  delay(20);
}

#include <Adafruit_NeoPixel.h>
#include "leduri.h"
#include "config.h"

static Adafruit_NeoPixel strip(NUM_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);
static LedMode mode = LED_IDLE;
static uint32_t winColor = 0;
static uint32_t tStart = 0, tFrame = 0;

static const uint32_t EFFECT_MS = 3000;   // gol / paradă / ratare durează atât, apoi revin la IDLE

void ledInit() {
  strip.begin();
  strip.setBrightness(LED_BRIGHTNESS);
  strip.show();
}

void ledMode(LedMode m, uint32_t color) {
  mode = m;
  winColor = color;
  tStart = millis();
}

void ledUpdate() {
  uint32_t now = millis();
  if (now - tFrame < 30) return;   // ~33 de cadre pe secundă e destul
  tFrame = now;

  uint32_t t = now - tStart;
  if ((mode == LED_GOAL || mode == LED_SAVE || mode == LED_MISS) && t > EFFECT_MS) mode = LED_IDLE;

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint32_t c = 0;
    switch (mode) {
      case LED_IDLE: {
        uint8_t v = 15 + (uint8_t)(40 * (0.5f + 0.5f * sinf(now / 700.0f)));
        c = strip.Color(0, v / 2, v);
        break;
      }
      case LED_READY: {
        uint8_t v = 40 + (uint8_t)(120 * (0.5f + 0.5f * sinf(now / 180.0f)));
        c = strip.Color(v, v * 3 / 4, 0);
        break;
      }
      case LED_GOAL:
        c = ((i + t / 60) / 3) % 2 ? strip.Color(0, 77, 152) : strip.Color(165, 0, 68);
        break;
      case LED_SAVE:
        c = (t / 150) % 2 ? strip.Color(255, 0, 0) : 0;
        break;
      case LED_MISS: {
        uint8_t v = t < EFFECT_MS ? 120 - 120 * t / EFFECT_MS : 0;
        c = strip.Color(v, v, v);
        break;
      }
      case LED_WIN:
        c = ((i + t / 80) / 2) % 3 ? winColor : strip.Color(237, 187, 0);
        break;
    }
    strip.setPixelColor(i, c);
  }
  strip.show();
}

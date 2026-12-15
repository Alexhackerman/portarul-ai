// Animațiile benzii LED din jurul arenei. ledUpdate() se cheamă des din loop().
#pragma once
#include <stdint.h>

enum LedMode : uint8_t {
  LED_IDLE,    // albastru care „respiră”
  LED_READY,   // auriu care pulsează: se poate șuta
  LED_GOAL,    // dungi albastru-grena care se rotesc
  LED_SAVE,    // roșu intermitent
  LED_MISS,    // alb care se stinge
  LED_WIN,     // culoarea câștigătorului, care se rotește
};

void ledInit();
// color e folosit doar pentru LED_WIN (0xRRGGBB)
void ledMode(LedMode mode, uint32_t color = 0);
void ledUpdate();

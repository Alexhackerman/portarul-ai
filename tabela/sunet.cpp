#include <Arduino.h>
#include <esp_timer.h>
#include "sunet.h"
#include "config.h"

enum Kind : uint8_t { HOLD, TRILL, SLIDE };   // ton fix / alternare rapidă / alunecare de la f1 la f2
struct Note { uint16_t f1, f2, ms; Kind kind; };
#define N(f, ms) {f, 0, ms, HOLD}
#define P(ms) {0, 0, ms, HOLD}
#define END {0, 0, 0, HOLD}

enum { T_C6 = 1047, T_D6 = 1175, T_F6 = 1397, T_G6 = 1568, T_A6 = 1760, T_B6 = 1865 /* si bemol */, T_C7 = 2093, T_D7 = 2349 };

static const Note WHISTLE[] = {{2500, 2900, 450, TRILL}, END};
static const Note CROWD[] = {   // ta, ta, ta-ta-ta, ta-ta-ta-ta, ta-ta
  N(T_C7, 130), P(170), N(T_C7, 130), P(170), N(T_C7, 100), P(50), N(T_C7, 100), P(50), N(T_C7, 130), P(170),
  N(T_C7, 100), P(50), N(T_C7, 100), P(50), N(T_C7, 100), P(50), N(T_C7, 130), P(170), N(T_D7, 130), P(100), N(T_D7, 250), END};
static const Note GOAL[] = {{900, 2600, 500, SLIDE}, N(T_C7, 120), N(T_C7, 120), N(T_C7, 120), N(T_D7, 250), N(T_C7, 120), N(T_D7, 500), END};
static const Note SAVE[] = {{1500, 1900, 180, SLIDE}, {1900, 500, 700, SLIDE}, END};
static const Note ANTHEM[] = {
  N(T_C7, 320), N(T_D7, 240), N(T_C7, 80), N(T_A6, 320), N(T_A6, 320), N(T_G6, 240), N(T_A6, 80), N(T_B6, 240), N(T_A6, 400), P(80),
  N(T_B6, 320), N(T_G6, 240), N(T_C7, 80), N(T_A6, 480), N(T_F6, 320), N(T_D6, 240), N(T_G6, 80), N(T_C6, 600), END};
static const Note FINAL[] = {{2500, 2900, 250, TRILL}, P(120), {2500, 2900, 250, TRILL}, P(120), {2500, 2900, 900, TRILL}, END};

static const Note* const SONGS[SND_COUNT] = {nullptr, WHISTLE, CROWD, GOAL, SAVE, ANTHEM, FINAL};
static const uint16_t TICK_MS = 10;
static volatile int request = -1;   // melodia cerută de joc, preluată de timer

static void tick(void*) {
  static const Note* note = nullptr;
  static uint16_t t = 0, playing = 0;
  if (request >= 0) {
    note = SONGS[request];
    request = -1;
    t = 0;
  }
  if (note && t >= note->ms) { note++; t = 0; }
  if (note && note->ms == 0) note = nullptr;

  uint16_t f = 0;
  if (note) {
    f = note->f1;
    if (note->kind == TRILL && (t / 20) % 2) f = note->f2;
    if (note->kind == SLIDE) f = note->f1 + ((int32_t)note->f2 - note->f1) * t / note->ms;
    if (note->kind == HOLD && t + TICK_MS >= note->ms) f = 0;   // o mică pauză între note
    t += TICK_MS;
  }
  if (f != playing) {
    ledcWriteTone(PIN_BUZZER, f);
    playing = f;
  }
}

void sunetInit() {
  ledcAttach(PIN_BUZZER, 2000, 10);
  ledcWriteTone(PIN_BUZZER, 0);
  esp_timer_create_args_t args = {};
  args.callback = tick;
  args.name = "sunet";
  esp_timer_handle_t timer;
  esp_timer_create(&args, &timer);
  esp_timer_start_periodic(timer, TICK_MS * 1000);
}

void sunetPlay(Track track) { request = track; }
void sunetStop() { request = SND_NONE; }

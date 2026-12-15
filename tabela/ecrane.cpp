#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <math.h>
#include <stdio.h>
#include "ecrane.h"
#include "config.h"

static Adafruit_ILI9341 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
static const uint16_t C_BG = rgb(10, 14, 30);
static const uint16_t C_PANEL = rgb(30, 34, 55);
static const uint16_t C_BLUE = rgb(0, 77, 152);
static const uint16_t C_GARNET = rgb(165, 0, 68);
static const uint16_t C_GOLD = rgb(237, 187, 0);
static const uint16_t C_WHITE = rgb(255, 255, 255);
static const uint16_t C_GREY = rgb(130, 130, 145);
static const uint16_t C_GREEN = rgb(40, 200, 80);
static const uint16_t C_RED = rgb(230, 50, 50);
// Culorile jucătorilor pe fundal închis: albastru deschis și grena deschis, ca să se citească.
static const uint16_t C_PLAYER[2] = {rgb(80, 150, 240), rgb(230, 60, 120)};

static const char* ZONE_NAME[NUM_ZONES] = {"STANGA-SUS", "CENTRU-SUS", "DREAPTA-SUS",
                                           "STANGA-JOS", "CENTRU-JOS", "DREAPTA-JOS"};

// ---------------- Ajutoare de desen ----------------
static void centerText(const char* s, int16_t y, uint8_t size, uint16_t color, int16_t cx = 160) {
  int16_t x1, y1;
  uint16_t w, h;
  tft.setTextSize(size);
  tft.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  tft.setTextColor(color);
  tft.setCursor(cx - w / 2, y);
  tft.print(s);
}

static void stripes(int16_t y, int16_t h) {
  for (int16_t x = 0; x < 320; x += 40) {
    tft.fillRect(x, y, 20, h, C_BLUE);
    tft.fillRect(x + 20, y, 20, h, C_GARNET);
  }
}

static void header(const char* title) {
  tft.fillScreen(C_BG);
  stripes(0, 6);
  centerText(title, 14, 2, C_GOLD);
}

static void footer(const char* s) { centerText(s, 226, 1, C_GREY); }

static void wait(uint32_t ms, void (*tick)()) {
  uint32_t t = millis();
  while (millis() - t < ms) {
    if (tick) tick();
    delay(5);
  }
}

// Bulinele cu istoricul penalty-urilor: verde = gol, roșu = fără gol, gol = încă netras.
static void drawDots(const Joc& j, int16_t y) {
  uint8_t most = j.kicks[0] > j.kicks[1] ? j.kicks[0] : j.kicks[1];
  uint8_t slots = most > j.regulation ? most : j.regulation;
  uint8_t first = slots > 8 ? slots - 8 : 0;   // în moartea subită arătăm ultimele 8

  for (uint8_t p = 0; p < j.players(); p++) {
    int16_t row = y + p * 30;
    if (p == j.shooter && !j.over) {
      tft.setTextSize(2);
      tft.setTextColor(C_GOLD);
      tft.setCursor(4, row - 7);
      tft.print(">");
    }
    tft.setTextSize(2);
    tft.setTextColor(j.mode == MODE_SINGLE ? C_WHITE : C_PLAYER[p]);
    tft.setCursor(20, row - 7);
    tft.print(j.mode == MODE_SINGLE ? "TU" : (p == 0 ? "J1" : "J2"));

    for (uint8_t i = first; i < slots; i++) {
      int16_t x = 74 + (i - first) * 26;
      if (i < j.kicks[p] && i < MAX_HISTORY) tft.fillCircle(x, row, 9, j.history[p][i] ? C_GREEN : C_RED);
      else if (i < j.kicks[p]) tft.fillCircle(x, row, 9, C_GREY);
      else tft.drawCircle(x, row, 9, C_GREY);
    }
    char buf[4];
    snprintf(buf, sizeof(buf), "%u", j.goals[p]);
    tft.setTextColor(C_WHITE);
    tft.setCursor(290, row - 7);
    tft.print(buf);
  }
}

// Poarta împărțită în 6 zone, colorate după cât de probabil credea AI-ul că tragi acolo.
static void drawGoalGrid(int16_t x0, int16_t y0, int16_t w, int16_t h,
                         const float probs[NUM_ZONES], int8_t ballZone, int8_t dive) {
  int16_t cw = w / 3, ch = h / 2;
  float maxP = 0.01f;
  for (int z = 0; z < NUM_ZONES; z++) maxP = probs[z] > maxP ? probs[z] : maxP;

  for (int z = 0; z < NUM_ZONES; z++) {
    int16_t cx = x0 + (z % 3) * cw, cy = y0 + (z / 3) * ch;
    float k = probs[z] / maxP;
    tft.fillRect(cx, cy, cw, ch, rgb(40 + (uint8_t)(180 * k), 25, 40 + (uint8_t)(180 * (1 - k))));
    tft.drawRect(cx, cy, cw, ch, C_GREY);
    char buf[6];
    snprintf(buf, sizeof(buf), "%d%%", (int)lroundf(probs[z] * 100));
    centerText(buf, cy + ch / 2 - 7, 2, C_WHITE, cx + cw / 2);
  }
  // bara și stâlpii
  tft.fillRect(x0 - 4, y0 - 4, w + 8, 4, C_WHITE);
  tft.fillRect(x0 - 4, y0 - 4, 4, h + 4, C_WHITE);
  tft.fillRect(x0 + w, y0 - 4, 4, h + 4, C_WHITE);

  if (ballZone >= 0 && ballZone < NUM_ZONES) {
    int16_t bx = x0 + (ballZone % 3) * cw + cw - 11, by = y0 + (ballZone / 3) * ch + 11;
    tft.fillCircle(bx, by, 7, C_WHITE);
    tft.drawCircle(bx, by, 7, C_BG);
  }
  if (dive >= 0 && dive < NUM_DIVES) {
    // portarul: o linie groasă din mijlocul porții, înclinată spre plonjon
    static const float ANGLE[NUM_DIVES] = {0, -35, -70, 35, 70};
    float a = ANGLE[dive] * 3.14159f / 180;
    int16_t px = x0 + w / 2, py = y0 + h;
    int16_t ex = px + sinf(a) * h * 0.85f, ey = py - cosf(a) * h * 0.85f;
    for (int8_t o = -3; o <= 3; o++) tft.drawLine(px + o, py, ex + o, ey, C_GOLD);
    tft.fillCircle(ex, ey, 7, C_GOLD);
  }
}

static void gameTitle(const Joc& j, char* buf, size_t n) {
  if (j.mode == MODE_SINGLE) snprintf(buf, n, "PENALTY %u/%u", j.kicks[0] + 1, j.regulation);
  else if (j.suddenDeath()) snprintf(buf, n, "MOARTE SUBITA");
  else snprintf(buf, n, "1 VS 1 - RUNDA %u", j.kicks[j.shooter] + 1);
}

// ---------------- Ecranele ----------------
void ecranInit() {
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(C_BG);
}

void ecranMeniu(uint8_t selected, bool linkOk) {
  static const char* ITEMS[MENU_ITEMS] = {"1 JUCATOR", "1 VS 1", "STATISTICI AI"};
  tft.fillScreen(C_BG);
  stripes(0, 6);
  stripes(234, 6);
  centerText("PORTARUL AI", 26, 3, C_GOLD);
  for (uint8_t i = 0; i < MENU_ITEMS; i++) {
    int16_t y = 74 + i * 42;
    bool sel = i == selected;
    tft.fillRoundRect(50, y, 220, 32, 6, sel ? C_GOLD : C_PANEL);
    centerText(ITEMS[i], y + 9, 2, sel ? C_BG : C_WHITE);
  }
  centerText(linkOk ? "POARTA CONECTATA" : "POARTA DECONECTATA", 206, 1, linkOk ? C_GREEN : C_RED);
  centerText("SUS / JOS + START", 220, 1, C_GREY);
}

void ecranAsteapta(const Joc& j) {
  char title[24];
  gameTitle(j, title, sizeof(title));
  header(title);
  if (j.mode == MODE_VERSUS) {
    centerText(j.shooter == 0 ? "JUCATORUL 1" : "JUCATORUL 2", 50, 2, C_PLAYER[j.shooter]);
  }
  centerText("PORTARUL SE GANDESTE...", 90, 2, C_WHITE);
  drawDots(j, 160);
}

void ecranSuteaza(const Joc& j) {
  char title[24];
  gameTitle(j, title, sizeof(title));
  header(title);
  if (j.mode == MODE_VERSUS) {
    centerText(j.shooter == 0 ? "JUCATORUL 1" : "JUCATORUL 2", 40, 2, C_PLAYER[j.shooter]);
  }
  centerText("SUTEAZA!", 68, 5, C_GOLD);
  centerText("pune mingea pe punct si trage", 120, 1, C_GREY);
  drawDots(j, 160);
}

void ecranAnimatie(Outcome outcome, float speedKmh, void (*tick)()) {
  char speed[16] = "";
  if (speedKmh > 0.5f) snprintf(speed, sizeof(speed), "%.0f km/h", speedKmh);

  for (uint8_t f = 0; f < 8; f++) {
    if (outcome == OUT_GOAL) {
      for (int16_t x = -80; x < 320; x += 80) {   // dungi blaugrana care se mișcă
        tft.fillRect(x + f * 10, 0, 40, 240, C_BLUE);
        tft.fillRect(x + f * 10 + 40, 0, 40, 240, C_GARNET);
      }
      tft.fillRoundRect(50, 75, 220, 90, 10, C_BG);
      centerText("GOOOL!", 90, 5, f % 2 ? C_GOLD : C_WHITE);
    } else if (outcome == OUT_SAVE) {
      tft.fillScreen(f % 2 ? C_RED : C_BG);
      tft.fillRoundRect(50, 75, 220, 90, 10, C_BG);
      centerText("PARAT!", 90, 5, C_WHITE);
    } else {
      if (f == 0) {
        tft.fillScreen(C_PANEL);
        tft.fillRoundRect(50, 75, 220, 90, 10, C_BG);
        centerText("RATAT!", 90, 5, C_GREY);
      }
    }
    if (speed[0]) centerText(speed, 140, 2, C_WHITE);
    wait(180, tick);
  }
}

void ecranAnaliza(const Joc& j, const Msg& r) {
  char buf[24];
  if (j.mode == MODE_SINGLE) header("ANALIZA AI");
  else {
    snprintf(buf, sizeof(buf), "ANALIZA - J%u", r.player + 1);
    header(buf);
  }
  drawGoalGrid(16, 50, 180, 96, r.probs, r.zone, r.dive);

  static const char* RESULT[3] = {"GOL", "PARAT", "RATAT"};
  static const uint16_t COLOR[3] = {C_GREEN, C_GOLD, C_GREY};
  centerText(RESULT[r.outcome], 54, 3, COLOR[r.outcome], 262);
  if (r.speedKmh > 0.5f) {
    snprintf(buf, sizeof(buf), "%.0f km/h", r.speedKmh);
    centerText(buf, 86, 2, C_WHITE, 262);
  }
  if (r.outcome == OUT_GOAL && r.zone >= 0) {
    snprintf(buf, sizeof(buf), "AI credea %d%%", (int)lroundf(r.probs[r.zone] * 100));
    centerText(buf, 112, 1, C_GREY, 262);
    centerText("ca tragi acolo", 124, 1, C_GREY, 262);
  } else if (r.outcome == OUT_SAVE) {
    centerText("AI-ul te-a", 112, 1, C_GOLD, 262);
    centerText("citit!", 124, 1, C_GOLD, 262);
  } else {
    centerText("pe langa poarta", 112, 1, C_GREY, 262);
  }
  drawDots(j, 172);
}

void ecranFinal(const Joc& j, bool newRecord, uint8_t record) {
  char buf[32];
  header("FINAL");
  if (j.mode == MODE_SINGLE) {
    snprintf(buf, sizeof(buf), "%u / %u GOLURI", j.goals[0], j.regulation);
    centerText(buf, 48, 3, C_WHITE);
    static const char* VERDICT[] = {"AI-UL A CASTIGAT", "AI-UL A CASTIGAT", "PORTARUL TE-A CITIT",
                                    "BINE JUCAT", "CLASA MONDIALA", "LEGENDA BLAUGRANA"};
    uint8_t g = j.goals[0] * 5 / (j.regulation ? j.regulation : 1);
    centerText(VERDICT[g > 5 ? 5 : g], 88, 2, C_GOLD);
    if (newRecord) centerText("RECORD NOU!", 116, 2, C_GREEN);
    else {
      snprintf(buf, sizeof(buf), "record: %u/%u", record, j.regulation);
      centerText(buf, 116, 2, C_GREY);
    }
    drawDots(j, 170);
  } else {
    snprintf(buf, sizeof(buf), "J1  %u - %u  J2", j.goals[0], j.goals[1]);
    centerText(buf, 44, 3, C_WHITE);
    if (j.winner >= 0) {
      snprintf(buf, sizeof(buf), "CASTIGA JUCATORUL %u", j.winner + 1);
      centerText(buf, 84, 2, C_PLAYER[j.winner]);
    }
    if (j.suddenDeath()) centerText("dupa moarte subita", 108, 1, C_GREY);
    drawDots(j, 150);
  }
  footer("START = MENIU");
}

void ecranStatistici(const float probs[NUM_ZONES], uint32_t shots, uint8_t record) {
  char buf[24];
  header("CE A INVATAT AI-UL");
  drawGoalGrid(16, 50, 180, 96, probs, -1, -1);

  int best = 0;
  for (int z = 1; z < NUM_ZONES; z++) if (probs[z] > probs[best]) best = z;
  snprintf(buf, sizeof(buf), "%lu", (unsigned long)shots);
  centerText(buf, 52, 3, C_WHITE, 262);
  centerText("suturi vazute", 80, 1, C_GREY, 262);
  centerText("lumea trage des:", 104, 1, C_GREY, 262);
  centerText(shots ? ZONE_NAME[best] : "-", 118, 1, C_GOLD, 262);

  snprintf(buf, sizeof(buf), "RECORD 1 JUCATOR: %u/%u", record, SINGLE_KICKS);
  centerText(buf, 176, 2, C_WHITE);
  footer("START = MENIU");
}

void ecranMesaj(const char* title, const char* line1, const char* line2) {
  header(title);
  centerText(line1, 100, 2, C_WHITE);
  centerText(line2, 140, 1, C_GREY);
}

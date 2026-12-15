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

// Poarta, cu portarul înclinat în colțul în care a sărit.
static void drawGoal(int16_t x0, int16_t y0, int16_t w, int16_t h, uint8_t dive, bool goal) {
  for (int16_t x = x0; x <= x0 + w; x += 15) tft.drawFastVLine(x, y0, h, C_PANEL);   // plasa
  for (int16_t y = y0; y <= y0 + h; y += 12) tft.drawFastHLine(x0, y, w, C_PANEL);
  tft.fillRect(x0 - 4, y0 - 4, w + 8, 4, C_WHITE);
  tft.fillRect(x0 - 4, y0 - 4, 4, h + 4, C_WHITE);
  tft.fillRect(x0 + w, y0 - 4, 4, h + 4, C_WHITE);
  static const float ANGLE[NUM_DIVES] = {0, -35, -70, 35, 70};
  float a = ANGLE[dive % NUM_DIVES] * 3.14159f / 180;
  int16_t px = x0 + w / 2, py = y0 + h;
  int16_t ex = px + sinf(a) * h * 0.85f, ey = py - cosf(a) * h * 0.85f;
  for (int8_t o = -3; o <= 3; o++) tft.drawLine(px + o, py, ex + o, ey, goal ? C_GREY : C_GOLD);
  tft.fillCircle(ex, ey, 7, goal ? C_GREY : C_GOLD);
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
  static const char* ITEMS[MENU_ITEMS] = {"1 JUCATOR", "1 VS 1"};
  tft.fillScreen(C_BG);
  stripes(0, 6);
  stripes(234, 6);
  centerText("PORTARUL", 26, 3, C_GOLD);
  for (uint8_t i = 0; i < MENU_ITEMS; i++) {
    int16_t y = 86 + i * 48;
    bool sel = i == selected;
    tft.fillRoundRect(50, y, 220, 32, 6, sel ? C_GOLD : C_PANEL);
    centerText(ITEMS[i], y + 9, 2, sel ? C_BG : C_WHITE);
  }
  centerText(linkOk ? "POARTA CONECTATA" : "POARTA DECONECTATA", 206, 1, linkOk ? C_GREEN : C_RED);
  centerText("ATINGE MODUL DE JOC", 220, 1, C_GREY);
}

void ecranAsteapta(const Joc& j) {
  char title[24];
  gameTitle(j, title, sizeof(title));
  header(title);
  if (j.mode == MODE_VERSUS) {
    centerText(j.shooter == 0 ? "JUCATORUL 1" : "JUCATORUL 2", 50, 2, C_PLAYER[j.shooter]);
  }
  centerText("PORTARUL SE PREGATESTE", 90, 2, C_WHITE);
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

void ecranAnimatie(Outcome outcome, float speedKmh) {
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
    } else {
      tft.fillScreen(f % 2 ? C_RED : C_BG);
      tft.fillRoundRect(50, 75, 220, 90, 10, C_BG);
      centerText("PARAT!", 90, 5, C_WHITE);
    }
    if (speed[0]) centerText(speed, 140, 2, C_WHITE);
    delay(180);
  }
}

void ecranScor(const Joc& j, const Msg& r) {
  bool goal = r.outcome == OUT_GOAL;
  char buf[24];
  header("SCOR");
  drawGoal(16, 50, 180, 96, r.dive, goal);
  centerText(goal ? "GOL" : "PARAT", 64, 3, goal ? C_GREEN : C_RED, 262);
  if (r.speedKmh > 0.5f) {
    snprintf(buf, sizeof(buf), "%.0f km/h", r.speedKmh);
    centerText(buf, 104, 2, C_WHITE, 262);
  }
  drawDots(j, 172);
  centerText("SCOATE MINGEA, APOI ATINGE", 226, 1, C_GREY);
}

void ecranFinal(const Joc& j, bool newRecord, uint8_t record) {
  char buf[32];
  header("FINAL");
  if (j.mode == MODE_SINGLE) {
    snprintf(buf, sizeof(buf), "%u / %u GOLURI", j.goals[0], j.regulation);
    centerText(buf, 48, 3, C_WHITE);
    static const char* VERDICT[] = {"PORTARUL CASTIGA", "PORTARUL CASTIGA", "MAI ANTRENEAZA-TE",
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
  footer("ATINGE = MENIU");
}

void ecranMesaj(const char* title, const char* line1, const char* line2) {
  header(title);
  centerText(line1, 100, 2, C_WHITE);
  centerText(line2, 140, 1, C_GREY);
}

// TEST TOUCHSCREEN (placa tabelei). T_CLK->D25, T_CS->D26, T_DIN->D27, T_DO->D14.
// Atingeți pătratele 1, 2, 3, 4 în ordine: fiecare se face verde, iar pe Serial apar valorile brute.
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include "touch.h"

Adafruit_ILI9341 tft(15, 2, 4);
Touch touch(25, 26, 27, 14);

const int X[4] = {0, 260, 0, 260}, Y[4] = {0, 0, 180, 180};
int rx[4], ry[4], n = 0;

void square(int i, uint16_t color) {
  tft.fillRect(X[i], Y[i], 60, 60, color);
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(X[i] + 22, Y[i] + 20);
  tft.print(i + 1);
}

void message(const char* text) {
  tft.fillRect(60, 100, 200, 40, ILI9341_BLACK);
  tft.setTextSize(2);
  tft.setCursor(88, 112);
  tft.print(text);
}

void setup() {
  Serial.begin(115200);
  touch.begin();
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(ILI9341_BLACK);
  for (int i = 0; i < 4; i++) square(i, ILI9341_BLUE);
  message("Apasa pe 1");
}

void loop() {
  static bool was = false;
  static uint32_t tPrint = 0;
  int x, y;
  bool now = touch.read(x, y);
  if (now && !was && n < 4) {
    delay(40);                       // așteptăm să se așeze degetul
    if (touch.read(x, y)) {
      rx[n] = x;
      ry[n] = y;
      Serial.printf("patrat %d: x=%d y=%d\n", n + 1, x, y);
      square(n++, ILI9341_DARKGREEN);
      char t[16];
      snprintf(t, sizeof(t), "Apasa pe %d", n + 1);
      message(n < 4 ? t : "  GATA!");
      delay(250);
    } else now = false;
  }
  was = now;
  if (millis() - tPrint > 3000) {
    tPrint = millis();
    if (n < 4) Serial.printf("astept %d (brut x=%d y=%d)\n", n + 1, x, y);
    else Serial.printf("GATA 1:%d,%d 2:%d,%d 3:%d,%d 4:%d,%d\n", rx[0], ry[0], rx[1], ry[1], rx[2], ry[2], rx[3], ry[3]);
  }
  delay(20);
}

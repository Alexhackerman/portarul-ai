// TEST DISPLAY ILI9341 (placa tabelei)
// VCC->3V3, GND->GND, CS->15, RESET->4, DC->2, SDI(MOSI)->23, SCK->18, LED->3V3, SDO(MISO)->19.
// Ar trebui să vedeți ecranul colorat pe rând, apoi un text și o minge.
// Ecran alb și gol = de obicei un fir greșit la CS, DC sau RESET.
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

Adafruit_ILI9341 tft(15, 2, 4);

void setup() {
  Serial.begin(115200);
  tft.begin();
  tft.setRotation(1);
  Serial.printf("Display ID: 0x%02X (orice in afara de 0x00/0xFF e semn bun)\n",
                tft.readcommand8(ILI9341_RDSELFDIAG));

  uint16_t colors[] = {ILI9341_RED, ILI9341_GREEN, ILI9341_BLUE, ILI9341_WHITE};
  for (uint16_t c : colors) { tft.fillScreen(c); delay(400); }

  tft.fillScreen(tft.color565(10, 14, 30));
  for (int x = 0; x < 320; x += 40) {
    tft.fillRect(x, 0, 20, 10, tft.color565(0, 77, 152));
    tft.fillRect(x + 20, 0, 20, 10, tft.color565(165, 0, 68));
  }
  tft.setTextColor(tft.color565(237, 187, 0));
  tft.setTextSize(3);
  tft.setCursor(55, 60);
  tft.print("PORTARUL AI");
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(70, 190);
  tft.print("Display OK!");
  tft.fillCircle(160, 135, 30, ILI9341_WHITE);
  tft.fillCircle(160, 135, 10, ILI9341_BLACK);
  Serial.println("Gata.");
}

void loop() {}

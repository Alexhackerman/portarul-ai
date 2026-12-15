// TEST SERVO (placa porții)
// Servo-ul: semnal la GPIO 18, + la 5V de la SURSĂ (nu de la ESP32), - la GND comun.
// Serial Monitor la 115200, apoi trimiteți:
//   0..4  = mergi la plonjonul respectiv (0 centru, 1 st-sus, 2 st-jos, 3 dr-sus, 4 dr-jos)
//   + / - = mută plonjonul curent cu 5 grade (pentru calibrare)
//   p     = afișează unghiurile, gata de copiat în poarta/config.h
#include <ESP32Servo.h>

const uint8_t PIN_SERVO = 18;
uint8_t angle[5] = {90, 125, 160, 55, 20};
const char* NAME[5] = {"centru", "stanga-sus", "stanga-jos", "dreapta-sus", "dreapta-jos"};

Servo keeper;
uint8_t current = 0;

void go(uint8_t d) {
  current = d;
  keeper.write(angle[d]);
  Serial.printf("%s -> %u grade\n", NAME[d], angle[d]);
}

void setup() {
  Serial.begin(115200);
  keeper.setPeriodHertz(50);
  keeper.attach(PIN_SERVO, 500, 2400);
  go(0);
  Serial.println("Trimite 0..4, + / - sau p");
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c >= '0' && c <= '4') go(c - '0');
  else if (c == '+' && angle[current] <= 175) { angle[current] += 5; go(current); }
  else if (c == '-' && angle[current] >= 5) { angle[current] -= 5; go(current); }
  else if (c == 'p') {
    Serial.printf("const uint8_t DIVE_ANGLE[NUM_DIVES] = {%u, %u, %u, %u, %u};\n",
                  angle[0], angle[1], angle[2], angle[3], angle[4]);
  }
}

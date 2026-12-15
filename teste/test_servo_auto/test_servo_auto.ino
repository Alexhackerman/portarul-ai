// TEST SERVO AUTOMAT (placa porții) – merge fără laptop, doar cu încărcătorul.
// Placa de extensie: jumperul pe 5V, servo pe rândul D18 (galben S, roșu V, albastru G).
// FĂRĂ braț pe servo și FĂRĂ senzori legați cât timp jumperul e pe 5V!
// După 5 secunde servo-ul merge la centru, apoi încet stânga - centru - dreapta - centru.
#include <ESP32Servo.h>

const uint8_t PIN_SERVO = 18;
const uint8_t TARGET[] = {120, 90, 60, 90};
Servo keeper;
int angle = 90;

// Mișcare în pași mici, ca servo-ul să nu tragă mult curent deodată.
void slowTo(int target) {
  while (angle != target) {
    angle += target > angle ? 1 : -1;
    keeper.write(angle);
    delay(20);
  }
  Serial.printf("%d grade\n", angle);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Pornit. Servo-ul se misca in 5 secunde...");
  delay(5000);
  keeper.setPeriodHertz(50);
  keeper.attach(PIN_SERVO, 500, 2400);
  keeper.write(90);
  delay(3000);
}

void loop() {
  for (uint8_t t : TARGET) {
    slowTo(t);
    delay(2000);
  }
}

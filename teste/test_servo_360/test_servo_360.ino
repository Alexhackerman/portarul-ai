// TEST SERVO DE 360° (placa porții): găsim cât timp trebuie să se miște portarul.
// Serial Monitor la 115200, linie nouă la final:
//   L80 = stânga 80 ms    R80 = dreapta 80 ms    (maxim 400)
//   S30 = viteza (5..90)  T90 = comanda de stop (80..100)
#include <ESP32Servo.h>

const uint8_t PIN_SERVO = 18;
Servo keeper;
int stopCmd = 90, speedCmd = 30;

void run(int dir, int ms) {
  keeper.write(stopCmd + dir * speedCmd);
  delay(ms);
  keeper.write(stopCmd);
  Serial.printf("%s %d ms, viteza %d\n", dir > 0 ? "stanga" : "dreapta", ms, speedCmd);
}

void setup() {
  Serial.begin(115200);
  keeper.setPeriodHertz(50);
  keeper.attach(PIN_SERVO, 500, 2400);
  keeper.write(stopCmd);
  Serial.println("Gata. Sta pe loc.");
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c != 'L' && c != 'R' && c != 'S' && c != 'T') return;
  int v = Serial.parseInt();
  if (c == 'L') run(1, constrain(v, 0, 400));
  else if (c == 'R') run(-1, constrain(v, 0, 400));
  else if (c == 'S') { speedCmd = constrain(v, 5, 90); Serial.printf("viteza %d\n", speedCmd); }
  else { stopCmd = constrain(v, 80, 100); keeper.write(stopCmd); Serial.printf("stop %d\n", stopCmd); }
}

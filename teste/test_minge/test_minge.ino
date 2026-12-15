// TEST SENZOR MINGE TCRT5000 (placa porții)
// TCRT5000: VCC la 3V3, GND la GND, DO la GPIO 34.
// Puneți mingea pe gaură și luați-o: pe Serial Monitor (115200) apare „PE PUNCT” / „A PLECAT”.
// Dacă nu se schimbă, reglați potențiometrul de pe modul (LED-ul verde de pe modul trebuie
// să se aprindă doar când mingea e pe punct).

const uint8_t PIN_BALL = 34;
const int BALL_PRESENT_LEVEL = HIGH;

int last = -1;
uint32_t since;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BALL, INPUT);
  Serial.println("Puneti mingea pe punct...");
}

void loop() {
  int present = digitalRead(PIN_BALL) == BALL_PRESENT_LEVEL;
  if (present != last) {
    if (last != -1) Serial.printf("(starea anterioara a durat %lu ms)\n", (unsigned long)(millis() - since));
    Serial.println(present ? "PE PUNCT" : "A PLECAT");
    last = present;
    since = millis();
  }
  static uint32_t tPrint = 0;
  if (millis() - tPrint > 1000) {   // starea curentă, o dată pe secundă
    tPrint = millis();
    Serial.printf("acum: %s (pin %s)\n", present ? "PE PUNCT" : "liber", digitalRead(PIN_BALL) ? "HIGH" : "LOW");
  }
}

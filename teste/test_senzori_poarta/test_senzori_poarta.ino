// TEST SENZORI (placa porții): cei 2 SW-420 de pe plasă (D32, D33) și senzorul de minge (D34).
// Numără loviturile și de câte ori a fost pusă mingea; totalul apare pe Serial (115200) la 2 secunde.
// Nu simte loviturile: rotiți potențiometrul albastru de pe SW-420. Numără singur: sensibilitate prea mare.
const uint8_t PIN_NET[2] = {32, 33};
const uint8_t PIN_BALL = 34;   // HIGH = mingea e pe punct

volatile uint32_t hits[2], lastUs[2];

void IRAM_ATTR onHit(void* arg) {
  uint8_t i = (uint8_t)(uintptr_t)arg;
  uint32_t now = micros();
  if (now - lastUs[i] > 150000) hits[i] = hits[i] + 1;   // o lovitură = un singur număr
  lastUs[i] = now;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BALL, INPUT);
  for (uint8_t i = 0; i < 2; i++) {
    pinMode(PIN_NET[i], INPUT);
    attachInterruptArg(digitalPinToInterrupt(PIN_NET[i]), onHit, (void*)(uintptr_t)i, RISING);
  }
}

void loop() {
  static bool ball = false;
  static uint32_t placed = 0, tPrint = 0;
  bool now = digitalRead(PIN_BALL);
  if (now && !ball) placed++;
  ball = now;
  if (millis() - tPrint > 2000) {
    tPrint = millis();
    Serial.printf("D32: %lu  D33: %lu  minge pusa: %lu (acum %s)\n", (unsigned long)hits[0],
                  (unsigned long)hits[1], (unsigned long)placed, ball ? "PE PUNCT" : "lipsa");
  }
  delay(20);
}

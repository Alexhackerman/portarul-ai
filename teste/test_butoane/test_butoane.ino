// TEST BUTOANE (placa tabelei)
// Fiecare buton: un picior la pin, piciorul din colțul opus la GND. Pe breadboard, peste șanțul din mijloc.
// Pe Serial Monitor (115200) apare butonul apăsat.

const uint8_t PINS[3] = {25, 26, 27};
const char* NAME[3] = {"SUS", "JOS", "START"};
bool prev[3] = {true, true, true};

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 3; i++) pinMode(PINS[i], INPUT_PULLUP);
  Serial.println("Apasa butoanele...");
}

void loop() {
  for (uint8_t i = 0; i < 3; i++) {
    bool now = digitalRead(PINS[i]);
    if (prev[i] && !now) Serial.printf("%s apasat\n", NAME[i]);
    prev[i] = now;
  }
  delay(20);  // debounce simplu
}

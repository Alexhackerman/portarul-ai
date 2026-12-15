// TEST SENZORI SW-420 (placa porții)
// Fiecare SW-420: VCC la 3V3, GND la GND, DO la pinul zonei.
// Loviți plăcuța cu mingea: pe Serial Monitor (115200) apare zona care a simțit lovitura.
// Dacă nu apare nimic, rotiți potențiometrul albastru de pe modul spre sensibilitate mai mare.
// Dacă apar zone pe care nu le-ați lovit, plăcuțele se ating între ele sau sensibilitatea e prea mare.

const uint8_t PINS[7] = {32, 33, 25, 26, 27, 14, 13};
const char* NAME[7] = {"stanga-sus", "centru-sus", "dreapta-sus",
                       "stanga-jos", "centru-jos", "dreapta-jos", "PORTAR"};

volatile uint32_t hits[7];
volatile uint32_t lastUs[7];
uint32_t shown[7];

void IRAM_ATTR onHit(void* arg) {
  uint8_t i = (uint8_t)(uintptr_t)arg;
  uint32_t now = micros();
  if (now - lastUs[i] > 150000) hits[i] = hits[i] + 1;   // o lovitură = un singur număr, nu zeci de vibrații
  lastUs[i] = now;
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 7; i++) {
    pinMode(PINS[i], INPUT);
    attachInterruptArg(digitalPinToInterrupt(PINS[i]), onHit, (void*)(uintptr_t)i, RISING);
  }
  Serial.println("Loviti zonele cu mingea...");
}

void loop() {
  for (uint8_t i = 0; i < 7; i++) {
    if (hits[i] != shown[i]) {
      shown[i] = hits[i];
      Serial.printf("%-12s lovituri: %lu\n", NAME[i], (unsigned long)shown[i]);
    }
  }
  delay(20);
}

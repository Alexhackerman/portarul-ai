// TEST SUNET DY-SV8F (placa tabelei)
// Modulul trebuie pus în modul UART din pinii CON (vezi README).
// V+ la 5V, GND la GND comun, RX-ul modulului la GPIO 17 (TX-ul ESP32), difuzorul la SPK+/SPK-.
// TX-ul modulului NU se leagă (la 5V poate scoate 5V, care strică ESP32-ul).
// Serial Monitor la 115200: 1..7 redă melodia respectivă, s = stop, + / - = volum.
// Comenzile modulului: AA <cmd> <lungime> <date...> <suma tuturor octeților>.

const uint8_t PIN_SOUND_TX = 17;
const uint8_t PIN_SOUND_RX = 16;
uint8_t volume = 22;

void send(uint8_t cmd, const uint8_t* data, uint8_t len) {
  uint8_t sum = 0xAA + cmd + len;
  Serial2.write(0xAA);
  Serial2.write(cmd);
  Serial2.write(len);
  for (uint8_t i = 0; i < len; i++) { Serial2.write(data[i]); sum += data[i]; }
  Serial2.write(sum);
}

void play(uint16_t track) {
  uint8_t d[2] = {(uint8_t)(track >> 8), (uint8_t)track};
  send(0x07, d, 2);
  Serial.printf("Redau melodia %u\n", track);
}

void setVolume(uint8_t v) {
  send(0x13, &v, 1);
  Serial.printf("Volum %u\n", v);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, PIN_SOUND_RX, PIN_SOUND_TX);
  delay(500);
  setVolume(volume);
  Serial.println("Trimite 1..7, s, + sau -");
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c >= '1' && c <= '7') play(c - '0');
  else if (c == 's') send(0x04, nullptr, 0);
  else if (c == '+' && volume < 30) setVolume(++volume);
  else if (c == '-' && volume > 0) setVolume(--volume);
}

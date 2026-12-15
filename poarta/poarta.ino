/*
 * PORTARUL AI – placa #1 (POARTA)
 * Citește senzorii din poartă și de pe punctul de penalty, mișcă portarul
 * și rulează AI-ul care învață unde trage fiecare jucător.
 *
 * Comenzi pe Serial Monitor (115200), ca să testați fără tabelă:
 *   a = armează un penalty      s = simulează șutul (mingea pleacă de pe punct)
 *   0..5 = gol în zona respectivă   k = mingea lovește portarul
 *   p = arată predicția AI-ului    n = joc nou (uită sesiunea)   r = șterge TOT ce a învățat
 */
#include <WiFi.h>
#include <esp_now.h>
#include <Preferences.h>
#include <ESP32Servo.h>
#include "config.h"
#include "ai.h"

enum State : uint8_t { ST_WAIT, ST_ARMED, ST_SHOT, ST_COOLDOWN };
const char* ZONE_NAME[NUM_ZONES] = {"stanga-sus", "centru-sus", "dreapta-sus",
                                    "stanga-jos", "centru-jos", "dreapta-jos"};
const char* DIVE_NAME[NUM_DIVES] = {"centru", "stanga-sus", "stanga-jos",
                                    "dreapta-sus", "dreapta-jos"};
const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

Servo keeper;
Preferences prefs;
QueueHandle_t rxQueue;
PortarAI ai(DIVE_COVER);

// Variabile folosite și în întreruperi
volatile State state = ST_WAIT;
volatile bool ballPlaced = false;
volatile bool shotFlag = false;
volatile bool keeperHit = false;
volatile int8_t hitZone = -1;
volatile uint32_t tShotUs = 0, tHitUs = 0, tKeeperUs = 0;

uint8_t curPlayer = 0, curSeq = 0, dive = DIVE_CENTER, serialSeq = 200;
float probs[NUM_ZONES];
Msg lastResult;
bool haveResult = false;
uint32_t tStateMs = 0, tBallMs = 0, tHeartbeatMs = 0;

// ---------------- Întreruperi ----------------
void IRAM_ATTR onBallLeft() {
  if (state == ST_ARMED && ballPlaced && !shotFlag) {
    tShotUs = micros();
    shotFlag = true;
  }
}

void IRAM_ATTR onZoneHit(void* arg) {
  if (!shotFlag || hitZone >= 0) return;          // doar prima lovitură după șut contează
  uint32_t now = micros();
  if (now - tShotUs < ZONE_IGNORE_MS * 1000) return;
  hitZone = (int8_t)(uintptr_t)arg;
  tHitUs = now;
}

void IRAM_ATTR onKeeperHit() {
  if (!shotFlag || keeperHit) return;
  uint32_t now = micros();
  if (now - tShotUs < KEEPER_IGNORE_MS * 1000) return;   // vibrația propriului plonjon
  keeperHit = true;
  tKeeperUs = now;
}

// ---------------- Comunicație ----------------
void onRecv(const esp_now_recv_info_t*, const uint8_t* data, int len) {
  if (len != sizeof(Msg)) return;
  Msg m;
  memcpy(&m, data, sizeof(m));
  if (m.pair != PAIR_ID) return;
  xQueueSend(rxQueue, &m, 0);   // îl procesăm în loop(), nu în callback-ul WiFi
}

void send(Msg& m) {
  m.pair = PAIR_ID;
  esp_now_send(BROADCAST, (uint8_t*)&m, sizeof(m));
}

float random01() { return esp_random() / 4294967296.0f; }

void saveGlobal() {
  prefs.putBytes("global", ai.global, sizeof(ai.global));
  prefs.putUInt("shots", ai.globalShots);
}

void printProbs(const float p[NUM_ZONES]) {
  Serial.printf("  AI: SS %2.0f%%  CS %2.0f%%  DS %2.0f%%  |  SJ %2.0f%%  CJ %2.0f%%  DJ %2.0f%%\n",
                p[0] * 100, p[1] * 100, p[2] * 100, p[3] * 100, p[4] * 100, p[5] * 100);
}

// ---------------- Logica penalty-ului ----------------
void handleArm(const Msg& in) {
  // Tabela n-a primit rezultatul și cere din nou același penalty: retrimitem rezultatul.
  if (haveResult && in.seq == lastResult.seq && state != ST_ARMED) {
    send(lastResult);
    return;
  }
  // Tabela n-a primit READY: îl retrimitem.
  if (state == ST_ARMED && in.seq == curSeq) {
    Msg r = {};
    r.type = MSG_READY;
    r.player = curPlayer;
    r.seq = curSeq;
    send(r);
    return;
  }
  if (state != ST_WAIT) return;   // portarul încă se ridică; tabela mai încearcă

  if (in.flags & ARM_NEW_GAME) ai.resetSession();
  curPlayer = in.player & 1;
  curSeq = in.seq;
  ai.predict(curPlayer, probs);
  dive = ai.chooseDive(probs, random01(), random01());

  hitZone = -1;
  keeperHit = false;
  shotFlag = false;
  ballPlaced = false;
  tBallMs = 0;
  keeper.write(DIVE_ANGLE[DIVE_CENTER]);
  state = ST_ARMED;
  digitalWrite(PIN_LED, HIGH);

  Msg r = {};
  r.type = MSG_READY;
  r.player = curPlayer;
  r.seq = curSeq;
  send(r);

  Serial.printf("Penalty #%u, jucatorul %u. Portarul va sari: %s\n", curSeq, curPlayer + 1, DIVE_NAME[dive]);
  printProbs(probs);
}

void finish(Outcome outcome) {
  float speed = 0;
  uint32_t tEnd = outcome == OUT_GOAL ? tHitUs : outcome == OUT_SAVE ? tKeeperUs : 0;
  if (tEnd > tShotUs) speed = SHOT_DISTANCE_M / ((tEnd - tShotUs) / 1e6f) * 3.6f;

  int8_t zone = ai.learn(curPlayer, outcome, hitZone, dive, probs);
  saveGlobal();

  Msg r = {};
  r.type = MSG_RESULT;
  r.player = curPlayer;
  r.seq = curSeq;
  r.outcome = outcome;
  r.zone = zone;
  r.dive = dive;
  memcpy(r.probs, probs, sizeof(probs));
  r.speedKmh = speed;
  r.shots = ai.globalShots;
  lastResult = r;
  haveResult = true;
  for (int i = 0; i < 3; i++) {   // ESP-NOW broadcast nu confirmă primirea, așa că trimitem de 3 ori
    send(lastResult);
    delay(15);
  }

  const char* txt[] = {"GOL", "PARAT", "RATAT"};
  Serial.printf("%s! zona: %s, plonjon: %s, viteza: %.1f km/h\n", txt[outcome],
                zone >= 0 ? ZONE_NAME[zone] : "-", DIVE_NAME[dive], speed);

  state = ST_COOLDOWN;
  tStateMs = millis();
  digitalWrite(PIN_LED, LOW);
}

void sendStats() {
  Msg r = {};
  r.type = MSG_STATS;
  float sum = 0;
  for (int z = 0; z < NUM_ZONES; z++) sum += ai.global[z];
  for (int z = 0; z < NUM_ZONES; z++) r.probs[z] = sum > 0 ? ai.global[z] / sum : 1.0f / NUM_ZONES;
  r.shots = ai.globalShots;
  send(r);
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'a') {
    Msg m = {};
    m.type = MSG_ARM;
    m.seq = ++serialSeq;
    handleArm(m);
  } else if (c == 's' && state == ST_ARMED) {
    ballPlaced = true;
    onBallLeft();
  } else if (c >= '0' && c <= '5' && shotFlag && hitZone < 0) {
    tHitUs = micros();
    hitZone = c - '0';
  } else if (c == 'k' && shotFlag && !keeperHit) {
    tKeeperUs = micros();
    keeperHit = true;
  } else if (c == 'p') {
    float p[NUM_ZONES];
    ai.predict(curPlayer, p);
    Serial.printf("Predictie pentru jucatorul %u (%lu suturi in memoria globala):\n",
                  curPlayer + 1, (unsigned long)ai.globalShots);
    printProbs(p);
  } else if (c == 'n') {
    ai.resetSession();
    Serial.println("Joc nou: sesiunea a fost stearsa.");
  } else if (c == 'r') {
    ai.resetAll();
    saveGlobal();
    Serial.println("Tot ce a invatat AI-ul a fost sters.");
  }
}

// ---------------- Setup și loop ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);

  for (uint8_t z = 0; z < NUM_ZONES; z++) {
    pinMode(PIN_ZONE[z], INPUT);
    attachInterruptArg(digitalPinToInterrupt(PIN_ZONE[z]), onZoneHit, (void*)(uintptr_t)z, SENSOR_HIT_EDGE);
  }
  pinMode(PIN_KEEPER_HIT, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_KEEPER_HIT), onKeeperHit, SENSOR_HIT_EDGE);
  pinMode(PIN_BALL, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_BALL), onBallLeft, BALL_PRESENT_LEVEL == LOW ? RISING : FALLING);

  keeper.setPeriodHertz(50);
  keeper.attach(PIN_SERVO, 500, 2400);
  keeper.write(DIVE_ANGLE[DIVE_CENTER]);

  prefs.begin("portar", false);
  if (prefs.getBytesLength("global") == sizeof(ai.global)) {
    prefs.getBytes("global", ai.global, sizeof(ai.global));
    ai.globalShots = prefs.getUInt("shots", 0);
  }

  rxQueue = xQueueCreate(8, sizeof(Msg));
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) Serial.println("EROARE: ESP-NOW nu a pornit");
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  esp_now_add_peer(&peer);

  Serial.printf("Poarta pornita. AI-ul a vazut pana acum %lu suturi.\n", (unsigned long)ai.globalShots);
  Serial.println("Comenzi: a s 0..5 k p n r");
}

void loop() {
  Msg m;
  while (xQueueReceive(rxQueue, &m, 0) == pdTRUE) {
    if (m.type == MSG_ARM) handleArm(m);
    else if (m.type == MSG_ABORT && state == ST_ARMED) {
      state = ST_WAIT;
      digitalWrite(PIN_LED, LOW);
      Serial.println("Penalty anulat.");
    } else if (m.type == MSG_STATS_REQ) sendStats();
  }
  handleSerial();

  if (millis() - tHeartbeatMs > HEARTBEAT_MS) {
    tHeartbeatMs = millis();
    Msg hb = {};
    hb.type = MSG_HEARTBEAT;
    send(hb);
  }

  switch (state) {
    case ST_ARMED:
      // Mingea trebuie să stea liniștită pe punct înainte să acceptăm un șut.
      if (!ballPlaced) {
        if (digitalRead(PIN_BALL) == BALL_PRESENT_LEVEL) {
          if (!tBallMs) tBallMs = millis();
          if (millis() - tBallMs >= BALL_STABLE_MS) {
            ballPlaced = true;
            Serial.println("Mingea e pe punct. Suteaza!");
          }
        } else {
          tBallMs = 0;
        }
      }
      if (shotFlag) {
        keeper.write(DIVE_ANGLE[dive]);   // plonjonul, imediat ce a plecat mingea
        tStateMs = millis();
        state = ST_SHOT;
      }
      break;

    case ST_SHOT:
      if (hitZone >= 0) finish(OUT_GOAL);
      else if (keeperHit && micros() - tKeeperUs > SAVE_CONFIRM_MS * 1000) finish(OUT_SAVE);
      else if (millis() - tStateMs > SHOT_WINDOW_MS) finish(keeperHit ? OUT_SAVE : OUT_MISS);
      break;

    case ST_COOLDOWN:
      if (millis() - tStateMs > RESET_DELAY_MS) {
        keeper.write(DIVE_ANGLE[DIVE_CENTER]);
        state = ST_WAIT;
      }
      break;

    default:
      break;
  }
}

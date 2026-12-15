/*
 * PORTARUL – placa #1 (POARTA)
 * Când mingea pleacă de pe punct, portarul sare imediat într-un colț la întâmplare.
 * Dacă vibrează plasa, e gol.
 *
 * Comenzi pe Serial Monitor (115200), ca să testați fără tabelă:
 *   a = pregătește un penalty   s = simulează șutul   g = simulează golul
 */
#include <WiFi.h>
#include <esp_now.h>
#include "config.h"
#include "keeper.h"

enum State : uint8_t { ST_WAIT, ST_ARMED, ST_SHOT, ST_COOLDOWN };
const char* DIVE_NAME[NUM_DIVES] = {"centru", "stanga-sus", "stanga-jos",
                                    "dreapta-sus", "dreapta-jos"};
const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

Keeper keeper;
QueueHandle_t rxQueue;

// Variabile folosite și în întreruperi
volatile State state = ST_WAIT;
volatile bool ballPlaced = false;
volatile bool shotFlag = false;
volatile bool goalFlag = false;
volatile uint32_t tShotUs = 0, tGoalUs = 0;
volatile uint32_t tBurstUs = 0;                  // începutul rafalei curente de vibrații
volatile uint16_t burst = 0, strongest = 0;      // vibrații în rafala curentă / în cea mai puternică
volatile uint16_t hist[24];                      // vibrații la fiecare 50 ms după șut, pentru reglaj
bool simulated = false;                          // șut din Serial: mingea nu pleacă de pe punct

uint8_t curPlayer = 0, curSeq = 0, dive = DIVE_CENTER, serialSeq = 200;
Msg lastResult;
bool haveResult = false;
uint32_t tStateMs = 0, tBallMs = 0, tHeartbeatMs = 0;

// ---------------- Întreruperi ----------------
void IRAM_ATTR onBallLeft() {
  if (state == ST_ARMED && ballPlaced && !shotFlag) {
    tShotUs = micros();
    burst = 0;
    strongest = 0;
    shotFlag = true;
  }
}

void IRAM_ATTR onNetHit() {
  if (!shotFlag) return;
  uint32_t now = micros();
  uint32_t slot = (now - tShotUs) / 50000;
  if (slot < 24) hist[slot] = hist[slot] + 1;
  bool early = now - tShotUs < GOAL_EARLY_MS * 1000;
  bool burstWasEarly = tBurstUs - tShotUs < GOAL_EARLY_MS * 1000;
  // Vibrațiile slabe de la început nu se adună cu cele de după.
  if (burst == 0 || now - tBurstUs > GOAL_BURST_MS * 1000 || (!early && burstWasEarly)) {
    tBurstUs = now;
    burst = 0;
  }
  burst = burst + 1;
  if (burst > strongest) strongest = burst;
  if (!goalFlag && burst >= (early ? GOAL_EARLY_PULSES : GOAL_MIN_PULSES)) {
    tGoalUs = tBurstUs;
    goalFlag = true;
  }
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

  curPlayer = in.player & 1;
  curSeq = in.seq;
  dive = random(NUM_DIVES);   // ales dinainte, ca să sară instant când pleacă mingea

  for (uint8_t i = 0; i < 24; i++) hist[i] = 0;
  goalFlag = false;
  shotFlag = false;
  simulated = false;
  ballPlaced = false;
  tBallMs = 0;
  keeper.center();
  state = ST_ARMED;
  digitalWrite(PIN_LED, HIGH);

  Msg r = {};
  r.type = MSG_READY;
  r.player = curPlayer;
  r.seq = curSeq;
  send(r);

  Serial.printf("Penalty #%u, jucatorul %u. Portarul va sari: %s\n", curSeq, curPlayer + 1, DIVE_NAME[dive]);
}

void finish(Outcome outcome) {
  float speed = 0;
  if (outcome == OUT_GOAL) speed = SHOT_DISTANCE_M / ((tGoalUs - tShotUs) / 1e6f) * 3.6f;

  Msg r = {};
  r.type = MSG_RESULT;
  r.player = curPlayer;
  r.seq = curSeq;
  r.outcome = outcome;
  r.dive = dive;
  r.speedKmh = speed;
  lastResult = r;
  haveResult = true;
  for (int i = 0; i < 3; i++) {   // ESP-NOW broadcast nu confirmă primirea, așa că trimitem de 3 ori
    send(lastResult);
    delay(15);
  }

  Serial.printf("%s! plonjon: %s, viteza: %.1f km/h, forta: %u\n", outcome == OUT_GOAL ? "GOL" : "PARAT",
                DIVE_NAME[dive], speed, strongest);

  state = ST_COOLDOWN;
  tStateMs = millis();
  digitalWrite(PIN_LED, LOW);
}

bool ballOnSpot() { return !simulated && digitalRead(PIN_BALL) == BALL_PRESENT_LEVEL; }

// Mingea n-a plecat de fapt: portarul revine și așteptăm același penalty.
void falseStart() {
  keeper.center();
  state = ST_ARMED;
  ballPlaced = false;
  tBallMs = 0;
  goalFlag = false;
  shotFlag = false;
  for (uint8_t i = 0; i < 24; i++) hist[i] = 0;
  Serial.println("Start fals: mingea e tot pe punct.");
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
    simulated = true;
    onBallLeft();
  } else if (c == 'g' && shotFlag && !goalFlag) {
    tGoalUs = micros();
    goalFlag = true;
  }
}

// ---------------- Setup și loop ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);

  for (uint8_t pin : PIN_GOAL) {
    pinMode(pin, INPUT);
    attachInterrupt(digitalPinToInterrupt(pin), onNetHit, SENSOR_HIT_EDGE);
  }
  pinMode(PIN_BALL, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_BALL), onBallLeft, BALL_PRESENT_LEVEL == LOW ? RISING : FALLING);

  keeper.begin();

  rxQueue = xQueueCreate(8, sizeof(Msg));
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) Serial.println("EROARE: ESP-NOW nu a pornit");
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  esp_now_add_peer(&peer);

  Serial.println("Poarta pornita. Comenzi: a s g");
}

void loop() {
  Msg m;
  while (xQueueReceive(rxQueue, &m, 0) == pdTRUE) {
    if (m.type == MSG_ARM) handleArm(m);
    else if (m.type == MSG_ABORT && state == ST_ARMED) {
      state = ST_WAIT;
      digitalWrite(PIN_LED, LOW);
      Serial.println("Penalty anulat.");
    }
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
      if (shotFlag && micros() - tShotUs >= BALL_GONE_MS * 1000) {
        if (ballOnSpot()) {    // doar a tremurat
          shotFlag = false;
          break;
        }
        keeper.dive(dive);   // plonjonul, imediat ce a plecat mingea
        tStateMs = millis();
        state = ST_SHOT;
      }
      break;

    case ST_SHOT:
      if (millis() - tStateMs < 200) break;   // lăsăm plonjonul să se termine
      if (goalFlag && micros() - tGoalUs < GOAL_BURST_MS * 1000) break;
      if (goalFlag || millis() - tStateMs > SHOT_WINDOW_MS) {
        if (ballOnSpot()) falseStart();
        else finish(goalFlag ? OUT_GOAL : OUT_SAVE);
      }
      break;

    case ST_COOLDOWN:
      if (millis() - tStateMs > RESET_DELAY_MS) {
        shotFlag = false;
        Serial.print("vibratii la 50 ms:");
        for (uint8_t i = 0; i < 24; i++) Serial.printf(" %u", hist[i]);
        Serial.println();
        keeper.center();
        state = ST_WAIT;
      }
      break;

    default:
      break;
  }
}

/*
 * PORTARUL AI – placa #2 (TABELA)
 * Meniul, regulile jocului, display-ul, sunetele și LED-urile.
 * Vorbește cu poarta prin ESP-NOW.
 *
 * Butoane: SUS / JOS = mută selecția, START = alege / continuă,
 *          START ținut apăsat 1.5 s = înapoi la meniu (anulează jocul).
 */
#include <WiFi.h>
#include <esp_now.h>
#include <Preferences.h>
#include "config.h"
#include "protocol.h"
#include "joc.h"
#include "ecrane.h"
#include "sunet.h"
#include "leduri.h"

enum Screen : uint8_t { SC_MENU, SC_ARMING, SC_SHOOT, SC_RESULT, SC_FINAL, SC_STATS, SC_ERROR };
enum Button : uint8_t { BTN_NONE, BTN_UP, BTN_DOWN, BTN_START, BTN_BACK };

const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const uint32_t WIN_COLOR[2] = {0x004D98, 0xA50044};   // albastru / grena

Preferences prefs;
QueueHandle_t rxQueue;
Joc joc;

Screen screen = SC_MENU;
uint8_t menuSel = 0;
uint8_t seq = 0;            // numărul penalty-ului curent, ca să potrivim răspunsurile porții
bool newGame = false;
uint8_t record = 0;         // cel mai bun scor în single player
uint32_t tScreenMs = 0, tLastSendMs = 0, tLastHeartbeatMs = 0;
bool linkShown = false;
bool statsShown = false;
bool retryArm = false;      // eroarea a apărut la armare: START reîncearcă același penalty

// ---------------- Comunicație ----------------
void onRecv(const esp_now_recv_info_t*, const uint8_t* data, int len) {
  if (len != sizeof(Msg)) return;
  Msg m;
  memcpy(&m, data, sizeof(m));
  if (m.pair != PAIR_ID) return;
  xQueueSend(rxQueue, &m, 0);
}

void send(Msg& m) {
  m.pair = PAIR_ID;
  esp_now_send(BROADCAST, (uint8_t*)&m, sizeof(m));
}

void sendSimple(MsgType type) {
  Msg m = {};
  m.type = type;
  m.seq = seq;
  send(m);
}

bool linkOk() { return tLastHeartbeatMs && millis() - tLastHeartbeatMs < LINK_TIMEOUT_MS; }

// ---------------- Butoane ----------------
// Întoarce un eveniment pe apăsare; START dă BTN_START la eliberare sau BTN_BACK dacă e ținut.
Button readButtons() {
  static bool prevUp = true, prevDown = true, prevStart = true, longFired = false;
  static uint32_t tStartDown = 0, tLastEdge = 0;
  bool up = digitalRead(PIN_BTN_UP), down = digitalRead(PIN_BTN_DOWN), start = digitalRead(PIN_BTN_START);
  Button ev = BTN_NONE;
  uint32_t now = millis();

  if (now - tLastEdge > 30) {   // debounce
    if (prevUp && !up) ev = BTN_UP;
    if (prevDown && !down) ev = BTN_DOWN;
    if (prevStart && !start) { tStartDown = now; longFired = false; }
    if (!prevStart && start && !longFired) ev = BTN_START;
    if (up != prevUp || down != prevDown || start != prevStart) tLastEdge = now;
    prevUp = up;
    prevDown = down;
    prevStart = start;
  }
  if (!start && !longFired && now - tStartDown > LONG_PRESS_MS) {
    longFired = true;
    ev = BTN_BACK;
  }
  return ev;
}

// ---------------- Fluxul jocului ----------------
void goMenu() {
  screen = SC_MENU;
  linkShown = linkOk();
  ecranMeniu(menuSel, linkShown);
  ledMode(LED_IDLE);
}

void sendArm() {
  Msg m = {};
  m.type = MSG_ARM;
  m.player = joc.shooter;
  m.seq = seq;
  m.flags = newGame ? ARM_NEW_GAME : 0;
  send(m);
  tLastSendMs = millis();
}

void armNext() {
  seq++;
  sendArm();
  tScreenMs = millis();
  screen = SC_ARMING;
  ecranAsteapta(joc);
  ledMode(LED_IDLE);
}

void startGame(Mode mode) {
  joc.start(mode, mode == MODE_SINGLE ? SINGLE_KICKS : VERSUS_KICKS);
  newGame = true;
  sunetPlay(SND_CROWD);
  armNext();
}

void finishGame() {
  bool newRecord = false;
  if (joc.mode == MODE_SINGLE && joc.goals[0] > record) {
    record = joc.goals[0];
    prefs.putUChar("record", record);
    newRecord = true;
  }
  bool celebrate = joc.mode == MODE_VERSUS || newRecord || joc.goals[0] * 5 >= joc.regulation * 4;
  sunetPlay(celebrate ? SND_ANTHEM : SND_FINAL);
  uint8_t winner = joc.winner >= 0 ? joc.winner : 0;
  ledMode(LED_WIN, WIN_COLOR[winner]);
  ecranFinal(joc, newRecord, record);
  screen = SC_FINAL;
}

void handleResult(const Msg& r) {
  joc.record(r.outcome == OUT_GOAL);
  static const Track SOUND[3] = {SND_GOAL, SND_SAVE, SND_MISS};
  static const LedMode LED[3] = {LED_GOAL, LED_SAVE, LED_MISS};
  sunetPlay(SOUND[r.outcome]);
  ledMode(LED[r.outcome]);
  ecranAnimatie((Outcome)r.outcome, r.speedKmh, ledUpdate);
  ecranAnaliza(joc, r);
  screen = SC_RESULT;
  tScreenMs = millis();
}

void handleMessage(const Msg& m) {
  if (m.type == MSG_HEARTBEAT) {
    tLastHeartbeatMs = millis();
    return;
  }
  if (m.type == MSG_READY && screen == SC_ARMING && m.seq == seq) {
    newGame = false;
    screen = SC_SHOOT;
    sunetPlay(SND_WHISTLE);
    ledMode(LED_READY);
    ecranSuteaza(joc);
  } else if (m.type == MSG_RESULT && (screen == SC_SHOOT || screen == SC_ARMING) && m.seq == seq) {
    handleResult(m);   // mesajele repetate (poarta trimite de 3 ori) sunt ignorate: nu mai suntem în SHOOT
  } else if (m.type == MSG_STATS && screen == SC_STATS && !statsShown) {
    statsShown = true;
    ecranStatistici(m.probs, m.shots, record);
  }
}

// ---------------- Setup și loop ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
  pinMode(PIN_BTN_START, INPUT_PULLUP);

  prefs.begin("tabela", false);
  record = prefs.getUChar("record", 0);
  seq = esp_random() & 0xFF;   // ca să nu se confunde cu un penalty de dinainte de restart

  ecranInit();
  ledInit();
  sunetInit();

  rxQueue = xQueueCreate(8, sizeof(Msg));
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) Serial.println("EROARE: ESP-NOW nu a pornit");
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  esp_now_add_peer(&peer);

  goMenu();
  Serial.println("Tabela pornita.");
}

void loop() {
  Msg m;
  while (xQueueReceive(rxQueue, &m, 0) == pdTRUE) handleMessage(m);
  ledUpdate();

  Button b = readButtons();
  uint32_t now = millis();

  // START ținut apăsat: înapoi la meniu din orice ecran
  if (b == BTN_BACK && screen != SC_MENU) {
    if (screen == SC_ARMING || screen == SC_SHOOT) sendSimple(MSG_ABORT);
    goMenu();
    return;
  }

  switch (screen) {
    case SC_MENU:
      if (b == BTN_UP) { menuSel = (menuSel + MENU_ITEMS - 1) % MENU_ITEMS; ecranMeniu(menuSel, linkOk()); }
      else if (b == BTN_DOWN) { menuSel = (menuSel + 1) % MENU_ITEMS; ecranMeniu(menuSel, linkOk()); }
      else if (b == BTN_START) {
        if (menuSel == 0) startGame(MODE_SINGLE);
        else if (menuSel == 1) startGame(MODE_VERSUS);
        else {
          screen = SC_STATS;
          statsShown = false;
          tScreenMs = tLastSendMs = now;
          ecranMesaj("STATISTICI AI", "SE INCARCA...", "");
          sendSimple(MSG_STATS_REQ);
        }
      } else if (linkOk() != linkShown) {   // poarta a apărut sau a dispărut
        linkShown = linkOk();
        ecranMeniu(menuSel, linkShown);
      }
      break;

    case SC_ARMING:
      if (now - tScreenMs > ARM_TIMEOUT_MS) {
        screen = SC_ERROR;
        retryArm = true;
        ecranMesaj("EROARE", "POARTA NU RASPUNDE", "verifica alimentarea portii. START = incearca iar");
      } else if (now - tLastSendMs > ARM_RETRY_MS) {
        sendArm();
      }
      break;

    case SC_SHOOT:
      // START scurt = resincronizare: dacă rezultatul s-a pierdut pe drum, poarta îl retrimite.
      if (b == BTN_START) sendArm();
      break;

    case SC_RESULT:
      if (b == BTN_START || now - tScreenMs > ANALYSIS_MS) {
        if (joc.over) finishGame();
        else armNext();
      }
      break;

    case SC_FINAL:
      if (b == BTN_START) goMenu();
      break;

    case SC_STATS:
      if (b == BTN_START) goMenu();
      else if (!statsShown && now - tScreenMs > ARM_TIMEOUT_MS) {
        screen = SC_ERROR;
        retryArm = false;
        ecranMesaj("EROARE", "POARTA NU RASPUNDE", "START = meniu");
      } else if (!statsShown && now - tLastSendMs > ARM_RETRY_MS) {
        tLastSendMs = now;
        sendSimple(MSG_STATS_REQ);
      }
      break;

    case SC_ERROR:
      if (b == BTN_START) {
        if (!retryArm) goMenu();
        else {   // reîncercăm același penalty
          tScreenMs = now;
          screen = SC_ARMING;
          ecranAsteapta(joc);
          sendArm();
        }
      }
      break;
  }
}

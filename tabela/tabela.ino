/*
 * PORTARUL – placa #2 (TABELA)
 * Meniul, regulile jocului, display-ul și sunetele.
 * Vorbește cu poarta prin ESP-NOW.
 *
 * Touch: atingi modul de joc în meniu; în rest, o atingere = continuă,
 *        ținut apăsat 1.5 s = înapoi la meniu.
 * BOOT (rezervă): scurt = schimbă modul / continuă; lung = pornește / înapoi la meniu.
 */
#include <WiFi.h>
#include <esp_now.h>
#include <Preferences.h>
#include "config.h"
#include "protocol.h"
#include "joc.h"
#include "ecrane.h"
#include "sunet.h"
#include "touch.h"

enum Screen : uint8_t { SC_MENU, SC_ARMING, SC_SHOOT, SC_RESULT, SC_FINAL, SC_ERROR };
enum Button : uint8_t { BTN_NONE, BTN_NEXT, BTN_START, BTN_BACK };

const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

Preferences prefs;
Touch touch(PIN_T_CLK, PIN_T_CS, PIN_T_DIN, PIN_T_DO);
QueueHandle_t rxQueue;
Joc joc;

Screen screen = SC_MENU;
uint8_t menuSel = 0;
uint8_t seq = 0;            // numărul penalty-ului curent, ca să potrivim răspunsurile porții
uint8_t record = 0;         // cel mai bun scor în single player
uint32_t tScreenMs = 0, tLastSendMs = 0, tLastHeartbeatMs = 0;
bool linkShown = false;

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

// ---------------- Touch și BOOT ----------------
// Dă evenimentul la ridicarea degetului sau, dacă e ținut apăsat, după LONG_PRESS_MS.
Button readButtons() {
  static bool prev = false, byTouch = false, longFired = false;
  static uint32_t tDown = 0, tSeen = 0, tPoll = 0;
  static int vertical = 0;
  uint32_t now = millis();
  if (now - tPoll < 15) return BTN_NONE;
  tPoll = now;

  int x, y;
  bool t = touch.read(x, y), boot = digitalRead(PIN_BOOT) == LOW;
  if (t || boot) tSeen = now;
  bool pressed = t || boot || (prev && now - tSeen < 60);   // ignorăm întreruperile scurte

  Button ev = BTN_NONE;
  if (pressed && !prev) { tDown = now; longFired = false; byTouch = t; }
  if (t) vertical = TOUCH_USE_X_FOR_VERTICAL ? x : y;
  bool menu = screen == SC_MENU;
  if (pressed && !longFired && now - tDown > LONG_PRESS_MS) {
    longFired = true;
    if (!menu) ev = BTN_BACK;
    else if (!byTouch) ev = BTN_START;
  }
  if (!pressed && prev && !(longFired && !(menu && byTouch)) && now - tDown > 60) {
    if (menu && byTouch) {
      menuSel = map(vertical, TOUCH_TOP, TOUCH_BOTTOM, 0, 240) < 126 ? 0 : 1;
      ev = BTN_START;
    } else ev = menu ? BTN_NEXT : BTN_START;
  }
  prev = pressed;
  return ev;
}

// ---------------- Fluxul jocului ----------------
void goMenu() {
  screen = SC_MENU;
  linkShown = linkOk();
  ecranMeniu(menuSel, linkShown);
}

void sendArm() {
  Msg m = {};
  m.type = MSG_ARM;
  m.player = joc.shooter;
  m.seq = seq;
  send(m);
  tLastSendMs = millis();
}

void armNext() {
  seq++;
  sendArm();
  tScreenMs = millis();
  screen = SC_ARMING;
  ecranAsteapta(joc);
}

void startGame(Mode mode) {
  joc.start(mode, mode == MODE_SINGLE ? SINGLE_KICKS : VERSUS_KICKS);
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
  ecranFinal(joc, newRecord, record);
  screen = SC_FINAL;
}

void handleResult(const Msg& r) {
  joc.record(r.outcome == OUT_GOAL);
  static const Track SOUND[2] = {SND_GOAL, SND_SAVE};
  sunetPlay(SOUND[r.outcome]);
  ecranAnimatie((Outcome)r.outcome, r.speedKmh);
  ecranScor(joc, r);
  screen = SC_RESULT;
  tScreenMs = millis();
}

void handleMessage(const Msg& m) {
  if (m.type == MSG_HEARTBEAT) {
    tLastHeartbeatMs = millis();
    return;
  }
  if (m.type == MSG_READY && screen == SC_ARMING && m.seq == seq) {
    screen = SC_SHOOT;
    sunetPlay(SND_WHISTLE);
    ecranSuteaza(joc);
  } else if (m.type == MSG_RESULT && (screen == SC_SHOOT || screen == SC_ARMING) && m.seq == seq) {
    handleResult(m);   // mesajele repetate (poarta trimite de 3 ori) sunt ignorate: nu mai suntem în SHOOT
  }
}

// ---------------- Setup și loop ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  touch.begin();

  prefs.begin("tabela", false);
  record = prefs.getUChar("record", 0);
  seq = esp_random() & 0xFF;   // ca să nu se confunde cu un penalty de dinainte de restart

  ecranInit();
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
      if (b == BTN_NEXT) { menuSel = (menuSel + 1) % MENU_ITEMS; ecranMeniu(menuSel, linkOk()); }
      else if (b == BTN_START) {
        startGame(menuSel == 0 ? MODE_SINGLE : MODE_VERSUS);
      } else if (linkOk() != linkShown) {   // poarta a apărut sau a dispărut
        linkShown = linkOk();
        ecranMeniu(menuSel, linkShown);
      }
      break;

    case SC_ARMING:
      if (now - tScreenMs > ARM_TIMEOUT_MS) {
        screen = SC_ERROR;
        ecranMesaj("EROARE", "POARTA NU RASPUNDE", "verifica alimentarea portii. atinge = incearca iar");
      } else if (now - tLastSendMs > ARM_RETRY_MS) {
        sendArm();
      }
      break;

    case SC_SHOOT:
      // START scurt = resincronizare: dacă rezultatul s-a pierdut pe drum, poarta îl retrimite.
      if (b == BTN_START) sendArm();
      break;

    case SC_RESULT:
      if (b == BTN_START) {
        if (joc.over) finishGame();
        else armNext();
      }
      break;

    case SC_FINAL:
      if (b == BTN_START) goMenu();
      break;

    case SC_ERROR:
      if (b == BTN_START) {   // reîncercăm același penalty
        tScreenMs = now;
        screen = SC_ARMING;
        ecranAsteapta(joc);
        sendArm();
      }
      break;
  }
}

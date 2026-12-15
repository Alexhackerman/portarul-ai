// TEST ESP-NOW (pe AMBELE plăci, același cod)
// Fiecare placă trimite un mesaj pe secundă și afișează ce primește de la cealaltă.
// Pe Serial Monitor (115200) ar trebui să vedeți „primit de la XX:XX:...” de la cealaltă placă.
#include <WiFi.h>
#include <esp_now.h>

const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint32_t counter = 0;

void onRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  uint32_t n = 0;
  if (len == sizeof(n)) memcpy(&n, data, sizeof(n));
  const uint8_t* m = info->src_addr;
  Serial.printf("primit de la %02X:%02X:%02X:%02X:%02X:%02X  mesajul #%lu\n",
                m[0], m[1], m[2], m[3], m[4], m[5], (unsigned long)n);
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW nu a pornit");
    return;
  }
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  esp_now_add_peer(&peer);
  Serial.printf("Adresa mea: %s\n", WiFi.macAddress().c_str());
}

void loop() {
  counter++;
  esp_now_send(BROADCAST, (uint8_t*)&counter, sizeof(counter));
  delay(1000);
}

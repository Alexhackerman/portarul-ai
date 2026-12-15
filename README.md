# ⚽ Portarul AI

O arenă de fotbal dintr-o cutie, la care se șutează cu degetul. Un portar robot apără, iar AI-ul lui învață unde trage fiecare jucător.

**Moduri de joc:**
- **1 jucător:** 5 penalty-uri contra portarului AI. Cel mai bun scor se salvează.
- **1 vs 1:** doi jucători trag pe rând la același portar AI, cu regulile reale de la penalty-uri:
  - câte 5 penalty-uri de jucător;
  - meciul se oprește mai devreme dacă unul nu mai poate egala;
  - la egalitate urmează moarte subită.
- **Statistici AI:** ce a învățat portarul din toate jocurile.

## Ce e în folder
| Folder | Ce conține |
|---|---|
| `poarta/` | codul pentru ESP32 #1: senzori, portar (servo), AI |
| `tabela/` | codul pentru ESP32 #2: meniu, reguli, display, sunet, LED-uri, butoane |
| `teste/` | câte un program mic pentru fiecare componentă, folosit la legarea pas cu pas |
| `teste/test_logica/` | teste pentru reguli și AI, care rulează pe calculator |
| `sunete/` | ce fișiere audio trebuie și cum le puneți pe modul |

## Instalare (o singură dată)
1. **Arduino IDE → Boards Manager:** instalați **esp32 by Espressif** (versiunea 3.x).
2. **Library Manager:** instalați **ESP32Servo**, **Adafruit ILI9341** (aduce și Adafruit GFX) și **Adafruit NeoPixel**.
3. **Placa:** la încărcare alegeți **ESP32 Dev Module** și portul USB al plăcii.

Restul (ESP-NOW, salvarea în memorie, comenzile pentru DY-SV8F) e deja în core sau scris în cod.

## Încărcarea codului
- **ESP32 #1:** deschideți `poarta/poarta.ino` și încărcați.
- **ESP32 #2:** deschideți `tabela/tabela.ino` și încărcați.

Marcați plăcile cu un pix sau o bucată de bandă adezivă, ca să nu le încurcați.

## Pini
### Poarta (ESP32 #1)
| Componentă | Pin componentă | ESP32 |
|---|---|---|
| SW-420 stânga-sus | DO | GPIO 32 |
| SW-420 centru-sus | DO | GPIO 33 |
| SW-420 dreapta-sus | DO | GPIO 25 |
| SW-420 stânga-jos | DO | GPIO 26 |
| SW-420 centru-jos | DO | GPIO 27 |
| SW-420 dreapta-jos | DO | GPIO 14 |
| SW-420 pe portar | DO | GPIO 13 |
| TCRT5000 (punctul de penalty) | DO | GPIO 34 |
| Servo MG996R | semnal (portocaliu) | GPIO 18 |
| Toți senzorii | VCC / GND | 3V3 / GND |
| Servo | + (roșu) / − (maro) | **5V de la sursă** / GND |

### Tabela (ESP32 #2)
| Componentă | Pin componentă | ESP32 |
|---|---|---|
| Display | VCC, LED | 3V3 |
| Display | GND | GND |
| Display | CS / RESET / DC | GPIO 15 / 4 / 2 |
| Display | SDI(MOSI) / SCK / SDO(MISO) | GPIO 23 / 18 / 19 |
| DY-SV8F | RX | GPIO 17 |
| DY-SV8F | TX | **nelegat** (pe 5V poate scoate 5V, care strică ESP32-ul) |
| DY-SV8F | V+ / GND | **5V de la sursă** / GND |
| DY-SV8F | SPK+ / SPK− | difuzorul |
| Bandă LED | DIN | GPIO 13, prin rezistență de 330Ω |
| Bandă LED | +5V / GND | **5V de la sursă** / GND |
| Buton SUS / JOS / START | un picior | GPIO 25 / 26 / 27 |
| Butoane | piciorul opus | GND |

⚠️ **GND-ul sursei și GND-urile ambelor ESP32 trebuie legate între ele.** Fără GND comun, servo-ul și LED-urile se comportă aiurea.

Pinii se pot schimba din `poarta/config.h` și `tabela/config.h`.

### DY-SV8F în modul UART
Modulul are 3 pini sau pad-uri de configurare (CON1, CON2, CON3), care aleg modul de funcționare. **Tabelul cu combinațiile e de obicei tipărit pe spatele modulului.** Pentru control prin UART trebuie aleasă combinația marcată „UART”. Verificăm împreună cu o poză a modulului când ajungem la el, apoi îl testați cu `teste/test_sunet`.

## Ordinea de testare
Legați și testați o componentă pe rând, cu programele din `teste/`. Serial Monitor la **115200**.

| Pas | Program | Placa | Ce trebuie să vedeți |
|---|---|---|---|
| 1 | `test_esp_now` | ambele | fiecare placă scrie „primit de la …” de la cealaltă |
| 2 | `test_servo` | poarta | portarul merge în cele 5 poziții; reglați unghiurile cu `+` / `-`, apoi `p` |
| 3 | `test_minge` | poarta | „PE PUNCT” / „A PLECAT” când puneți și luați mingea |
| 4 | `test_senzori_poarta` | poarta | lovitura cu mingea apare în zona corectă |
| 5 | `test_display` | tabela | culori, apoi „PORTARUL AI” |
| 6 | `test_butoane` | tabela | „SUS apasat” etc. |
| 7 | `test_leduri` | tabela | dungi albastru-grena |
| 8 | `test_sunet` | tabela | 1…7 redă sunetele |

**După teste:**
- încărcați `poarta.ino` și jucați direct din Serial Monitor:
  - `a` armează un penalty;
  - `s` simulează șutul;
  - `0`–`5` = gol în zona respectivă, `k` = paradă;
  - `p` arată predicția;
- apoi încărcați `tabela.ino` și jucați un meci adevărat.

## Reglaje (în `poarta/config.h`)
| Ce | Unde | Când îl schimbați |
|---|---|---|
| Unghiurile plonjonului | `DIVE_ANGLE` | după `test_servo`, ca portarul să acopere colțurile |
| Senzorii dau invers | `SENSOR_HIT_EDGE`, `BALL_PRESENT_LEVEL` | dacă nu se declanșează sau se declanșează invers |
| Goluri false când plonjează portarul | `ZONE_IGNORE_MS` | creșteți la 50–100 dacă vibrația cutiei declanșează senzorii |
| Parade false | `KEEPER_IGNORE_MS` | creșteți dacă senzorul de pe portar se declanșează din mișcarea lui |
| Viteza șutului | `SHOT_DISTANCE_M` | măsurați distanța de la punct până în spatele porții |
| Șterge tot ce a învățat AI-ul | comanda `r` pe Serial | înainte de prezentare, dacă vreți să pornească „curat” |

Sensibilitatea senzorilor SW-420 și TCRT5000 se reglează și din potențiometrul de pe fiecare modul.

## Cum funcționează (pentru prezentare)
1. **Tabela trimite porții** „pregătește penalty-ul pentru jucătorul X”, prin ESP-NOW (wireless, fără router).
2. **AI-ul alege colțul înainte de șut**, din trei lucruri:
   - unde trag oamenii în general (memorie salvată permanent în ESP32);
   - unde a tras jucătorul ăsta în meciul curent;
   - ce face de obicei după ultimul lui șut (lanț Markov).

   Sare de regulă în colțul cel mai probabil, dar 10% din timp sare la întâmplare, ca să nu fie previzibil.
3. **Pui mingea pe punct.** După 0.5 secunde stabilă, portarul e „armat”.
4. **Mingea pleacă de pe punct.** TCRT5000 dă o **întrerupere**, iar servo-ul plonjează imediat.
5. **Rezultatul:**
   - primul senzor SW-420 din spatele porții care simte mingea → **GOL**, plus zona exactă;
   - senzorul de pe portar → **PARAT**;
   - nimic în 1.2 secunde → **RATAT**.
6. **Poarta trimite rezultatul** cu procentele prezise. Tabela arată animația, analiza AI și scorul, redă sunetul și aprinde LED-urile.

**Concepte DMP folosite:** întreruperi externe, PWM (servo), SPI (display), UART (sunet), protocol de comunicație wireless cu retransmisie, cozi FreeRTOS, memorie non-volatilă (NVS), mașini de stări.

## Testele de logică (pe calculator)
Din folderul `portarul-ai`:
```bash
g++ -std=c++17 -I poarta -I tabela teste/test_logica/test_logica.cpp poarta/ai.cpp tabela/joc.cpp -o /tmp/test_logica && /tmp/test_logica
```

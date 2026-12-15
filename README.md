# ⚽ Portarul

Penalty-uri cu degetul contra unui portar robot. Când mingea pleacă de pe punct, portarul sare **la întâmplare** într-un colț. Dacă mingea atinge plasa, e gol.

- **1 jucător:** 5 penalty-uri; cel mai bun scor se salvează.
- **1 vs 1:** câte 5 penalty-uri pe rând, se oprește când unul nu mai poate egala, apoi moarte subită.

## Cum funcționează
1. Tabela (ESP32 #2) spune porții (ESP32 #1) „pregătește un penalty”, prin ESP-NOW (wireless, fără router).
2. Mingea stă pe punct, peste senzorul TCRT5000.
3. Mingea pleacă → senzorul dă o întrerupere → servo-ul pornește imediat.
4. Senzorii SW-420 de pe plasă simt o rafală de vibrații (20 în primele 130 ms, când zguduie și plonjonul, sau 5 mai târziu) → **GOL**. Altfel, după 1.2 secunde → **PARAT**.
5. Tabela arată rezultatul, viteza și scorul.

## Instalare
- **Boards Manager:** esp32 by Espressif (3.x). Placa: **ESP32 Dev Module**.
- **Library Manager:** ESP32Servo, Adafruit ILI9341 (cu Adafruit GFX).
- ESP32 #1: `poarta/poarta.ino`. ESP32 #2: `tabela/tabela.ino`.

## Pini – Poarta
Pe placa de extensie, jumperul stă pe **3.3V**. La senzori: OUT/DO → S, VCC → V, GND → G.

| Componentă | Unde |
|---|---|
| TCRT5000 (mingea) | D34 |
| SW-420 plasă, stânga | D32 |
| SW-420 plasă, dreapta | D33 |
| Servo, semnal | D18 (S) |
| Servo, + și − | 5V de la HW-131 (alimentat cu 12V), cu − legat și la G de pe placa de extensie |

## Pini – Tabela
| Componentă | Pin | ESP32 |
|---|---|---|
| Display | VCC / LED / GND | VIN (5V) / 3V3 / GND |
| Display | CS / RESET / DC | 15 / 4 / 2 |
| Display | MOSI / SCK (MISO rămâne nelegat) | 23 / 18 |
| Touchscreen | T_CLK / T_CS / T_DIN / T_DO | 25 / 26 / 27 / 14 |
| Buzzer pasiv KY-006 | S / − (mijlocul rămâne liber) | 13 / GND |

Jocul merge și fără buzzer.

## Comenzi
Atingi modul de joc din meniu ca să pornești. O atingere = continuă, ținut apăsat 1.5 secunde = înapoi la meniu. Rezervă, butonul BOOT de pe ESP32: scurt = schimbă modul, lung = pornește.

## Reglaje (`poarta/config.h`)
| Problemă | Ce schimbați |
|---|---|
| Portarul nu revine la mijloc | `RETURN_SPEED` |
| Goluri false | creșteți `GOAL_MIN_PULSES` sau, pentru cele de imediat după șut, `GOAL_EARLY_PULSES` (valoarea „forta” de pe Serial arată cât de tare a fost lovitura) |
| Viteza afișată e greșită | `SHOT_DISTANCE_M` = distanța reală de la punct la plasă |
| Puneți un servo normal de 180° | `KEEPER_CONTINUOUS = false` |

## Teste
În `teste/` e câte un program pentru fiecare componentă (Serial Monitor la 115200). Regulile jocului se testează pe calculator:
```bash
g++ -std=c++17 -I tabela teste/test_logica/test_logica.cpp tabela/joc.cpp -o /tmp/test_logica && /tmp/test_logica
```

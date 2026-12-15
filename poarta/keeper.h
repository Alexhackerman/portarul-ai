// Mișcarea portarului, pentru servo normal (180°) sau de rotație continuă (360°).
// Servo-ul de 360° nu știe la ce unghi e: îl pornim un timp fix într-o parte, îl oprim,
// apoi îl aducem înapoi la fel. Oprirea o face un timer, ca să nu depindă de loop().
#pragma once
#include <ESP32Servo.h>
#include <esp_timer.h>
#include "config.h"

class Keeper {
 public:
  void begin() {
    servo.setPeriodHertz(50);
    servo.attach(PIN_SERVO, 500, 2400);
    servo.write(KEEPER_CONTINUOUS ? SERVO_STOP : DIVE_ANGLE[0]);
    esp_timer_create_args_t args = {};
    args.callback = [](void* self) { ((Keeper*)self)->servo.write(SERVO_STOP); };
    args.arg = this;
    args.name = "keeper";
    esp_timer_create(&args, &stopTimer);
  }

  void dive(uint8_t d) {
    if (!KEEPER_CONTINUOUS) { servo.write(DIVE_ANGLE[d]); return; }
    if (current != 0) return;          // e deja plonjat
    current = d;
    run(DIVE_MS[d], DIVE_SPEED[d]);
  }

  void center() {
    if (!KEEPER_CONTINUOUS) { servo.write(DIVE_ANGLE[0]); return; }
    run(RETURN_MS[current], RETURN_SPEED[current]);
    current = 0;
  }

 private:
  // ms > 0 = spre stânga, ms < 0 = spre dreapta
  void run(int ms, int speed) {
    if (ms == 0) return;
    esp_timer_stop(stopTimer);
    servo.write(ms > 0 ? SERVO_STOP + speed : SERVO_STOP - speed);
    esp_timer_start_once(stopTimer, (uint64_t)abs(ms) * 1000);
  }

  Servo servo;
  esp_timer_handle_t stopTimer = nullptr;
  uint8_t current = 0;   // plonjonul în care se află (0 = la centru)
};

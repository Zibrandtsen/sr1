#include <Servo.h>

const uint8_t SERVO_PIN = 9;   // free pin (the motor shield uses 3,4,5,6,7,8,11,12)
const int USMIN = 550;//600;         // pulse at 0 degrees
const int USMAX = 2550;//2400;        // pulse at 180 degrees

Servo servo;

void moveTo(int angle) {
  angle = constrain(angle, 0, 180);
  servo.writeMicroseconds(map(angle, 0, 180, USMIN, USMAX));
}

void setup() {
  moveTo(0);                            // set position before attaching
  servo.attach(SERVO_PIN, USMIN, USMAX);
  delay(1000);
}

void loop() {
  return;
  for (int a = 0; a <= 180; a++) {
    moveTo(a);
    delay(15);
  }
  delay(500);

  for (int a = 180; a >= 0; a--) {
    moveTo(a);
    delay(15);
  }
  delay(500);
}
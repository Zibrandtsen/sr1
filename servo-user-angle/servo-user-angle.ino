#include <Servo.h>

const uint8_t SERVO_PIN = 9;
const int USMIN = 550;//600;         // pulse at 0 degrees
const int USMAX = 2550;//2400;        // pulse at 180 degrees

// 120 <-> 180

Servo servo;
char input[8];
uint8_t len = 0;
bool tooLong = false;

void moveTo(int angle) {
  servo.writeMicroseconds(map(angle, 0, 180, USMIN, USMAX));
}

void handleInput() {
  char *end;
  long angle = strtol(input, &end, 10);

  if (tooLong || *end != '\0' || angle < 0 || angle > 180) {
    Serial.println("Please type a whole number from 0 to 180");
    return;
  }

  moveTo(angle);
  if (!servo.attached()) servo.attach(SERVO_PIN, USMIN, USMAX);
  Serial.print("Moving to ");
  Serial.println(angle);
}

void setup() {
  Serial.begin(9600);
  Serial.println("Type an angle (0-180) and press Enter");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      input[len] = '\0';
      if (len > 0) handleInput();
      len = 0;
      tooLong = false;
    } else if (len < sizeof(input) - 1) {
      input[len++] = c;
    } else {
      tooLong = true;
    }
  }
}
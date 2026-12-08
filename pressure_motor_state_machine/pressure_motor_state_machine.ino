//DESCRIPTION:
//Pump 2 + valve 1, pressure-based control with alpha-filtered pressure signal,
//plus a servo that can be opened and closed.
//Open Tools > Serial Plotter (9600 baud) to see Pressure, Filtered and Target live.
//
//Serial commands (send in Serial Monitor, upper or lower case):
//  I     = Inhale (pump on until target pressure is reached)
//  R     = Release air (only when holding)
//  S     = Stop: release air and halt the servo (accepted in every state)
//  open  = Move servo to open position
//  close = Move servo to closed position

#include "Arduino.h"
#include <Servo.h>

#define PRESSURE_SENSOR (A1)   // MPX5100 pressure sensor analog input (0 to 100 kPa)

// Shield pins (do not change)
const int E2 = 11;   // Valve 1 Enable
const int M2 = 12;   // Valve 1 Direction

const int E3 = 5;    // Pump 2 Speed
const int M3 = 8;    // Pump 2 Direction

// Servo
const uint8_t SERVO_PIN = 9;   // free pin (the motor shield uses 3,4,5,6,7,8,11,12)
const int USMIN = 550;         // pulse at 0 degrees
const int USMAX = 2550;        // pulse at 180 degrees

// ---------------- Settings ----------------
const int   motorspeed       = 210;     // Pump PWM (0-255)
const float TARGET_PRESSURE  = 20.5;      // kPa - pressure to reach
const float HYSTERESIS       = 1.0;     // kPa - how far pressure may drop while holding before pump restarts
const float MAX_PRESSURE     = 22.0;    // kPa - safety limit, forces release if exceeded
const unsigned long INFLATE_TIMEOUT = 15000; // ms - safety: give up if target is not reached
const unsigned long RELEASE_TIME    = 1500;  // ms - valve open time when releasing
const unsigned long SAMPLE_TIME     = 100;   // ms - sample/print interval
const bool  MAINTAIN_PRESSURE = true;   // true: pump tops up pressure while holding

const int SERVO_OPEN_ANGLE   = 180;     // degrees
const int SERVO_CLOSED_ANGLE = 120;       // degrees
const unsigned long SERVO_STEP_TIME = 15;   // ms per degree, higher = slower
const unsigned long COMMAND_TIMEOUT = 50;   // ms - ends a command if no line ending is sent
// ------------------------------------------

// Pressure sensor calibration
const float SensorOffset = 5.34;
const float SensorGain   = 0.109;

// Alpha filter
float pressure   = 0;
float pressure_f = 0;
float alpha      = 0.5;   // 0..1, lower = smoother but slower

enum SystemState {
  READY,
  INHALING,
  HOLDING,
  RELEASING
};

SystemState currentState = READY;

unsigned long inhaleStartTime  = 0;
unsigned long releaseStartTime = 0;
unsigned long lastSampleTime   = 0;

Servo servo;
int servoAngle  = SERVO_CLOSED_ANGLE;   // where the servo is now
int servoTarget = SERVO_CLOSED_ANGLE;   // where it should go
unsigned long lastServoStepTime = 0;

// Command buffer
char commandBuffer[16];
byte commandLength = 0;
unsigned long lastCharTime = 0;

void setup() {
  pinMode(M2, OUTPUT);
  pinMode(M3, OUTPUT);
  pinMode(PRESSURE_SENSOR, INPUT);

  Serial.begin(9600);

  motor_2_off();
  valve_1_off();

  moveTo(servoAngle);                   // set position before attaching
  servo.attach(SERVO_PIN, USMIN, USMAX);
  delay(1000);

  // Initialise filter with the first reading so it doesn't start at 0
  pressure_f = readPressure();

  Serial.println("System ready.");
  Serial.println("I = Inhale");
  Serial.println("R = Release (when holding)");
  Serial.println("S = Stop and release air");
  Serial.println("o / c = Move servo");
}

void loop() {

  readCommands();
  updateServo();

  // ---------- Sample, filter, control, print every SAMPLE_TIME ----------
  unsigned long now = millis();
  if (now - lastSampleTime < SAMPLE_TIME) return;
  lastSampleTime = now;

  // Read and filter pressure
  pressure = readPressure();
  pressure_f = pressure_f + alpha * (pressure - pressure_f);

  // Safety: overpressure
  if (pressure_f >= MAX_PRESSURE && currentState != RELEASING) {
    startRelease();
  }

  // ---------- State machine ----------
  switch (currentState) {

    case READY:
      break;

    case INHALING:
      if (pressure_f >= TARGET_PRESSURE) {
        motor_2_off();
        valve_1_off();
        currentState = HOLDING;
      }
      else if (now - inhaleStartTime >= INFLATE_TIMEOUT) {
        // Target not reached in time: stop pump and release (check for leaks)
        startRelease();
      }
      break;

    case HOLDING:
      if (MAINTAIN_PRESSURE) {
        if (pressure_f < TARGET_PRESSURE - HYSTERESIS) {
          motor_2_on(motorspeed);
        }
        else if (pressure_f >= TARGET_PRESSURE) {
          motor_2_off();
        }
      }
      break;

    case RELEASING:
      if (now - releaseStartTime >= RELEASE_TIME) {
        valve_1_off();
        currentState = READY;
      }
      break;
  }

  // ---------- Output for Serial Plotter ----------
  Serial.print("Pressure:");
  Serial.print(pressure);
  Serial.print(",");
  Serial.print("Filtered:");
  Serial.print(pressure_f);
  Serial.print(",");
  Serial.print("Target:");
  Serial.print(TARGET_PRESSURE);
  Serial.print(",");
  Serial.print("State:");
  Serial.println((int)currentState);   // 0=READY 1=INHALING 2=HOLDING 3=RELEASING
}

// ---------- Commands ----------
// Collects a whole word before acting, so the "s" in "close" is not read as Stop.
void readCommands() {
  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n' || c == '\r' || c == ' ') {
      runCommand();
    }
    else {
      if (commandLength < sizeof(commandBuffer) - 1) {
        commandBuffer[commandLength++] = tolower(c);
      }
      lastCharTime = millis();
    }
  }

  // Works with "No line ending" too
  if (commandLength > 0 && millis() - lastCharTime >= COMMAND_TIMEOUT) {
    runCommand();
  }
}

void runCommand() {
  if (commandLength == 0) return;
  commandBuffer[commandLength] = '\0';
  commandLength = 0;

  // STOP - accepted in every state
  if (strcmp(commandBuffer, "s") == 0) {
    servoTarget = servoAngle;
    startRelease();
  }
  // INHALE - only when READY
  else if (strcmp(commandBuffer, "i") == 0) {
    if (currentState == READY) {
      motor_2_on(motorspeed);
      valve_1_off();
      inhaleStartTime = millis();
      currentState = INHALING;
    }
  }
  // RELEASE - only when HOLDING
  else if (strcmp(commandBuffer, "r") == 0) {
    if (currentState == HOLDING) {
      startRelease();
    }
  }
  else if (strcmp(commandBuffer, "o") == 0) {
    servoTarget = SERVO_OPEN_ANGLE;
  }
  else if (strcmp(commandBuffer, "c") == 0) {
    servoTarget = SERVO_CLOSED_ANGLE;
  }
  else {
    Serial.print("Unknown command: ");
    Serial.println(commandBuffer);
  }
}

// ---------- Servo ----------
void moveTo(int angle) {
  angle = constrain(angle, 0, 180);
  servo.writeMicroseconds(map(angle, 0, 180, USMIN, USMAX));
}

// Moves one degree at a time without delay(), so pressure control keeps running
void updateServo() {
  if (servoAngle == servoTarget) return;
  if (millis() - lastServoStepTime < SERVO_STEP_TIME) return;
  lastServoStepTime = millis();

  servoAngle += (servoTarget > servoAngle) ? 1 : -1;
  moveTo(servoAngle);
}

// ---------- Helpers ----------
float readPressure() {
  return analogRead(PRESSURE_SENSOR) * SensorGain - SensorOffset;  // kPa
}

void startRelease() {
  motor_2_off();
  valve_1_on();
  releaseStartTime = millis();
  currentState = RELEASING;
}

// ---------- Pump / valve control ----------
void motor_2_on(int speed) {
  analogWrite(E3, speed);
  digitalWrite(M3, HIGH);
}

void motor_2_off(void) {
  analogWrite(E3, 0);
  digitalWrite(M3, HIGH);
}

void valve_1_on(void) {
  analogWrite(E2, 255);
  digitalWrite(M2, HIGH);
}

void valve_1_off(void) {
  analogWrite(E2, 0);
  digitalWrite(M2, HIGH);
}

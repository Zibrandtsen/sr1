//DESCRIPTION:
//This sketch shows how to do basic time control of pumps and valves

#include "Arduino.h"

#define PRESSURE_SENSOR (A1)             //  MPX5100 Series Integrated Silicon Pressure Sensor analog input (0 to 100 kPa)

// Shield Initializing  Please do not change the following lines
// Arduino PWM Speed Control：
int E1 = 3;    ///<Pump 1 Speed
int M1 = 4;    ///<Pump 1 Direction

int E2 = 11;   ///<Valve 1 Enable
int M2 = 12;   ///<Valve  1 Direction

const int E3 = 5; ///<Pump 2 Speed
const int M3 = 8; ///<Pump 2 Direction

const int E4 = 6; ///<Valve 2 Enable
const int M4 = 7; ///<Valve 2 Direction

// end of shield connection

const int motorspeed = 220;
const int motor1_time_stop = 3800;//3500; //8000; // Time to push air into system
const int motor2_time_stop = 2500;//3000; //8000; // Time to push air into system
const int release_time = 1500; // Time to relase air before next iteration


enum SystemState {
  READY,
  INHALING,
  HOLDING,
  RELEASING
};

SystemState currentState = READY;

unsigned long inhaleStartTime = 0;
unsigned long releaseStartTime = 0;

bool pump2Stopped = false;




void setup() {

  pinMode(M1, OUTPUT);
  pinMode(M2, OUTPUT);
  pinMode(M3, OUTPUT);
  pinMode(M4, OUTPUT);

  pinMode(PRESSURE_SENSOR, INPUT);

  Serial.begin(9600);

  // Initial state
  motor_1_off();
  motor_2_off();
  valve_1_off();
  valve_2_off();

  Serial.println("System ready.");
  Serial.println("I = Inhale");
  Serial.println("S = Stop and release air");
}

void loop() {

  unsigned long currentTime = millis();

  // Check incoming commands
  while (Serial.available() > 0) {

    char command = Serial.read();

    // Ignore line endings
    if (command == '\n' || command == '\r') {
      continue;
    }

    // STOP command accepted in every state
    if (command == 'S' || command == 's') {

      Serial.println("STOP COMMAND RECEIVED!");

      motor_1_off();
      motor_2_off();

      // Open valves to release pressure
      valve_1_on();
      valve_2_on();

      releaseStartTime = millis();
      currentState = RELEASING;
      delay(1000);

      Serial.println("Releasing air...");
    }

    // INHALE command - only accepted when READY
    else if ((command == 'I' || command == 'i')
             && currentState == READY) {

      Serial.println("Starting inhalation...");

      motor_1_on(motorspeed);
      valve_1_off();

      motor_2_on(motorspeed);
      valve_2_off();

      inhaleStartTime = millis();
      pump2Stopped = false;

      currentState = INHALING;
    }

    // RELEASE command - only accepted when HOLDING
    else if ((command == 'R' || command == 'r')
             && currentState == HOLDING) {

      Serial.println("Releasing air...");

      motor_1_off();
      motor_2_off();

      valve_1_on();
      valve_2_on();

      releaseStartTime = millis();

      currentState = RELEASING;
    }
  }

  // INHALATION SEQUENCE
  if (currentState == INHALING) {

    unsigned long elapsed = currentTime - inhaleStartTime;

    // Stop pump 2 after its specified time
    if (!pump2Stopped && elapsed >= motor2_time_stop) {

      motor_2_off();
      valve_2_off();

      pump2Stopped = true;
    }

    // Stop pump 1 after its specified time
    if (elapsed >= motor1_time_stop) {

      motor_1_off();
      valve_1_off();

      currentState = HOLDING;

      Serial.println("Inhalation complete.");
      Serial.println("Pressure held.");
      Serial.println("Send R to release air.");
    }
  }

  // RELEASE SEQUENCE
  if (currentState == RELEASING) {

    if (currentTime - releaseStartTime >= release_time) {

      valve_1_off();
      valve_2_off();

      currentState = READY;

      Serial.println("Release complete.");
      Serial.println("System ready.");
      Serial.println("Send I to inhale again.");
    }
  }
}



// Motor control functions 
void motor_1_on(int motorspeed) {
  analogWrite(E1, motorspeed);   //PWM Speed Control   value
  digitalWrite(M1,HIGH);
  }

void motor_1_off(void) {
  analogWrite(E1, 0);   //PWM Speed Control   value
  digitalWrite(M1,HIGH);
  }

void valve_1_on (void) {
  analogWrite(E2, 255);   //PWM Speed Control   value
  digitalWrite(M2,HIGH);
  }

void valve_1_off(void) {
  analogWrite(E2, 0);   //PWM Speed Control   value
  digitalWrite(M2,HIGH);
  }

void motor_2_on(int motorspeed) {
  analogWrite(E3, motorspeed);   //PWM Speed Control   value
  digitalWrite(M3,HIGH);
  }

void motor_2_off(void) {
  analogWrite(E3, 0);   //PWM Speed Control   value
  digitalWrite(M3,HIGH);
  }

void valve_2_on (void) {
  analogWrite(E4, 255);   //PWM Speed Control   value
  digitalWrite(M4,HIGH);
  }

void valve_2_off(void) {
  analogWrite(E4, 0);   //PWM Speed Control   value
  digitalWrite(M4,HIGH);
}





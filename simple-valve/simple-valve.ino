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


void setup() {
  //Motor control shield  
  pinMode(M1, OUTPUT);
  pinMode(M2, OUTPUT);
  pinMode(M3, OUTPUT);
  pinMode(M4, OUTPUT);

  pinMode(PRESSURE_SENSOR, INPUT);  // Defining sensor inputs for ADC (Analog digital converter)    
  Serial.begin(9600);               // Starting Serial communication with computer baudrate 9600 bps
  
  // Release the air
  motor_1_off();
  motor_2_off();
  valve_1_on();
  valve_2_on();

  delay(1000);
}

void loop() {
  int motorspeed=100;

  // Introduction of air to the PneuNets
  motor_1_on(220);
  motor_2_on(220);
  valve_1_off();
  valve_2_off();


  // Wait 2 seconds
  delay(2000);

  //Stop pump and hold pressure
  motor_1_off();
  motor_2_off();
  valve_1_off();
  valve_2_off();

  // Wait 1 seconds
  delay(1000);

  // Release the air
  motor_1_off();
  motor_2_off();
  valve_1_on();
  valve_2_on();

  // Wait 1 seconds
  delay(1000);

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





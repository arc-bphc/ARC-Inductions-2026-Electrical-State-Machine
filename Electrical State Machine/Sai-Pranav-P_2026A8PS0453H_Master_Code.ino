/*
This code has been written by Sai Pranav Perugupalli - 2026A8PS0453H.
There is some error in the code that causes TinkerCAD to say "invalid header file", but I cannot specifically point it out.
*/

#include <Wire.h>
#include <Servo.h>

#define TEMP_LIMIT 45.0
#define GAS_HIGH 180
#define GAS_LOW 130
#define LIGHT_BLACKOUT 20
#define LIGHT_RESTORED 50
#define slave_addr 8

void sendToSlave(byte stateCode, byte gasPct, byte lightPct);

Servo myServo;

const int ldr = A0;
const int tmpSensor = A1;
const int gasSensor = A2;
const int servo = 9;
const int buzzer = 10;

bool gasflag = false;
bool blackoutflag = false;
bool tempflag = false;

enum systemState {
  STANDBY = 0, 
  ACTIVE_MONITORING = 1, 
  GAS_ALERT = 2, 
  BLACKOUT_ALERT = 3, 
  TEMP_EMERGENCY = 4, 
  MULTI_FAULT = 5
};

systemState currentState = STANDBY;
systemState lastState = (systemState)255;
byte lastGasPct = 255;
byte lastLightPct = 255;

void setup() {
  Wire.begin();
  myServo.attach(servo);
  pinMode(buzzer, OUTPUT);
  myServo.write(0);
  noTone(buzzer);
}

void loop() {
  //----------------------------------------------------
  int gas = analogRead(gasSensor);
  int light = analogRead(ldr);     
  byte gasPct = map(constrain(gas, 85, 380), 85, 380, 0, 100);
  byte lightPct = map(constrain(light, 2, 404), 2, 404, 0, 100);
  float temp = ((analogRead(tmpSensor) * (5.0 / 1023.0)) - 0.5) * 100.0;
  tempflag = (temp > TEMP_LIMIT);
  
  if (gas > GAS_HIGH) gasflag = true;
  else if (gas < GAS_LOW) gasflag = false;
    
  if (light < LIGHT_BLACKOUT) blackoutflag = true;
  else if (light > LIGHT_RESTORED) blackoutflag = false;
    
  //----------------------------------------------------
  if (currentState != STANDBY) {
    if (tempflag) {
      currentState = TEMP_EMERGENCY;
    }
    else if (currentState == TEMP_EMERGENCY) {}
    else if (gasflag && blackoutflag) {
      currentState = MULTI_FAULT;
    } 
    else if (gasflag) {
      currentState = GAS_ALERT;
    } 
    else if (blackoutflag) {
      currentState = BLACKOUT_ALERT;
    } 
    else {
      currentState = ACTIVE_MONITORING;
    }
  }
  
  //----------------------------------------------------  
  if (currentState == TEMP_EMERGENCY) myServo.write(180);
  else myServo.write(0);
  
  if (currentState == MULTI_FAULT) tone(buzzer, 1000);
  else noTone(buzzer);
  
  //----------------------------------------------------  
  Wire.requestFrom((uint8_t)slave_addr, (uint8_t)1);
  if (Wire.available()) {
    char cmd = Wire.read();
    if (cmd == 'W' && currentState == STANDBY) {
      currentState = ACTIVE_MONITORING;
    } 
    else if (cmd == 'R' && currentState == TEMP_EMERGENCY && !tempflag) {
      currentState = ACTIVE_MONITORING;
    }
  }

  //---------------------------------------------------- 
  if (currentState != lastState || gasPct != lastGasPct || lightPct != lastLightPct) {
    sendToSlave((byte)currentState, gasPct, lightPct);
    lastState = currentState;
    lastGasPct = gasPct;
    lastLightPct = lightPct;
  }

  delay(100);
}

void sendToSlave(byte stateCode, byte gasPct, byte lightPct) {
  Wire.beginTransmission(slave_addr);
  Wire.write(stateCode);
  Wire.write(gasPct);
  Wire.write(lightPct);
  Wire.endTransmission();
}

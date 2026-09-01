/*  ARC Inductions 2026 - Electrical State Machine
    MASTER : sensor board (photoresistor, gas, TMP36, servo, buzzer)

    Tinkercad: https://www.tinkercad.com/things/2zVjx5aO3pg-aryan-2026b5ps0914h?sharecode=mBHKnOyzP5j7Clpaqlc31huEIYCoEhINFShFIbWdsIg

    This board owns the state machine. It polls the sensors, decides the
    state, drives the servo and buzzer, and pushes the result to the display
    board over I2C. Remote presses arrive by pulling them from the slave.

    PINS   A0 photoresistor (10k divider)   A1 gas (1k pulldown)
           A2 TMP36                         D9 servo    D8 buzzer
           A4/A5 I2C to slave (addr 8)                                     */

#include <Wire.h>
#include <Servo.h>

const byte SLAVE_ADDR = 8;
const int  PIN_LDR = A0, PIN_GAS = A1, PIN_TEMP = A2, PIN_SERVO = 9, PIN_BUZZ = 8;

// Gas uses two thresholds, not one. Entering at 180 but only leaving below
// 130 stops the state flapping back and forth while the reading hovers.
const int   GAS_TRIP = 180, GAS_CLEAR = 130;
const float TEMP_TRIP = 45.0;

// "Sudden, absolute drop": dark in absolute terms AND far below the running
// average, so a slow dimming never trips it.
const int DARK_ABS = 120, DARK_DROP = 250;

const byte CMD_NONE = 0, CMD_ACTIVATE = 1, CMD_TOGGLE = 2, CMD_RESET = 3;
enum { S_STANDBY, S_ACTIVE, S_GAS, S_BLACKOUT, S_EXTREMIS, S_MULTI };

Servo vent;
bool gasAlert = false, blackout = false, extremis = false, activated = false;
byte displayMode = 0, state = S_STANDBY;
long baseline = -1;

void setup() {
  Wire.begin();
  Serial.begin(9600);
  pinMode(PIN_BUZZ, OUTPUT);
  vent.attach(PIN_SERVO);
  vent.write(0);
}

float readTempC() {
  return (analogRead(PIN_TEMP) * 5.0 / 1024.0 - 0.5) * 100.0;
}

byte pollIR() {
  byte c = CMD_NONE;
  if (Wire.requestFrom((int)SLAVE_ADDR, 1) == 1 && Wire.available()) c = Wire.read();
  return c;
}

void loop() {
  int   light = analogRead(PIN_LDR);
  int   gas   = analogRead(PIN_GAS);
  float t     = readTempC();
  byte  cmd   = pollIR();

  // rolling average of normal brightness, frozen while it is dark so the
  // baseline does not slowly follow the darkness down
  if (baseline < 0) baseline = light;
  else if (!blackout) baseline = (baseline * 15 + light) / 16;

  if (gas > GAS_TRIP) gasAlert = true;
  else if (gas < GAS_CLEAR) gasAlert = false;

  bool wasDark = blackout;
  if (light < DARK_ABS && (baseline - light) > DARK_DROP) blackout = true;
  else if (light > DARK_ABS + 40) blackout = false;
  if (blackout && !wasDark) Serial.println("EVENT: blackout logged");

  if (t > TEMP_TRIP) extremis = true;
  else if (extremis && cmd == CMD_RESET) extremis = false;

  // a blackout ignores ordinary remote commands, but reset still works
  // because the temperature emergency outranks it
  if (!blackout) {
    if (cmd == CMD_ACTIVATE) activated = true;
    if (cmd == CMD_TOGGLE && activated) displayMode ^= 1;
  }

  if      (extremis)             state = S_EXTREMIS;
  else if (gasAlert && blackout) state = S_MULTI;
  else if (gasAlert)             state = S_GAS;
  else if (blackout)             state = S_BLACKOUT;
  else if (activated)            state = S_ACTIVE;
  else                           state = S_STANDBY;

  vent.write(state == S_EXTREMIS ? 180 : 0);
  if (state == S_MULTI) tone(PIN_BUZZ, 1000); else noTone(PIN_BUZZ);

  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write(state);
  Wire.write(displayMode);
  Wire.write((byte)map(light, 0, 1023, 0, 100));
  Wire.write((byte)(100 - map(gas, 0, 1023, 0, 100)));   // reported as purity
  Wire.endTransmission();

  delay(100);
}

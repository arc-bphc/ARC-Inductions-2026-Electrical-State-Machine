#include <Wire.h>
#include <Servo.h>

#define SLAVE_ADDR 8

#define LDR_PIN A0
#define TEMP_PIN A1
#define GAS_PIN A2

#define BUZZER_PIN 8
#define SERVO_PIN 9

Servo ventServo;

// States
// 0 = Standby
// 1 = Active Monitoring
// 2 = Gas Alert
// 3 = Blackout
// 4 = Temperature Emergency
// 5 = Multi-Fault

int currentState = 0;
int displayToggle = 0;   // 0 = Light, 1 = Gas

int previousLight = 0;
bool lightInitialized = false;
bool blackoutLogged = false;

void setup() {
  Serial.begin(9600);

  Wire.begin();

  ventServo.attach(SERVO_PIN);
  ventServo.write(0);

  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

  previousLight = analogRead(LDR_PIN);
}

// --------------------------------------------------
// Read TMP36 temperature
// --------------------------------------------------
float readTemperature() {
  int reading = analogRead(TEMP_PIN);

  float voltage = reading * 5.0 / 1023.0;
  float temperatureC = (voltage - 0.5) * 100.0;

  return temperatureC;
}

// --------------------------------------------------
// Get IR command from Slave
// --------------------------------------------------
int getIRCommand() {

  int command = 0;

  Wire.requestFrom(SLAVE_ADDR, 1);

  if (Wire.available()) {
    command = Wire.read();
  }

  return command;
}

// --------------------------------------------------
// Send current state + display data to Slave
// --------------------------------------------------
void sendToSlave(int lightLevel, int gasLevel) {

  Wire.beginTransmission(SLAVE_ADDR);

  // Byte 1 = state
  Wire.write(currentState);

  // Byte 2 = displayed sensor value
  if (displayToggle == 0) {
    Wire.write(constrain(lightLevel / 4, 0, 255));
  } 
  else {
    Wire.write(constrain(gasLevel / 4, 0, 255));
  }

  // Byte 3 = display toggle
  Wire.write(displayToggle);

  Wire.endTransmission();
}

// --------------------------------------------------
// MAIN LOOP
// --------------------------------------------------
void loop() {

  // Read sensors
  int lightLevel = analogRead(LDR_PIN);
  int gasLevel = analogRead(GAS_PIN);
  float tempC = readTemperature();

  // Get IR command from Slave
  int irCommand = getIRCommand();

  // ------------------------------------------------
  // BLACKOUT DETECTION
  // Detect a sudden absolute drop in light
  // ------------------------------------------------

  if (!lightInitialized) {
    previousLight = lightLevel;
    lightInitialized = true;
  }

  // Difference between previous and current light
  int lightDrop = previousLight - lightLevel;

  // Adjust this value if needed during testing
  bool suddenBlackout = (lightDrop >= 200);

  previousLight = lightLevel;


  // ------------------------------------------------
  // STATE 4 — TEMPERATURE EMERGENCY
  // Highest priority
  // ------------------------------------------------

  if (tempC > 45.0) {

    currentState = 4;

  }

  // ------------------------------------------------
  // STATE 4 RESET
  // Manual IR reset only
  // ------------------------------------------------

  else if (currentState == 4) {

    if (irCommand != 0) {
      currentState = 1;
    }
  }

  // ------------------------------------------------
  // STANDBY
  // ------------------------------------------------

  else if (currentState == 0) {

    // Wait for IR activation
    if (irCommand != 0) {
      currentState = 1;
      Serial.println("SYSTEM ACTIVATED");
    }
  }

  // ------------------------------------------------
  // ACTIVE / FAULT MONITORING
  // ------------------------------------------------

  else {

    // Gas hysteresis
    bool gasAlert;

    if (currentState == 2) {
      // Once in gas alert, stay there until below 130
      gasAlert = (gasLevel >= 130);
    }
    else {
      // Normal trigger
      gasAlert = (gasLevel > 180);
    }

    // Blackout is detected when there is a sudden drop
    bool blackout = suddenBlackout;


    // ----------------------------------------------
    // MULTI-FAULT
    // ----------------------------------------------

    if (gasAlert && blackout) {

      currentState = 5;

    }

    // ----------------------------------------------
    // GAS ALERT
    // ----------------------------------------------

    else if (gasAlert) {

      currentState = 2;

    }

    // ----------------------------------------------
    // BLACKOUT
    // ----------------------------------------------

    else if (currentState == 3) {

      // Stay in blackout until light is restored
      // Here we consider restoration as light going
      // back above a reasonable level.

      if (lightLevel > 100) {
        currentState = 1;
        blackoutLogged = false;

        Serial.println("BLACKOUT RESOLVED");
      }
      else {
        currentState = 3;
      }
    }

    // ----------------------------------------------
    // NEW BLACKOUT
    // ----------------------------------------------

    else if (blackout) {

      currentState = 3;

      if (!blackoutLogged) {
        Serial.println("BLACKOUT EVENT LOGGED");
        blackoutLogged = true;
      }
    }

    // ----------------------------------------------
    // ACTIVE MONITORING
    // ----------------------------------------------

    else {

      currentState = 1;
    }


    // ----------------------------------------------
    // IR DISPLAY TOGGLE
    // Only works during ACTIVE state
    // ----------------------------------------------

    if (currentState == 1 && irCommand != 0) {

      displayToggle = !displayToggle;

    }
  }


  // ------------------------------------------------
  // HARDWARE ACTIONS
  // ------------------------------------------------

  // Temperature emergency → servo 180°
  if (currentState == 4) {
    ventServo.write(180);
  }
  else {
    ventServo.write(0);
  }


  // Multi-fault → continuous buzzer
  if (currentState == 5) {
    tone(BUZZER_PIN, 1000);
  }
  else {
    noTone(BUZZER_PIN);
  }


  // ------------------------------------------------
  // SEND DATA TO SLAVE
  // ------------------------------------------------

  sendToSlave(lightLevel, gasLevel);


  // Small delay for Tinkercad
  delay(150);
}

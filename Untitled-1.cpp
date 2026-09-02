//master code

#include <Servo.h>
#include <Wire.h>

// Pin Definitions
const int PIN_GAS   = A0;
const int PIN_TEMP  = A1;
const int PIN_LDR   = A2;

const int PIN_BUZZER= 8;
const int PIN_SERVO = 9;  
const int PIN_IR    = 11; // IR Receiver Pin

#define SLAVE_ADDR 8

// State Variables
int currentState = 0; 
int lastSentState = -1;

bool inGasAlert = false;
bool systemActive = false; // Boots strictly in STANDBY (State 0)
bool tempEmergencyLatched = false;

unsigned long lastToggleTime = 0;
unsigned long lastPrintTime = 0;
Servo ventServo;

void setup() {
  Wire.begin(); 
  Serial.begin(9600);
  
  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER); 

  ventServo.attach(PIN_SERVO);
  ventServo.write(0); // Default Servo Position

  pinMode(PIN_IR, INPUT);

  // Force initial transmission to Slave: State 0 (Standby)
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write(0);
  Wire.endTransmission();
  lastSentState = 0;
}

void loop() {
  // --- LIBRARY-FREE IR REMOTE TOGGLE ---
  // Listens for the virtual IR remote click on Pin 11 to switch between Standby and Active
  if (digitalRead(PIN_IR) == LOW) {
    unsigned long pulseTime = pulseIn(PIN_IR, LOW, 15000); 
    if (pulseTime > 7500 && pulseTime < 10500 && millis() - lastToggleTime > 600) {
      systemActive = !systemActive; // Toggle State
      lastToggleTime = millis();
      
      Serial.print(">>> IR REMOTE TOGGLED ACTIVE: ");
      Serial.println(systemActive ? "TRUE (ACTIVE)" : "FALSE (STANDBY)");
    }
  }

  // Read Sensors
  int rawGas  = analogRead(PIN_GAS);
  int rawTemp = analogRead(PIN_TEMP);
  int rawLdr  = analogRead(PIN_LDR);

  float voltage = rawTemp * (5.0 / 1023.0);
  float tempC   = (voltage - 0.5) * 100.0;

  // Sensor Threshold Checks
  if (rawGas > 150) {
    inGasAlert = true;
  } else if (rawGas < 100) {
    inGasAlert = false; 
  }

  bool inBlackout = (rawLdr < 200); 

  if (tempC > 45.0) { 
    tempEmergencyLatched = true;
  }

  // --- PRIORITY EVALUATION TREE ---
  int calculatedState = 0; // Default: Standby (State 0) when inactive

  if (systemActive) {
    calculatedState = 1; // Default Active Monitoring (State 1)

    if (tempEmergencyLatched) {
      calculatedState = 4; // Temp Emergency (Highest Priority)
    } 
    else if (inGasAlert && inBlackout) {
      calculatedState = 5; // Multi-Fault
    } 
    else if (inGasAlert) {
      calculatedState = 2; // Gas Alert
    } 
    else if (inBlackout) {
      calculatedState = 3; // Blackout
    }
  }

  currentState = calculatedState;

  // --- ACTUATOR CONTROL ---
  if (currentState == 4) {
    ventServo.write(180); // Open vent on high temp
  } else {
    ventServo.write(0);
  }

  if (currentState == 5) {
    tone(PIN_BUZZER, 1000); // Sound buzzer on multi-fault
  } else {
    noTone(PIN_BUZZER);
  }

  // --- I2C BROADCAST ON CHANGE ---
  if (currentState != lastSentState) {
    Wire.beginTransmission(SLAVE_ADDR);
    Wire.write(currentState);
    Wire.endTransmission();
    
    lastSentState = currentState; 
    delay(20); 
  }

  // Serial Diagnostics (Every 200ms)
  if (millis() - lastPrintTime >= 200) {
    lastPrintTime = millis();
    Serial.print("State: ");
    Serial.print(currentState);
    Serial.print(" | Active: ");
    Serial.print(systemActive);
    Serial.print(" | Gas: ");
    Serial.print(rawGas);
    Serial.print(" | Temp: ");
    Serial.print(tempC);
    Serial.print("C | LDR: ");
    Serial.println(rawLdr);
  }
}


//slave code

#include <Wire.h>
#include <Adafruit_LiquidCrystal.h>

Adafruit_LiquidCrystal lcd(0);

volatile int receivedState = 0; // FIXED: Default to 0 (STANDBY)
volatile bool stateChanged = true; 
int lastDisplayedState = -1;

void setup() {
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("System Ready...");
  delay(1000);
  lcd.clear();

  Wire.begin(8);                
  Wire.onReceive(receiveEvent); 
}

void loop() {
  if (stateChanged) {
    stateChanged = false; 
    
    if (receivedState != lastDisplayedState) {
      lastDisplayedState = receivedState;

      lcd.setCursor(0, 0);
      lcd.print("State: ");

      switch (receivedState) {
        case 0:
          lcd.print("STANDBY     ");
          lcd.setCursor(0, 1);
          lcd.print("System Offline ");
          break;
        case 1:
          lcd.print("ACTIVE      ");
          lcd.setCursor(0, 1);
          lcd.print("Monitoring...  ");
          break;
        case 2:
          lcd.print("GAS ALERT   ");
          lcd.setCursor(0, 1);
          lcd.print("Warning: Gas!  ");
          break;
        case 3:
          lcd.print("BLACKOUT    ");
          lcd.setCursor(0, 1);
          lcd.print("Low Light Det. ");
          break;
        case 4:
          lcd.print("TEMP EMERG! ");
          lcd.setCursor(0, 1);
          lcd.print("Venting Open   ");
          break;
        case 5:
          lcd.print("MULTI FAULT!");
          lcd.setCursor(0, 1);
          lcd.print("Buzzer Active! ");
          break;
      }
    }
  }

  delay(50);
}

void receiveEvent(int howMany) {
  while (Wire.available()) {
    receivedState = Wire.read();
    stateChanged = true; 
  }
}


//https://www.tinkercad.com/things/cSUwc31USfQ-copy-of-arc2/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard


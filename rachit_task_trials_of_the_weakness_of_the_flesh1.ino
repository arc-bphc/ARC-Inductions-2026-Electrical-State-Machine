#include <Wire.h>
#include <Servo.h>

#define SLAVE_ADDR 8

// Pin Assignments
const int LDR_PIN = A0;
const int GAS_PIN = A1;
const int TEMP_PIN = A2;
const int SERVO_PIN = 9;
const int BUZZER_PIN = 8;

// Thresholds
const int GAS_THRESHOLD = 130;
const int LIGHT_DARK_THRESHOLD = 200; // Darkness/blackout threshold
const float TEMP_THRESHOLD = 45.0;    // Temp in °C

Servo ventServo;

// Machine States
enum State {
  DORMANCY = 0,
  VIGILANCE = 1,
  MIASMA = 2,
  SHADOW_FALL = 3,
  EXTREMIS = 4,
  MULTIPLE_PROBLEMS = 5
};

State currentState = DORMANCY;

void setup() {
  Wire.begin(); // Initiate as I2C Master
  ventServo.attach(SERVO_PIN);
  ventServo.write(0); // Vents closed
  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  
  Serial.begin(9600);
}

void loop() {
  // 1. Poll Slave for incoming IR Commands
  byte irCommand = pollSlaveCommand();

  // 2. Read Sensors
  int lightVal = analogRead(LDR_PIN);
  int gasVal = analogRead(GAS_PIN);
  int rawTemp = analogRead(TEMP_PIN);
  
  // Convert TMP36 analog reading to degrees Celsius
  float voltage = rawTemp * (5.0 / 1024.0);
  float tempC = (voltage - 0.5) * 100.0;

  // 3. State Evaluation Logic
  
  // Remote Activation from Dormancy
  if (currentState == DORMANCY) {
    if (irCommand == 1) { // Activation Rite Code
      currentState = VIGILANCE;
    }
  } 
  // Handle EXTREMIS Reset Request
  else if (currentState == EXTREMIS) {
    if (irCommand == 3 && tempC <= TEMP_THRESHOLD) { // Reset command sent
      currentState = VIGILANCE;
      ventServo.write(0);
    }
  } 
  // Active Monitoring States
  else {
    // Check EXTREMIS condition first (Ultimate Precedence)
    if (tempC > TEMP_THRESHOLD) {
      currentState = EXTREMIS;
    } else {
      bool toxicGas = (gasVal > GAS_THRESHOLD);
      bool blackout = (lightVal < LIGHT_DARK_THRESHOLD);

      if (toxicGas && blackout) {
        currentState = MULTIPLE_PROBLEMS;
      } else if (toxicGas) {
        currentState = MIASMA;
      } else if (blackout) {
        currentState = SHADOW_FALL;
      } else {
        currentState = VIGILANCE;
      }
    }
  }

  // 4. Actuator Control
  if (currentState == EXTREMIS) {
    ventServo.write(180); // Open emergency physical vents
    noTone(BUZZER_PIN);
  } else if (currentState == MULTIPLE_PROBLEMS) {
    tone(BUZZER_PIN, 1000); // Sound warning siren
    ventServo.write(0);
  } else {
    noTone(BUZZER_PIN);
    ventServo.write(0);
  }

  // 5. Transmit State and Telemetry to Slave LCD
  sendToSlave((byte)currentState, lightVal, gasVal);

  delay(150);
}

byte pollSlaveCommand() {
  byte cmd = 0;
  Wire.requestFrom(SLAVE_ADDR, 1);
  if (Wire.available()) {
    cmd = Wire.read();
  }
  return cmd;
}

void sendToSlave(byte state, int light, int gas) {
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write(state);
  Wire.write((light >> 8) & 0xFF);
  Wire.write(light & 0xFF);
  Wire.write((gas >> 8) & 0xFF);
  Wire.write(gas & 0xFF);
  Wire.endTransmission();
}
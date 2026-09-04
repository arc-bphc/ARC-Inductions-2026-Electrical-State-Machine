// Tinkercad link: https://www.tinkercad.com/things/kv1jNeQOA4l-swanky-habbi-hillar/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard

#include <Wire.h>
#include <Servo.h>

#define SLAVE_ADDR 0x08

#define PIN_LDR A0
#define PIN_GAS A1
#define PIN_TEMP A2
#define PIN_SERVO 9
#define PIN_BUZZER 8

const unsigned long LOOP_INTERVAL = 200;

const int GAS_ALERT_ENTER = 180;
const int GAS_ALERT_EXIT = 130;

const float TEMP_EMERGENCY = 45.0;

const int BLACKOUT_DROP_THRESHOLD = 400;

const int LIGHT_CALIBRATION_READINGS = 10;

enum IrCommand : uint8_t {
  IR_NONE = 0,
  IR_ACTIVATE = 1,
  IR_TOGGLE_DISPLAY = 2,
  IR_RESET = 3
};

enum SystemState : uint8_t {
  STATE_STANDBY = 0,
  STATE_ACTIVE = 1,
  STATE_GAS_ALERT = 2,
  STATE_BLACKOUT = 3,
  STATE_TEMP_EMERGENCY = 4,
  STATE_MULTI_FAULT = 5
};

Servo ventServo;

uint8_t currentState = STATE_STANDBY;
uint8_t displayMode = 0;

int lightValue = 0;
int gasValue = 0;

float tempValue = 0.0;

bool gasFault = false;
bool blackoutFault = false;
bool tempEmergency = false;

int normalLightLevel = 0;

bool lightCalibrated = false;
int calibrationCount = 0;
long calibrationSum = 0;

unsigned long lastLoop = 0;

void setup() {
  Serial.begin(9600);

  Wire.begin();

  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);

  ventServo.attach(PIN_SERVO);
  ventServo.write(0);

  currentState = STATE_STANDBY;

  Serial.println(F("Master Arduino ready"));
}

void loop() {
  unsigned long now = millis();

  if (now - lastLoop < LOOP_INTERVAL) {
    return;
  }

  lastLoop = now;

  readSensors();

  uint8_t irCmd = requestIrCommand();

  evaluateStateMachine(irCmd);

  applyOutputs();

  sendTelemetryToSlave();

  debugPrint(irCmd);
}

void readSensors() {
  int rawLight = analogRead(PIN_LDR);

  lightValue = 1023 - rawLight;

  if (!lightCalibrated) {
    calibrationSum += lightValue;
    calibrationCount++;

    if (calibrationCount >= LIGHT_CALIBRATION_READINGS) {
      normalLightLevel = calibrationSum / LIGHT_CALIBRATION_READINGS;
      lightCalibrated = true;

      Serial.print(F("Normal light level: "));
      Serial.println(normalLightLevel);
    }
  }

  gasValue = analogRead(PIN_GAS);

  int rawTemp = analogRead(PIN_TEMP);

  float voltage = rawTemp * (5.0 / 1023.0);

  tempValue = (voltage - 0.5) * 100.0;
}

uint8_t requestIrCommand() {
  uint8_t cmd = IR_NONE;

  Wire.requestFrom(SLAVE_ADDR, 1);

  if (Wire.available()) {
    cmd = Wire.read();
  }

  return cmd;
}

void evaluateStateMachine(uint8_t irCmd) {

  if (tempEmergency) {

    if (irCmd == IR_RESET) {
      tempEmergency = false;
      gasFault = false;
      blackoutFault = false;

      currentState = STATE_STANDBY;
      displayMode = 0;

      Serial.println(F("Temperature emergency reset"));
      Serial.println(F("System returned to standby"));

      return;
    }

    currentState = STATE_TEMP_EMERGENCY;
    return;
  }

  if (tempValue > TEMP_EMERGENCY) {
    tempEmergency = true;
    currentState = STATE_TEMP_EMERGENCY;

    Serial.println(F("Temperature emergency"));
    return;
  }

  if (currentState == STATE_STANDBY) {

    gasFault = false;
    blackoutFault = false;

    if (irCmd == IR_ACTIVATE) {
      currentState = STATE_ACTIVE;

      Serial.println(F("System activated"));
    }

    return;
  }

  if (!gasFault && gasValue > GAS_ALERT_ENTER) {
    gasFault = true;
  }

  if (gasFault && gasValue < GAS_ALERT_EXIT) {
    gasFault = false;
  }

  if (lightCalibrated && !blackoutFault) {

    int lightDrop = normalLightLevel - lightValue;

    if (lightDrop > BLACKOUT_DROP_THRESHOLD) {
      blackoutFault = true;

      Serial.println(F("Blackout detected"));
    }
  }

  if (blackoutFault) {

    if (lightValue >= normalLightLevel - 100) {
      blackoutFault = false;

      Serial.println(F("Blackout cleared"));
    }
  }

  if (gasFault && blackoutFault) {
    currentState = STATE_MULTI_FAULT;
    return;
  }

  if (gasFault) {
    currentState = STATE_GAS_ALERT;
    return;
  }

  if (blackoutFault) {
    currentState = STATE_BLACKOUT;
    return;
  }

  if (currentState == STATE_ACTIVE) {

    if (irCmd == IR_TOGGLE_DISPLAY) {
      displayMode = !displayMode;
    }

    return;
  }

  currentState = STATE_ACTIVE;
}

void applyOutputs() {

  if (currentState == STATE_TEMP_EMERGENCY) {
    ventServo.write(180);
  } else {
    ventServo.write(0);
  }

  if (currentState == STATE_MULTI_FAULT) {
    tone(PIN_BUZZER, 1000);
  } else {
    noTone(PIN_BUZZER);
  }
}

void sendTelemetryToSlave() {

  int16_t valueToShow;

  if (displayMode == 0) {
    valueToShow = lightValue;
  } else {
    valueToShow = gasValue;
  }

  Wire.beginTransmission(SLAVE_ADDR);

  Wire.write(currentState);
  Wire.write(displayMode);
  Wire.write((byte)(valueToShow >> 8));
  Wire.write((byte)(valueToShow & 0xFF));

  Wire.endTransmission();
}

void debugPrint(uint8_t irCmd) {

  Serial.print(F("State:"));
  Serial.print(currentState);

  Serial.print(F("Light:"));
  Serial.print(lightValue);

  Serial.print(F("Normal Light:"));
  Serial.print(normalLightLevel);

  Serial.print(F(" Gas:"));
  Serial.print(gasValue);

  Serial.print(F(" Temp:"));
  Serial.print(tempValue);

  Serial.print(F(" IR:"));
  Serial.println(irCmd);
}
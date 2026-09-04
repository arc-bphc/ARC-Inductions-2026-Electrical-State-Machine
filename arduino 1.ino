#include <Wire.h>
#include <Servo.h>

const int TEMP_PIN   = A0;
const int GAS_PIN    = A1;
const int LIGHT_PIN  = A2;
const int BUZZER_PIN = 8;
const int SERVO_PIN  = 9;

#define DORMANCY    0
#define VIGILANCE   1
#define MIASMA      2
#define SHADOWFALL  3
#define EXTREMIS    4
#define MULTI_ERROR 5

Servo ventServo;

int currentState = DORMANCY;
bool awake = false;
bool extremisLatch = false;

const int GAS_THRESHOLD   = 130;
const float TEMP_THRESHOLD = 45.0;
const int DARK_THRESHOLD  = 200;

float readTemperature() {
    int raw = analogRead(TEMP_PIN);
    float voltage = raw * (5.0 / 1024.0);
    float tempC = (voltage - 0.5) * 100.0;
    return tempC;
}

int readGas() {
    int raw = analogRead(GAS_PIN);
    return raw;
}

int readLight() {
    int raw = analogRead(LIGHT_PIN);
    return raw;
}

void setup() {
    Serial.begin(9600);

    Wire.begin();

    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    ventServo.attach(SERVO_PIN);
    ventServo.write(0);

    Serial.println("Arduino #1 (Master) Ready");
}

void loop() {
    float temperature = readTemperature();
    int gasLevel      = readGas();
    int lightLevel    = readLight();

    Serial.print("T:");
    Serial.print(temperature);
    Serial.print(" G:");
    Serial.print(gasLevel);
    Serial.print(" L:");
    Serial.println(lightLevel);

    int irCommand = 0;
    Wire.requestFrom(8, 1);
    if (Wire.available()) {
        irCommand = Wire.read();
    }

    if (!awake) {
        if (irCommand == 1) {
            awake = true;
            currentState = VIGILANCE;
            Serial.println(">> WOKEN UP by IR Remote");
        } else {
            currentState = DORMANCY;
        }
    }

    if (extremisLatch && irCommand == 3) {
        extremisLatch = false;
        ventServo.write(0);
        Serial.println(">> EXTREMIS reset by IR Remote");
    }

    if (awake) {
        if (temperature > TEMP_THRESHOLD || extremisLatch) {
            if (temperature > TEMP_THRESHOLD) {
                extremisLatch = true;
            }
            currentState = EXTREMIS;
        }
        else if (gasLevel > GAS_THRESHOLD && lightLevel < DARK_THRESHOLD) {
            currentState = MULTI_ERROR;
        }
        else if (gasLevel > GAS_THRESHOLD) {
            currentState = MIASMA;
        }
        else if (lightLevel < DARK_THRESHOLD) {
            currentState = SHADOWFALL;
        }
        else {
            currentState = VIGILANCE;
        }
    }

    switch (currentState) {
        case DORMANCY:
            ventServo.write(0);
            digitalWrite(BUZZER_PIN, LOW);
            break;

        case VIGILANCE:
            ventServo.write(0);
            digitalWrite(BUZZER_PIN, LOW);
            break;

        case MIASMA:
            ventServo.write(0);
            digitalWrite(BUZZER_PIN, LOW);
            break;

        case SHADOWFALL:
            ventServo.write(0);
            digitalWrite(BUZZER_PIN, LOW);
            break;

        case EXTREMIS:
            ventServo.write(180);
            digitalWrite(BUZZER_PIN, LOW);
            break;

        case MULTI_ERROR:
            ventServo.write(0);
            tone(BUZZER_PIN, 1000);
            break;
    }

    if (currentState != MULTI_ERROR) {
        noTone(BUZZER_PIN);
    }

    int tempByte  = constrain((int)temperature, 0, 255);
    int gasByte   = constrain(gasLevel / 4, 0, 255);
    int lightByte = constrain(lightLevel / 4, 0, 255);

    Wire.beginTransmission(8);
    Wire.write(currentState);
    Wire.write(tempByte);
    Wire.write(gasByte);
    Wire.write(lightByte);
    Wire.write(irCommand);
    Wire.endTransmission();

    delay(200);
}
#include <Wire.h>
#include <Servo.h>

#define LIGHT A0
#define GAS A1
#define TEMP A2

#define BUZZER 8
#define SERVO 9

Servo myServo;

int state = 0;
bool systemActive = false;

bool tempReset = false;
bool blackoutActive = false;
int previousLight = 0;
const int LIGHT_DROP = 300;


void checkIR() {

  Wire.requestFrom(8, 1);

  if (Wire.available()) {

    int command = Wire.read();

    if (command == 1) {

     
      if (state == 0) {

        systemActive = true;
      }

  
      else if (state == 4) {

        tempReset = true;

        state = 1;

        myServo.write(0);

        Serial.println("TEMPERATURE EMERGENCY RESET");
      }
    }
  }
}


void setup() {

  Serial.begin(9600);

  Wire.begin();

  pinMode(BUZZER, OUTPUT);

  myServo.attach(SERVO);

  myServo.write(0);

  noTone(BUZZER);

  previousLight = analogRead(LIGHT);
}


void loop() {

  checkIR();
  int light = analogRead(LIGHT);

  int gas = analogRead(GAS);

  int tempRaw = analogRead(TEMP);

  float temp = tempRaw * 500.0 / 1023.0;

  int drop = previousLight - light;

  if (drop >= LIGHT_DROP) {
  blackoutActive = true;
}

if (light >= 500) {
  blackoutActive = false;
}

bool blackout = blackoutActive;

  if (!systemActive) {

    state = 0;

    Wire.beginTransmission(8);

    Wire.write(state);

    Wire.write(highByte(light));
    Wire.write(lowByte(light));

    Wire.write(highByte(gas));
    Wire.write(lowByte(gas));

    Wire.endTransmission();

    Serial.println("State: 0 - AWAITING RITUAL");

    delay(500);

    return;
  }

  if (temp <= 45) {

    tempReset = false;
  }



  if (temp > 45 && !tempReset) {

    state = 4;

    myServo.write(180);
  }


  else if (tempReset) {

    state = 1;

    myServo.write(0);
  }

  else if (gas > 180 && blackout) {

    state = 5;
  }

  else if (blackout) {

    state = 3;
  }

  else if (gas > 180) {

    state = 2;
  }

  else {

    state = 1;
  }

  if (state == 5) {

    tone(BUZZER, 1000);
  }

  else {

    noTone(BUZZER);
  }

  Wire.beginTransmission(8);

  Wire.write(state);

  Wire.write(highByte(light));
  Wire.write(lowByte(light));

  Wire.write(highByte(gas));
  Wire.write(lowByte(gas));

  Wire.endTransmission();

  Serial.print("Light: ");
  Serial.print(light);

  Serial.print("  Gas: ");
  Serial.print(gas);

  Serial.print("  Temp: ");
  Serial.print(temp);

  Serial.print("  Drop: ");
  Serial.print(drop);

  Serial.print("  State: ");
  Serial.println(state);


  previousLight = light;

  delay(500);
}
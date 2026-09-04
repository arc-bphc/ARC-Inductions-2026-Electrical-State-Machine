#include <Wire.h>
#include <LiquidCrystal.h>

#define SLAVE_ADDR 8
#define IR_PIN 2

LiquidCrystal lcd(12, 11, 5, 4, 3, 6);

volatile byte commandToSend = 0;

byte receivedState = 0;
byte receivedValue = 0;
byte receivedToggle = 0;

void setup() {
  Serial.begin(9600);

  pinMode(IR_PIN, INPUT);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("SYSTEM POWER ON");

  Wire.begin(SLAVE_ADDR);
  Wire.onReceive(receiveData);
  Wire.onRequest(sendCommand);
}

void loop() {

  // IR sensor detects object/beam
  if (digitalRead(IR_PIN) == HIGH) {
    commandToSend = 1;
    delay(300);
  }

  lcd.clear();

  lcd.setCursor(0, 0);

  switch (receivedState) {
    case 0:
      lcd.print("STANDBY");
      break;

    case 1:
      lcd.print("MONITORING");
      break;

    case 2:
      lcd.print("GAS ALERT");
      break;

    case 3:
      lcd.print("BLACKOUT");
      break;

    case 4:
      lcd.print("TEMP EMERGENCY");
      break;

    case 5:
      lcd.print("MULTI-FAULT");
      break;
  }

  lcd.setCursor(0, 1);

  if (receivedToggle == 0) {
    lcd.print("LIGHT:");
  } else {
    lcd.print("GAS:");
  }

  lcd.print(receivedValue);

  delay(150);
}


// Master sends 3 bytes
void receiveData(int bytes) {

  if (Wire.available())
    receivedState = Wire.read();

  if (Wire.available())
    receivedValue = Wire.read();

  if (Wire.available())
    receivedToggle = Wire.read();
}


// Master requests IR command
void sendCommand() {
  Wire.write(commandToSend);
  commandToSend = 0;
}

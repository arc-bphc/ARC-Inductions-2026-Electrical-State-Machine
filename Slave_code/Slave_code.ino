#include <LiquidCrystal.h>
#include <IRremote.h>
#include <Wire.h>

#define SLAVE_ADDR 9
#define ANSWERSIZE 1

int IRsensor=3, RS=13, E=12, DB4=11, DB5=10, DB6=9, DB7=8, state0=1, state1=0;
int state2=0, state3=0, state4=0, state5=0, state, buttoncode, datasent;

LiquidCrystal lcd(RS, E, DB4, DB5, DB6, DB7);
decode_results cmd;

void setup() {
  Serial.begin(9600);
  IrReceiver.begin(IRsensor);
  lcd.begin(16, 2);
  Wire.begin(SLAVE_ADDR);
  Wire.onRequest(requestEvent);
  Wire.onReceive(receiveEvent);
}

void receiveEvent(int howMany) {
  if (Wire.available() > 0) {
    state = Wire.read();
  }
}

void requestEvent() {
  Wire.write(datasent);
  
}

void loop() {
  if (IrReceiver.decode() > 0) {
    buttoncode = IrReceiver.decodedIRData.command;
    IrReceiver.resume();
  }

  if (buttoncode == 12) { datasent = 12; }
  if (buttoncode == 16) { datasent = 16; }
  if (buttoncode == 17) { datasent = 17; }
  if (buttoncode == 22) {  datasent = 22;  buttoncode=0; }
  if(state !=6 && datasent==22)

  {
    datasent=0;
  }

  if (state >= 0 && state <= 7) {
    if (state == 0) {
      lcd.setCursor(0, 0); lcd.print("AWAITING RITUAL ");
      lcd.setCursor(0, 1); lcd.print("                ");
    }
    if (state == 5) {
      lcd.setCursor(0, 0); lcd.print("COOKED          ");
      lcd.setCursor(0, 1); lcd.print("                ");
    }
    if (state == 6) {
      lcd.setCursor(0, 0); lcd.print("TEMP<45         ");
      lcd.setCursor(0, 1); lcd.print("Press 6         ");
    }
    if (state == 7) {
      lcd.setCursor(0, 0); lcd.print("MULTIPLE PROBLEM");
      lcd.setCursor(0, 1); lcd.print("DETECTED        ");
    }
    if (state == 1) {
      lcd.setCursor(0, 0); lcd.print("1-GAS STATS     ");
      lcd.setCursor(0, 1); lcd.print("2-Brightness    ");
    }
    if (state == 2) {
      lcd.setCursor(0, 0); lcd.print("TOXIC PURGE     ");
      lcd.setCursor(0, 1); lcd.print("                ");
    }
    if (state == 3) {
      lcd.setCursor(0, 0); lcd.print("NOCTIS PROTOCOL ");
      lcd.setCursor(0, 1); lcd.print("                ");
    }
  } else {
    if (buttoncode == 17) {
      lcd.setCursor(0, 0); lcd.print("BRIGHTNESS:     ");
      lcd.setCursor(0, 1); lcd.print(state - 10);
      lcd.print("                "); 
    }
    if (buttoncode == 16) {
      lcd.setCursor(0, 0); lcd.print("Gas Level:      ");
      lcd.setCursor(0, 1); lcd.print(state * 2);
      lcd.print("                "); 
    }
  }
}

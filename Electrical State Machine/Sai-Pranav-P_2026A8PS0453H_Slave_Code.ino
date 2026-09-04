/*
This code has been written by Sai Pranav Perugupalli - 2026A8PS0453H.
For some reason, TinkerCAD is throwing an error that I cannot point out.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <IRremote.h>

#define slave_addr 8
#define ir_pin 2
#define IR_POWER 0x00
#define IR_RESET 0x01
#define IR_TOGGLE 0x02

LiquidCrystal_I2C lcd(0x27, 16, 2);


volatile byte currentState = 0;
volatile byte gasPct = 0;
volatile byte lightPct = 0;
volatile byte pendingCommand = 0;

bool showGasOrLight = true;
byte previousState = 255;
bool previousToggle = true;
byte previousGas = 255;
byte previousLight = 255;

void setup() {
  
  Wire.begin(slave_addr);
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
  
  IrReceiver.begin(ir_pin);
  
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("AWAITING RITUAL");
}

void loop() {

  if (IrReceiver.decode()) {
      byte cmd = IrReceiver.decodedIRData.command;
      if (cmd == IR_POWER) pendingCommand = 'W';
      else if (cmd == IR_RESET) pendingCommand = 'R';
      else if (cmd == IR_TOGGLE) showGasOrLight = !showGasOrLight;

      IrReceiver.resume();
    }
  
//------------------------------------------------------------------
  if (currentState != previousState || showGasOrLight != previousToggle || gasPct != previousGas || lightPct != previousLight) {
    lcd.clear();
    lcd.setCursor(0, 0);
  
  switch (currentState) {
    
    case 0:
        lcd.print("AWAITING RITUAL");
        break;
    
    case 1:
        if (showGasOrLight) {
          lcd.print("ATMOSPHERE PURITY");
          lcd.setCursor(0, 1);
          lcd.print("GAS: ");
          lcd.print(gasPct);
          lcd.print("%");
        } else {
          lcd.print("AMBIENT LIGHT");
          lcd.setCursor(0, 1);
          lcd.print("LIGHT: ");
          lcd.print(lightPct);
          lcd.print("%");
        }
        break;

      case 2:
        lcd.print("TOXIC PURGE");
        break;

      case 3:
        lcd.print("NOCTIS PROTOCOL");
        break;

      case 4:
        lcd.print("COOKED");
        break;

      case 5:
        lcd.print("MULTIPLE PROBLEMS");
        lcd.setCursor(0, 1);
        lcd.print("DETECTED");
        break;
    }
 //------------------------------------------------------------------
    previousState = currentState;
    previousToggle = showGasOrLight;
    previousGas = gasPct;
    previousLight = lightPct;
 }

  delay(50);
}


void receiveEvent(int bytes) {
    if (bytes == 3) {
        currentState = Wire.read();
        gasPct = Wire.read();
        lightPct = Wire.read();
    } else {
        while (Wire.available()) {
            Wire.read();
        }
    }
}


void requestEvent() {
  Wire.write(pendingCommand);
  pendingCommand = 0;
}

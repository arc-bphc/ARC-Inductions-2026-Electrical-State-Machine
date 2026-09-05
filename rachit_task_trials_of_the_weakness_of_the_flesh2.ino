#include <Wire.h>
#include <IRremote.hpp>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

volatile byte receivedState = 0;
volatile int receivedLight = 0;
volatile int receivedGas = 0;
volatile bool newDataAvailable = false;
volatile byte pendingCommand = 0;

bool showGas = false; // Toggle between Light and Gas telemetry display

void setup() {
  Wire.begin(8); // Slave I2C Address 8
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
  
  IrReceiver.begin(7, ENABLE_LED_FEEDBACK);
  
  lcd.init();
  lcd.backlight();
}

void loop() {
  // Process IR Remote Inputs
  if (IrReceiver.decode()) {
    uint16_t command = IrReceiver.decodedIRData.command;
    
    // Command Mapping (Standard Tinkercad Remote Commands)
    if (command == 0x45 || command == 0x00) {      // Power/Start Button
      pendingCommand = 1;
    } else if (command == 0x46 || command == 0x01) { // Toggle Mode Button
      showGas = !showGas;
    } else if (command == 0x47 || command == 0x02) { // Reset/Stop Button
      pendingCommand = 3;
    }
    
    IrReceiver.resume();
  }

  // Refresh LCD screen when new packet is received from Master
  if (newDataAvailable) {
    updateLCDDisplay(receivedState, receivedLight, receivedGas, showGas);
    newDataAvailable = false;
  }

  delay(50);
}

void updateLCDDisplay(byte state, int light, int gas, bool displayGas) {
  static byte lastState = 255;
  static bool lastDisplayMode = false;

  if (state != lastState || (state == 1 && displayGas != lastDisplayMode)) {
    lcd.clear();
    lcd.setCursor(0, 0);

    switch (state) {
      case 0:
        lcd.print("AWAITING RITUAL");
        break;
      case 1:
        lcd.print(displayGas ? "Gas: " : "Light: ");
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
        lcd.print("MULTIPLE");
        lcd.setCursor(0, 1);
        lcd.print("PROBLEMS DETECT");
        break;
    }

    lastState = state;
    lastDisplayMode = displayGas;
  }

  // Active state telemetry update
  if (state == 1) {
    lcd.setCursor(7, 0);
    lcd.print("     "); // Clear trailing characters
    lcd.setCursor(7, 0);
    lcd.print(displayGas ? gas : light);
  }
}

void receiveEvent(int howMany) {
  if (howMany >= 5) {
    receivedState = Wire.read();
    
    byte hiLight = Wire.read();
    byte loLight = Wire.read();
    receivedLight = (hiLight << 8) | loLight;
    
    byte hiGas = Wire.read();
    byte loGas = Wire.read();
    receivedGas = (hiGas << 8) | loGas;

    newDataAvailable = true;
  }
}

void requestEvent() {
  Wire.write(pendingCommand);
  pendingCommand = 0; // Clear command buffer after transmitting
}
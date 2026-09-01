#include <Wire.h>
#include <LiquidCrystal.h>

LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

#define IR_SENSOR 8

int lightValue = 0;
int gasValue = 0;
int state = 0;
bool activationRequested = false;
bool showGas = false;
void setup() {
  lcd.begin(16, 2);

  Wire.begin(8);
  Wire.onReceive(receiveState);
  Wire.onRequest(sendCommand);

  pinMode(IR_SENSOR, INPUT);

  lcd.print("AWAITING RITUAL");
}

void loop() {
  int irValue = digitalRead(IR_SENSOR);

  if (irValue == LOW) {
    activationRequested = true;
     if (state == 1) {
    showGas = !showGas;
  }

  delay(200);
  }

  delay(50);
}

void sendCommand() {
  if (activationRequested) {
    Wire.write(1);
    activationRequested = false;
  }
  else {
    Wire.write(0);
  }
}

void receiveState(int bytes) {
  state = Wire.read();
	  if (Wire.available() >= 4) {

    int lightHigh = Wire.read();
    int lightLow = Wire.read();

    int gasHigh = Wire.read();
    int gasLow = Wire.read();

    lightValue = (lightHigh << 8) | lightLow;
    gasValue = (gasHigh << 8) | gasLow;
  }
  int lightPercent = map(lightValue, 0, 1023, 0, 100);
  int gasPercent = map(gasValue, 0, 1023, 0, 100);
  
  lcd.clear();

  if (state == 0) {
    lcd.print("AWAITING RITUAL");
  }
  else if (state == 1) {
     

    if (showGas) {
      lcd.print("Air Purity:");
      lcd.setCursor(0, 1);
      lcd.print(gasValue);
      lcd.print("%");
    }

    else {
      lcd.print("Ambient Light:");
      lcd.setCursor(0, 1);
      lcd.print(lightValue);
      lcd.print("%");
    }
  }
  
  else if (state == 2) {
    lcd.print("TOXIC PURGE");
  }
  else if (state == 3) {
    lcd.print("NOCTIS PROTOCOL");
  }
  else if (state == 4) {
    lcd.print("COOKED");
  }
  else if (state == 5) {
    lcd.print("MULTIPLE PROBLEMS");
    lcd.setCursor(0, 1);
    lcd.print("DETECTED");
  }
}
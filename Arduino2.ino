#include <IRremote.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x20, 16, 2);

int g = 0;
int l = 0;
int t = 0;

void setup() {
  lcd.init();
  Serial.begin(9600);
  lcd.backlight();
  
  
  IrReceiver.begin(2);
  pinMode(8, OUTPUT);
  delay(500);
}

char s = 'i';
int c = 0;
int a = 0;
bool st = false;
bool p = false;

void loop() {
  if (IrReceiver.decode()) {
    int b = IrReceiver.decodedIRData.command;
    switch (b) {
      case 0:
        lcd.clear();
        s = 's';
        Serial.print(2);
        Serial.println();
        break;
      case 16:
        lcd.clear();
        s = 'G';
        break;
      case 17:
        lcd.clear();
        s = 'L';
        break;
      case 18:
        lcd.clear();
        s = 'T';
        break;
    }
    IrReceiver.resume();
  }

  if (s != 'i') {
    st = true;
  }
  switch (s) {
    case 'i':
      lcd.setCursor(0, 0);
      lcd.print("AWAITING RITUAL");
      break;
    case 's':
      lcd.setCursor(0, 0);
      lcd.print("SCANNING...");
      break;
    case 't':
      lcd.setCursor(0, 0);
      lcd.print("TOXIC PURGE");
      delay(1000);
      lcd.clear();
      break;
    case 'l':
      lcd.setCursor(0, 0);
      lcd.print("NOTICS PROTOCOL");
      delay(1000);
      lcd.clear();
      break;
    case 'h':
      lcd.setCursor(0, 0);
      lcd.print("COOKED");
      Serial.print(1);
      Serial.println();
      delay(1000);
      lcd.clear();
      break;
    case 'a':
      lcd.setCursor(0, 0);
      lcd.print("MULTIPLE PROBLEMS DETECTED");
      digitalWrite(8, HIGH);
      delay(1000);
      lcd.clear();
      digitalWrite(8, LOW);
      break;
  }

  if (Serial.available() > 0) {
    g = Serial.parseInt();
    l = Serial.parseInt();
    t = Serial.parseInt();
    
    while (Serial.available() > 0) {
      Serial.read();
    }
    switch (s) {
      case 'G':
        lcd.setCursor(0, 1);
        lcd.print("TOXICITY:");
        lcd.setCursor(9, 1);
        lcd.print("  ");
        lcd.setCursor(9, 1);
        lcd.print(g);
        break;
      case 'L':
        lcd.setCursor(0, 1);
        lcd.print("AMBIENCE:");
        lcd.setCursor(10, 1);
        lcd.print("    ");
        lcd.setCursor(10, 1);
        lcd.print(l);
        break;
      case 'T':
        lcd.setCursor(0, 1);
        lcd.print("TEMPERATURE:");
        lcd.setCursor(13, 1);
        lcd.print("  ");
        lcd.setCursor(13, 1);
        lcd.print(t);
        break;
    }

    c = l;
    if (g > 500 || (c - a) > 200 || t > 45) {
      if (g > 500 && (c - a) < 200 && t < 45) {
        lcd.clear();
        delay(10);
        s = 't';
        p = false;
      } 
      else if (g < 500 && (c - a) > 200 && t < 45) {
        lcd.clear();
        delay(10);
        s = 'l';
        p = false;
      } 
      else if (g < 500 && (c - a) < 200 && t > 45) {
        s = 'h';
        delay(10);
        p = false;
        lcd.clear();
      } 
      else {
        s = 'a';
        p = true;
        lcd.clear();
        delay(10);
      }
    }
    a = c;
  }
}

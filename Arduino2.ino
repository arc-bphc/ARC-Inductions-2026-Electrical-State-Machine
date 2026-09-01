#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <IRremote.h>

#define adrs 9
volatile int b = 0; 
volatile bool newData = false; 
LiquidCrystal_I2C lcd(0x27, 16, 2);

int a = 0, d = 0, g = 0, t = 0, l = 0, s = 0;
bool cookedLock = false;

int last_s = 0; 
int last_a = 0; 
int last_l = -1;
int last_g = -1;
int last_d = -1;

void setup() {
  pinMode(7, OUTPUT);
  Serial.begin(9600);
  IrReceiver.begin(2, ENABLE_LED_FEEDBACK);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("AWAITING RITUAL");
  Wire.begin(adrs);
  Wire.onReceive(receiveEvent);
  Serial.println("Started");
  delay(500);
}

void receiveEvent(int howMany) {
  if (Wire.available() >= 5) {
    g = map(Wire.read(), 0, 255, 100, 0);
    t = map(Wire.read(), 0, 255, -40, 120);
    l = map(Wire.read(), 0, 255, 0, 100);
    d = Wire.read();
    a = Wire.read();
    if (a == 1 && d == 2) {
      cookedLock = true;
    }
    newData = true; 
  }
}

void loop() {
  
  
  
  // reading the ir sensor
  if (IrReceiver.decode()){
    int b = IrReceiver.decodedIRData.command;
    Serial.print(">");
    Serial.println(b);
    switch(b){
      case 0:  s = 0; break;
      case 16: s = 1; break;
      case 17: s = 2; break;
      case 18: s = 3; break;
      case 12: 
        cookedLock = false; 
        break;
      default: break;
    }
    IrReceiver.resume();
  }
  
  if (newData) {
    newData = false; 
  }

  // LCD Dispaly for data
  
  if (cookedLock) {
    a = 1;
    d = 2;
  }
  
  if (a != last_a) {
    lcd.clear(); 
    if (a == 0) {
      s = 0;       
      last_s = -1; 
    } else {
      last_d = -1; 
    }
    last_a = a;
  }

  if (a == 0) {
    if (s != last_s) {
      lcd.clear();
      if (s == 0) {
        lcd.setCursor(0, 0);
        lcd.print("AWAITING RITUAL");
      } 
      else if (s == 1) {
        lcd.setCursor(0, 0);
        lcd.print("Light Level");
      } 
      else if (s == 2) {
        lcd.setCursor(0, 0);
        lcd.print("Air Purity");
      }
      last_s = s;  
      last_l = -1; 
      last_g = -1; 
    }
    
    if (s == 1 && l != last_l) {
      lcd.setCursor(0, 1);
      lcd.print(l);
      lcd.print("    ");
      last_l = l;
    } 
    else if (s == 2 && g != last_g) {
      lcd.setCursor(0, 1);
      lcd.print(g);
      lcd.print("    "); 
      last_g = g;        
    }
  }
  
  //
  
  
  
  //LCD Display for warnings
  else if (a == 1) {
    if (d != last_d) {
      lcd.clear();
      switch(d) {
        case 1:
          lcd.setCursor(0, 0);
          lcd.print("TOXIC PURGE");
          break;
        case 2:
          lcd.setCursor(0, 0);
          lcd.print("COOKED");
          break;
        case 3:
          lcd.setCursor(0, 0);
          lcd.print("NOCTICS");
          break;
        case 4:
          lcd.setCursor(0, 0);
          lcd.print("MULTIPLE PROBLEMS");
          break;
      }
      last_d = d;
    }
    
    //
  }
  //
  
}

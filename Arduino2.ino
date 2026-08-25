#include <IRremote.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x20, 16, 2);
int g=0;
int l = 0;
int t= 0;
char s = 'i';
int c = 0;
int a = 0;
bool st =false;
bool p = false;
void setup()
{
  lcd.init();
  Serial.begin(9600);
  lcd.backlight();
  IrReceiver.begin(2);
  pinMode(8, OUTPUT);
  delay(500);
}

void loop()
{
  if (IrReceiver.decode()){
    int b = IrReceiver.decodedIRData.command;
    if(b == 0){
      	lcd.clear();
    	s =  's';
      Serial.print(2);
      Serial.println();
    }
    else if(b == 16){
      	lcd.clear();
    	s =  'G';
    }
    else if(b == 17){
      	lcd.clear();
    	s =  'L';
    }
    else if(b == 18){
      	lcd.clear();
    	s =  'T';
    }
    IrReceiver.resume();
  }
  if (s != 'i'){
  st = true;}
  if(s == 'i'){
  lcd.setCursor(0,0);
  lcd.print("AWAITING RITUAL");
  }
  if(s == 's'){
    lcd.setCursor(0,0);
  	lcd.print("SCANNING...");
  }
  if(s == 't'){
  	lcd.setCursor(0,0);
  	lcd.print("TOXIC PURGE");
    delay(1000);
    lcd.clear();
  }
  if(s == 'l'){
  	lcd.setCursor(0,0);
  	lcd.print("NOTICS PROTOCOL");
    delay(1000);
    lcd.clear();
  }
  if(s == 'h'){
  	lcd.setCursor(0,0);
  	lcd.print("COOKED");
    Serial.print(1);
    Serial.println();
    delay(1000);
    lcd.clear();
  }
  if(s == 'a'){
  	lcd.setCursor(0,0);
  	lcd.print("MULTIPLE PROBLEMS DETECTED");
    digitalWrite(8, HIGH);
    delay(1000);
    lcd.clear();
    digitalWrite(8, LOW);
  }
  if (Serial.available() > 0){
    g = Serial.parseInt();
    l = Serial.parseInt();
    t = Serial.parseInt();
    while(Serial.available() > 0){
    	Serial.read();
    }
    if (s == 'G'){
    lcd.setCursor(0, 1);
    lcd.print("TOXICITY:");
    lcd.setCursor(9, 1);
    lcd.print("  ");
    lcd.setCursor(9, 1);
    lcd.print(g);}
    if (s == 'L'){
    lcd.setCursor(0, 1); 
    lcd.print("AMBIENCE:");
    lcd.setCursor(10, 1);
    lcd.print("    "); 
    lcd.setCursor(10, 1);
    lcd.print(l);}
    if (s == 'T'){
    lcd.setCursor(0, 1);
    lcd.print("TEMPERATURE:"); 
    lcd.setCursor(13, 1);
    lcd.print("  "); 
    lcd.setCursor(13, 1);
    lcd.print(t);}
    c = l;
    if(g > 500 || (c - a) > 200 || t > 45){
    if(g > 500 && (c - a) < 200 && t < 45){
      	lcd.clear();
      delay(10);
    	s = 't';
      	p = false;
    }
    else if (g < 500 && (c - a) > 200 && t < 45){
      	lcd.clear();
      delay(10);
    	s = 'l';
      	p = false;
    }
    else if (g < 500 && (c - a) < 200 && t > 45){
    	s = 'h';
      delay(10);
      	p = false;
      	lcd.clear();
    }
    else{
    	s = 'a';
      	p = true;
      lcd.clear();
      delay(10);
    }
    }
    a = c;
  }
}

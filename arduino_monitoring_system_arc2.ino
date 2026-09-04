#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <IRremote.h>

#define Slave_Addr 9      
const int IR_Recv = 7;
int remoteState = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);   
                  

void setup() {
  Wire.begin(Slave_Addr);  
  IrReceiver.begin(IR_Recv, ENABLE_LED_FEEDBACK);
  Serial.begin(9600);

  lcd.init();                         
  lcd.backlight();                     

  Wire.onReceive(receive_Func);       
  Wire.onRequest(request_Func);
  
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("AWAITING RITUAL");
  Serial.println("YO");
}

void receive_Func(int numBytes) { 
  byte s;
  int value;
  while (Wire.available()) {
    if (!s){
      s = Wire.read();
    }
    else{
      byte high = Wire.read();
      if (Wire.available()){
      	byte low = Wire.read();
        value = (high << 8) | low;
      }
      else{
      	value = high;
      }
    }
  }
  
  lcd.clear();
  lcd.setCursor(0,0);
  
  switch((int)s){
  	case 0:
    	lcd.print("Light :");
    	lcd.print(value);
    	lcd.print("%");
    	break;
    case 1:
    	lcd.print("Gas: ");
    	lcd.print(value);
    	break;
    case 2:
    	lcd.print("Temp:");
    	lcd.print(value);
 		lcd.print("C");
    	break;
    case 3:
    	lcd.print("COOKED");
    	break;
    case 4:
    	lcd.print("MULTIPLE");
    	lcd.setCursor(0,1);
    	lcd.print("PROBLEMS DETECTED");
    	break;
    case 5:
    	lcd.print("TOXIC PURGE");
    	Serial.println("HI THERE");
    	break;
    case 6:
    	lcd.print("NOCTIS PROTOCOL");
    	break;
  }
}

void request_Func() {                 
  Wire.write((byte)remoteState);
}

void loop() {
  lcd.clear();
  delay(50);
  if (IrReceiver.decode()) {
    long int decode = IrReceiver.decodedIRData.decodedRawData; 
    
    switch(decode){
      case -16728320:
      	remoteState = 9;
        Serial.println("Power button pressed");
     	break;
      case -217268480:
      	remoteState = 0;
      	Serial.println("Pressed 0");
      	break;
      case -284115200:
      	remoteState = 1;
      	break;
      case -300826880:
      	remoteState = 2;
      	break;
      case -317538560:
      	remoteState = 3;
      	break;
    }
    
    IrReceiver.resume();
  }
  
  Serial.println(remoteState);
}
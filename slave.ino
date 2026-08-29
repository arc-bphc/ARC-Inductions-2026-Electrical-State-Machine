/**
  Not much intresting here go back to master
  just ir input getting
  and screen displaying logic
*/

#define DECODE_NEC
#include <string.h>
#include <Wire.h>
#include <IRremote.hpp>
#include <LiquidCrystal.h>

LiquidCrystal lcd(12,11,6,5,4,3);
const int ir_pin = 2;

bool button_sent = true;
char button_pressed = '\0';

void setup()
{
  Serial.begin(9600);
  IrReceiver.begin(ir_pin,ENABLE_LED_FEEDBACK);
  
  pinMode(LED_BUILTIN, OUTPUT);
  lcd.begin(16,2);

  Wire.begin(9);
  Wire.onReceive(receive_event);
  Wire.onRequest(request_event);

}

void loop()
{
  if(IrReceiver.decode())
  {
    const unsigned long power = 0xFF00BF00;
    const unsigned long one = 0xEF10BF00;
    
    switch (IrReceiver.decodedIRData.decodedRawData){
      case power:
        button_pressed = 'p';
      break;
      case one:
        button_pressed = 't';
      break;
    }
    
    IrReceiver.resume();
  }
  
  delay(100);
}
// LCD Optimization uwu
String prev_text = "";
void receive_event(int byte_recieved)
{
  String text = "";
  int index = 0;
  while (Wire.available() && index < 32){
    text += (char)Wire.read();
    index ++;
  }
  
  if(text != prev_text){
    // for multi line input 
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(text.substring(0,16).c_str());
    lcd.setCursor(0, 1);
    lcd.print(text.substring(16).c_str());
    prev_text = text;
  }
}

void request_event(){
  Wire.write(button_pressed);
  button_pressed = '\0';
}
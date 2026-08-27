//https://www.tinkercad.com/things/8cChDPvVwJH-glorious-juttuli/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard%2Fdesigns%2Fall
#include <IRremote.h>
#include <LiquidCrystal.h>
#include <Wire.h>
#define SLAVE_ADDR 9
#define ANSWERSIZE 1
int IRsensor=3, RS=13, E=12, DB4=11,DB5=10,DB6=9,DB7=8,state0=1,state1=0;
int state2=0,state3=0,state4=0,state5=0,state,buttoncode,datasent;

LiquidCrystal lcd(RS,E,DB4,DB5,DB6,DB7);
decode_results cmd;
void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
 IrReceiver.begin(IRsensor);
  lcd.begin(16,2);
  Wire.begin();
}

void loop() {
  // put your main code here, to run repeatedly:
  if(IrReceiver.decode()>0)
  {
    buttoncode=IrReceiver.decodedIRData.command;
    IrReceiver.resume();
  }

  if(buttoncode==12)
  {
    datasent=12;
  }
  if(buttoncode==16)
  {
    datasent=16;
  }
  if(buttoncode==17)
  {
    datasent=17;
  }
  if(buttoncode==22)
  {
    datasent=22;
  }
Wire.beginTransmission(SLAVE_ADDR);
Wire.write(datasent);
Wire.endTransmission();
Wire.requestFrom(SLAVE_ADDR,ANSWERSIZE);
if(Wire.available()>0)
{
state=Wire.read();
}
if(state>=0 && state<=7)
{
if(state==0)
{
  lcd.setCursor(0,0);
  lcd.print("AWAKENING RITUAL               ");
  lcd.setCursor(0,1);
  lcd.print("                                ");
}
if(state==5)
{
  lcd.setCursor(0,0);
  lcd.print("COOKED          ");
  lcd.setCursor(0,1);
  lcd.print("                            ");
}
if(state==6)
{
  lcd.setCursor(0,0);
  lcd.print("TEMP<45       ");
  lcd.setCursor(0,1);
  lcd.print("Press 6            ");
}
if(state==7)
{
  lcd.setCursor(0,0);
  lcd.print("MULTIPLE PROBLEM          ");
  lcd.setCursor(0,1);
  lcd.print("DETECTED");
}
if(state==1)
{
  lcd.setCursor(0,0);
  lcd.print("1-GAS STATS        ");
  lcd.setCursor(0,1);
  lcd.print("2-Brightness       ");
}
}
else
{
  if(buttoncode==17)
  {
    lcd.setCursor(0,0);
    lcd.print("BRIGHTNESS:         "); 
    lcd.setCursor(0,1);
    lcd.print(state);
    lcd.print("              "); 
  }
  if(buttoncode==16)
  {
    lcd.setCursor(0,0);
    lcd.print("Gas Level:      ");
    lcd.setCursor(0,1);
    lcd.print(state*2);
    lcd.print("           "); 
  }
}
}

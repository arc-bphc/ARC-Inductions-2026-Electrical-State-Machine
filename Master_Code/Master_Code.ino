//https://www.tinkercad.com/things/8cChDPvVwJH-glorious-juttuli/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard%2Fdesigns%2Fall
#include <IRremote.h>
#include <LiquidCrystal.h>
#include <Wire.h>
#define SLAVE_ADDR 9;
#define ANSWERSIZE 1;
int IRsensor=3, RS=13, E=12, DB4=11,DB5=10,DB6=9,DB7=8,state0=1,state1=0;
int state2=0,state3=0,state4=0,state5=0,state;
IR recv IR(IRsensor);
LiquidCrystal lcd(RS,E,DB4,DB5,DB6,DB7);
decode_results cmd;
void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  IR.enable IRIn();
  lcd.begin(16,2);
  Wire.begin();
}

void loop() {
  // put your main code here, to run repeatedly:
  

}

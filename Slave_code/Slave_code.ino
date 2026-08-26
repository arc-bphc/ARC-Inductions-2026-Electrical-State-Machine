//https://www.tinkercad.com/things/8cChDPvVwJH-glorious-juttuli/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard%2Fdesigns%2Fall
#include <SERVO.h>
#include <Wire.h>
#define SLAVE_ADDR 9;
#define ANSWERSIZE  1;
int servopin=10;, servopos=0,state0=1,state1=0,state2=0,state3=0,state4=0,state5=0;
int gassensor=A0,photoresistor=A1,buzzer=12,temp=A3;
int statesending,receiving;
int gassensorvoltage,photoresistorvoltage,tempvoltage;
int brightsituation,gassituation,tempsituation;
float brightness,temperaturec,gas;
int blackoutcount=0;
Servo myservo;
void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  myservo.attach(servopin);
  Wire.begin(SLAVE_ADDR);
  Wire.onRequest(requestEvent);
  Wire.onReceive(receiveEvent);
  pinMode(gassensor,INPUT);
  pinMode(photoresistor,INPUT);
  pinMode(buzzer,OUTPUT);
  pinMode(temp,INPUT);

}
void receiveEvent()
{

}
void requestEvent()
{

}


void loop() {
  // put your main code here, to run repeatedly:
gassensorvoltage=analogRead(gassensor);
photoresistorvoltage=analogRead(photoresistor);
tempvoltage=analogRead(temp);
temperaturec=(165.0/338.0)*(tempvoltage-20.0)-40.0;
gas=gassensorvoltage;
brightness=(100.0/901.0)*(photoresistorvoltage-28);
if(temperaturec>=45)
{
  tempsituation=1;
}
else if(temperaturec < 45)
{
  tempsituation=0;
}
if(brightness<=10)
{
  brightsituation=1;
  blackoutcount=blackoutcount+1;
}
else if(brightness>10)
{
  brightsituation=0;
}
if(gas>180)
{
  gassituation=1;
}
else if(gas<=180)
{
  gassituation=0;
}


}

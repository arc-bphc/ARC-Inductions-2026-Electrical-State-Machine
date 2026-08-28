//https://www.tinkercad.com/things/8cChDPvVwJH-glorious-juttuli/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard%2Fdesigns%2Fall
#include <Servo.h>
#include <Wire.h>
#define SLAVE_ADDR 9
#define ANSWERSIZE  1
int servopin=10, servopos=0,state0=1,state1=0,state2=0,state3=0,state4=0,state5=0;
int gassensor=A0,photoresistor=A1,buzzer=12,temp=A3,countt=0;
byte statesending,receiving,receivingforstate1;
int gassensorvoltage,photoresistorvoltage,tempvoltage;
int brightsituation=0,gassituation=0,tempsituation=0;
int counttemp=0;
float brightness,temperaturec,gas;
int blackoutcount=0,tempcount=0,gascount=0,gassending=0,brightsending=0;
Servo myservo;
void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  myservo.attach(servopin);
  Wire.begin();
 
  pinMode(gassensor,INPUT);
  pinMode(photoresistor,INPUT);
  pinMode(buzzer,OUTPUT);
  pinMode(temp,INPUT);
  myservo.write(0);

}


void loop() {
  // put your main code here, to run repeatedly:
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write(statesending);
  Wire.endTransmission();
  Wire.requestFrom(SLAVE_ADDR, ANSWERSIZE);
  if(Wire.available()>0)
  {
    receiving=Wire.read();
  }
gassensorvoltage=analogRead(gassensor);
photoresistorvoltage=analogRead(photoresistor);
tempvoltage=analogRead(temp);
temperaturec=(165.0/338.0)*(tempvoltage-20.0)-40.0;
gas=gassensorvoltage;
brightness=(100.0/901.0)*(photoresistorvoltage-28.0);
if(temperaturec>=45)
{
  if(tempsituation==0)
  {
    tempcount=tempcount+1;
  }
  tempsituation=1;
}
else if(temperaturec < 45)
{
  tempsituation=0;
}
if(brightness<=10)
{
  if(brightsituation==0)
  {
    blackoutcount=blackoutcount+1;
  }
  brightsituation=1;
 
}
else if(brightness>10)
{
  brightsituation=0;
}
if(gas>180)
{
  if(gassituation==0)
  {
    gascount=gascount+1;
  }
  gassituation=1;
}
else if(gas<130)
{
  gassituation=0;
  
}
if(tempsituation==1 )          
{
  digitalWrite(buzzer,LOW);
  if(countt==0)      
  {
    countt=1;
  }
    statesending=5;
    myservo.write(180);
    
  
}
else if(tempsituation==0 && countt==1)   //added the countt variable here to mark the state just atfter high temp, so user will have to first close the servo then only anything else will run on the code.
{
  statesending=6;
   digitalWrite(buzzer,LOW); 
  
  if(receiving==22)
  {
    countt=0;
    myservo.write(0);
    statesending=0;
     digitalWrite(buzzer,LOW); 
    
  }
}
if(tempsituation==0 && gassituation==0 && brightsituation==0 && countt==0 && state1==0)
{
  statesending=0;
   digitalWrite(buzzer,LOW); 
   
}
else if(tempsituation==0 && countt==0 && brightsituation==1 && gassituation==1 && state1==0)
{
  statesending=7;
  digitalWrite(buzzer,HIGH);
  
}
if(receiving==12 && (brightsituation==0 || gassituation==0) &&  (brightsituation==1 || gassituation==1) && tempsituation==0 && countt==0)
{
state1=1;
}
else if(brightsituation==1 && gassituation==1 && tempsituation==0 && countt==0)
{
  state1=0;
}
if (state1==1 )

{ 
  if(brightsending==0 && gassending==0)
  {
  statesending=1;
  }
  Wire.requestFrom(SLAVE_ADDR, ANSWERSIZE);
  if(Wire.available()>0)
  {
    receivingforstate1=Wire.read();
  }
  if(receivingforstae1==16)
  {
    gassending=1;
   
    
    statesending=gas/2;
    
    
  }
  else{
    gassending=0;
  }
  if(receivingforstate1==17)
  { 

    brightsending=1;
    statesending=brightness;
  }
  else
  {
    brightsending=0;
  }
  if(gassituation==1)
  {
    statesending=2;
  }
  else if(gassituation==0)
  {
    statesending=1;
  }
  if(brightsituation==1)
  {
    statesending=3;
  }
  else if(brightsending==0)
  {
    statesending=1;
  }
}
}

#include <Wire.h>
#include <Servo.h>

int temp,light,gas;
int state = 0;
Servo myservo; // Initialise Servo Object

void setup() 
{
  myservo.attach(10);  //Servo Motor
  pinMode(2,OUTPUT);   //Piezo Buzzer
  pinMode(A0,INPUT);   //Temperature Sensor
  pinMode(A1,INPUT);   //Photoresistor
  pinMode(A2,INPUT);   //Gas Sensor

  Wire.begin(); // Joining as Master
}

void loop() 
{
  temp = map(analogRead(A0),20,358, -40,125);
  light = analogRead(A1);
  gas = analogRead(A2);
  
  Wire.beginTransmission(0x08);
  Wire.write(temp);
  Wire.write(light);
  Wire.write(gas);
  Wire.endTransmission();

  Wire.requestFrom(0x08,1);
  if (Wire.available()) {
    state = Wire.read();
  }
  if (state==4) {
    myservo.write(180);
  } else {
    myservo.write(92);
  }
  
  if (state==5) {
    digitalWrite(2,HIGH);
  } else {
    digitalWrite(2,LOW);
  }

  delay(1020);
}

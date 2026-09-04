#include <Wire.h>
#include <Servo.h>

#define Slave_Addr 9 

const int photoR = A0;
const int gasSen = A1;
const int servoPin = 6;
const int tempSen = A3;
const int buzzPin = 8;
const int lightDropThreshold = 175;

int state;
bool actvState = false;

int light = 0;
int c = 0;
int gasRead;
int t;
float tempC;
bool tempEmergency = false;
bool gasEmergency = false;
bool lightEmergency = false;

Servo myServo;

void setup()
{
  Wire.begin();
  pinMode(buzzPin,OUTPUT);
  myServo.attach(servoPin);
  myServo.write(0);
  
  Serial.begin(9600);
}

void loop()
{
  delay(50);
  Wire.requestFrom(Slave_Addr,1);
  if (Wire.available()){
  	state = Wire.read();
    if (state == 9){
      actvState = true;
    }
    else if (state == 0){
      tempEmergency = false;
      myServo.write(0);
    }
  }
  
  if (actvState && !(tempEmergency)){
    
    int k = light;
  	light = analogRead(photoR);
    gasRead = analogRead(gasSen);
    if (gasEmergency && gasRead < 130){
      gasEmergency = false;
    }
    if (lightEmergency && ((k - light) <= lightDropThreshold || c == 0)){
      lightEmergency = false;
      Serial.println("Light readings normal again");
    }
    t = analogRead(tempSen);
    
    tempC = ((t * (5.0/1023.0)) - 0.5) * 100;//10mV per degree change
    Wire.beginTransmission(Slave_Addr);
    char message[64];
    if (gasRead <= 180 && tempC <= 45.0 && ((k - light) <=  lightDropThreshold || c == 0)){

      if (state == 1){
        int percentData = (light*100)/1023;
        Wire.write((byte)0);
        Wire.write((byte)percentData);
        //displaying percentage data for brightness
      }
      else if (state == 2){
        
        Wire.write((byte)1);
        Wire.write((byte)(gasRead >> 8));    
		Wire.write((byte)(gasRead & 0xFF));  
      }
      
      else if (state == 3){
        Wire.write((byte)2);
        Wire.write((byte)tempC);
      }
      
    }
    else{
      if (tempC > 45.0){
        Wire.write((byte)3);
        myServo.write(180);
        tempEmergency = true;
      }
      
      else if ( gasRead > 180 || gasEmergency ){
        gasEmergency = true;
        if ((k - light) > lightDropThreshold && c > 0){
          lightEmergency = true;
          digitalWrite(buzzPin,HIGH);
          Wire.write((byte)4);
        }
        else{
          Wire.write((byte)5);
        }
      }
      else if ((k - light) > lightDropThreshold && c > 0){
        lightEmergency = true;
        Wire.write((byte)6);
      }
    }
        
    Wire.endTransmission();   
    c++;
  }
}

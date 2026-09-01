#include <Wire.h>
#include <Servo.h> 

#define adrs 9
int temp, a = 0, g, t, l, s = 0; 
int prev_l = 255; 

Servo myServo;
void setup() {
  Wire.begin();
  pinMode(7, OUTPUT);
  Serial.begin(9600);
  myServo.attach(3); 
  myServo.write(0);  
  Serial.println("Started");
  delay(500);
}

void loop() {
  delay(50);
  
  
  // reading the sensors
  g = analogRead(A0);
  t = map(analogRead(A2),  20, 358, 0, 255);
  temp = map(t, 0, 255, -40, 125);
  l = map(analogRead(A1), 969,  49, 0, 255);
  //
  
  
  
  // warning conditions
  if ((g >= 180) && (temp <= 45) && (l >= 20)){
    s = 1;
    a = 1;
  }
  else if ((g < 180) && (temp > 45) && (l >= 20)){
    s = 2; 
    a = 1;
  }
  else if ((g < 180) && (temp <= 45) && ((l < 20) || ((prev_l - l) > 50))){
    s = 3;
    a = 1;
  }
  else if ((g < 180) && (temp <= 45) && (l >= 20)){
    a = 0;
  }
  else {
    s = 4;
    a = 1;
  }
  //
  
  
  
  // servo logic
  if (temp > 45) { 
    myServo.write(180);
  } else {
    myServo.write(0);
  }
  //
  
  
  //piezo
  if (s == 4){
    tone(7, 1000);
  }
  else{
    noTone(7);
  }
  //
  
  
  // sending data
  Wire.beginTransmission(adrs); 
  Wire.write(g);
  Wire.write(t);
  Wire.write(l);
  Wire.write(s);
  Wire.write(a);
  Serial.println(g);
  Serial.println(temp);
  Serial.println(l);
  Serial.println(s);
  Serial.println(a);
  Serial.println();
  Wire.endTransmission();  
  //
  
  
  
  prev_l = l; 
  delay(500);
}

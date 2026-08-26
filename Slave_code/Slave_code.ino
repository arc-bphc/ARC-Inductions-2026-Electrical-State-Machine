//https://www.tinkercad.com/things/8cChDPvVwJH-glorious-juttuli/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard%2Fdesigns%2Fall
#include <SERVO.h>
#include <Wire.h>
#define SLAVE_ADDR 9;
#define ANSWERSIZE  1;
int servopin=10;, servopos=0;
Servo myservo;
void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  myservo.attach(servopin);
  Wire.begin(SLAVE_ADDR);
  Wire.onRequest(requestEvent);
  Wire.onReceive(receiveEvent);
}

void loop() {
  // put your main code here, to run repeatedly:
}

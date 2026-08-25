#include <Servo.h>

Servo servo;

void setup()
{
  servo.attach(3);
  Serial.begin(9600);
  pinMode(LED_BUILTIN, OUTPUT);
  delay(500);
}

void loop()
{
  if (Serial.available() > 0){
  int b = Serial.parseInt();
    if (b == 1){
    servo.write(180);
    }
    if (b == 2){
    servo.write(0);}
  }
  int t = ((analogRead(A1) * (5.0 / 1023.0)) - 0.5) * 100.0;
  int l = analogRead(A0);
  int g = analogRead(A2);
  Serial.print(g);
  Serial.println();
  delay(100);
  Serial.print(l);
  Serial.println();
  delay(100);
  Serial.print(t);
  Serial.println();
  delay(100);
  delay(500);
}

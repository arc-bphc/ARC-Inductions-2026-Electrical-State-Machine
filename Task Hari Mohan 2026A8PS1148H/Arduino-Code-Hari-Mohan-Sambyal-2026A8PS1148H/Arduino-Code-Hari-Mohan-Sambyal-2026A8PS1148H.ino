//defining connections
const int light_sensor = A3;
const int piezo_pin = 13;
const int gas_sensor = A2;
const int tmp_sensor = A1;
const int servo_pin = 11;
// A4 A5 to i2c lcd and slave arduino 

//temprature variables-----------------------------------------------------------------------------------------
int raw_tmp_read;
float milivolts;
float deg_c;
const float aref_voltage =1.1;

//light sensor variables---------------------------------------------------------------------------------------
int previous_light_read = 0;
int light_change;
bool sudden_light_change;
const int light_read_delay = 1000; // in mili seconds
long last_light_update = 0;

//defining states-----------------------------------------------------------------------------------------
enum state_name  {  //enum labels in number 0 to 1 the values stored in custom data type state_name 
  standby,
  active_monitor,
  gas_alert,
  blackout,
  multi_fault,
  temp_emergency
};
state_name current_state; //defined variable current state of data type state_name

//defining button press(as defined in slave using enum)-------------------------------------------------------------------------------
int remote_input; //var to store incoming input from wire.read
int restart = 1;
int exit_standby = 2;

//----------------------------------------------------------------------------------------
#include<Servo.h>
#include<Wire.h>                  //library for i2c communication
#include<LiquidCrystal_I2C.h>     //library to control i2c lcd

LiquidCrystal_I2C lcd(0x27,16,2); //set address as 0x27, create object called lcd,
Servo ventservo;                  //creating object for our servo motor (directional)


//-----------------------------------------------------------------------------------------------------------------------------
void setup() {

Wire.begin();                 //i2c comm start for master 
pinMode(piezo_pin,OUTPUT);    //declare pin modes
ventservo.attach(11);         //declare servo pin 
lcd.init();                   // setup i2c lcd 
lcd.backlight();

current_state = standby;     //set once at power up

}
//------------------------------------------------------------------------------------------------------------------------------

void loop() {

  Wire.requestFrom(8,1);          //read 1 bytes from slave with address 8
  remote_input = Wire.read();     //now we read input only once in start of every loop & store it in remote_input

  //Read temp and convert to deg_c
  analogReference(INTERNAL);
  raw_tmp_read = analogRead(tmp_sensor);
  milivolts = raw_tmp_read*aref_voltage/1023;
  deg_c = (milivolts -500)/10;
  analogReference(DEFAULT);
  //---------------------------------------------------------------------------------------
  //read gas sensor raw and map 0 to 1023 to 0 to 250
  int gas_read = analogRead(gas_sensor); 
  int mock_gas_read = map(gas_read,0,1023,0,250); 
  //---------------------------------------------------------------------------------------
  //read light sensor 
  int current_light_read = analogRead(light_sensor);
  
  //detecting sudden light change over 1 second
  if (current_light_read - previous_light_read >=0){
    light_change = current_light_read - previous_light_read ;
  }
  else{
    light_change = -1 * (current_light_read - previous_light_read);
  }
  if (light_change > 500){   //if drop of 500 measured in light sensor output over 1 second
  sudden_light_change = true;
  }
  else {
    sudden_light_change = false;
  }
  if(millis()-last_light_update > light_read_delay){  //only updates previous light reading to be compared for change if 1 second has passed
    previous_light_read = current_light_read;
    last_light_update = millis();
  }
  //---------------------------------------------------------------------------------------
  // setting the current state of the machine
  //heirarchy standby > tempemergency > multi fault > only gas / only blackout

  if (current_state != standby && deg_c > 45) { 
      current_state = temp_emergency;
  }
  // only check for other state if not in temperature emergency
  if(current_state != temp_emergency){ 
    if (current_state == gas_alert && gas_read>130                       //gas alert not be fixed till gas falls below 130 
     or current_state == multi_fault && gas_read>130                     //can't overwrite multifault/standby/temp emergency or blackout if active
     or current_state == active_monitor && gas_read>180){  
      current_state = gas_alert;                                         
  }
    if (current_state == active_monitor && sudden_light_change == true){   //can't overwrite multifault/standby/temp emergency or gas alert if active
      current_state = blackout;
    }

    if (gas_read > 180 && sudden_light_change == true && current_state != standby){     //overwrites only gas/ only blackout case
      current_state = multi_fault;                  
    }

  }


  switch(current_state){
    case standby:
    lcd.setCursor(0,0);
    lcd.print("AWAITING RITUAL");
    lcd.setCursor(0,1);
    lcd.print("PRESS RED BUTTON");
    //checking the button input 
    if (remote_input == exit_standby){
      lcd.clear();
      current_state = active_monitor;
      break;
    }
    break;

    case temp_emergency:
    lcd.setCursor(0,0);
    lcd.print("COOKED");
    lcd.setCursor(0,1);
    lcd.print("PRESS 0 TO RESET");
    ventservo.write(180); //turns servo to 180 degrees
    if (remote_input == restart){
      lcd.clear();
      current_state = standby;
    }
    break;

    case multi_fault:
    lcd.setCursor(0,0);
    lcd.print("MULTIPLE PROBLEMS");
    lcd.setCursor(0,1);
    lcd.print("DETECTED");
    digitalWrite(piezo_pin,HIGH);
    break;

    case gas_alert :
    lcd.setCursor(0,0);
    lcd.print("TOXIC PURGE");
    break;

    case blackout :
    lcd.setCursor(0,0);
    lcd.print("NOCTIS PROTOCOL");
    break;

    default : //active monitor 
    switch(remote_input){
      case 3:
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Toxic Gas Units");
      lcd.setCursor(0,1);
      lcd.print(mock_gas_read);
      break;
      case 4:
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Light Lumen");
      lcd.setCursor(0,1);
      lcd.print(current_light_read);
      break;
      case 5:
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Temperature in C");
      lcd.setCursor(0,1);
      lcd.print(deg_c);
      break;
      
      default:
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Toxic Gas Units");
      lcd.setCursor(0,1);
      lcd.print(mock_gas_read);
      break;


    }
    }
  }
  if(current_state != multi_fault){
    digitalWrite(piezo_pin,LOW);
  }
}



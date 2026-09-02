//!!!!!!!!!!!!!!!!!CHANGE ADDRESS IN TINKERCAD !!!!!!!!
//!!!!!!!!!!!!!!!!! change to PCF8574based i2c  in tinkercad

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
const int light_read_delay = 100; // in mili seconds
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
int current_display =3; //as slave sends 1 ping of the button press then insta resets to 0, we will use this in display toggle in active monitor 

//----------------------------------------------------------------------------------------
#include<Servo.h>
#include<Wire.h>                  //library for i2c communication
#include<LiquidCrystal_I2C.h>     //library to control i2c lcd

LiquidCrystal_I2C lcd(0x20,16,2); //set address as 0x27, create object called lcd, 
Servo ventservo;                  //creating object for our servo motor (directional)


//-----------------------------------------------------------------------------------------------------------------------------
void setup() {

Wire.begin();                 //i2c comm start for master 
pinMode(piezo_pin,OUTPUT);    //declare pin modes
ventservo.attach(11);         //declare servo pin 
lcd.init();                   // setup i2c lcd 
lcd.backlight();
Serial.begin(9600);

current_state = standby;     //set once at power up

}
//------------------------------------------------------------------------------------------------------------------------------

void loop() {

  Wire.requestFrom(8,1);          //read 1 bytes from slave with address 8
  remote_input = Wire.read();     //now we read input only once in start of every loop & store it in remote_input


  //Read temp and convert to deg_c
  analogReference(INTERNAL);
  analogRead(tmp_sensor); //dummy read 
  raw_tmp_read = analogRead(tmp_sensor);
  milivolts = (raw_tmp_read*aref_voltage/1023)*1000;
  deg_c = (milivolts -500)/10;
  analogReference(DEFAULT);

  //dummy read to account for reference voltage switch time
  analogRead(gas_sensor);
  analogRead(light_sensor);
  //---------------------------------------------------------------------------------------
  //read gas sensor raw and map 0 to 1023 to 0 to 1000
  int gas_read = analogRead(gas_sensor); 
  int mock_gas_read = map(gas_read,0,1023,0,1000); 
  //---------------------------------------------------------------------------------------
  //read light sensor 
  int current_light_read = analogRead(light_sensor);
  
  //detecting sudden light change over 1 second
  light_change = previous_light_read - current_light_read; 
  if (light_change > 100){   //if drop of 100 measured in light sensor output over 1 second (for 220 ohm, ldr measures 1 to 306)
  sudden_light_change = true;
  }
  if (current_light_read > 180) {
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
  if(current_state != temp_emergency && current_state != standby){ 
    if (current_state == gas_alert && gas_read>130                       //gas alert not be fixed till gas falls below 130                      
     or current_state == active_monitor && gas_read>180){                //can't overwrite multifault/standby/temp emergency or blackout if active
      current_state = gas_alert;                                         
  }
    if (current_state == active_monitor && sudden_light_change == true){   //can't overwrite multifault/standby/temp emergency or gas alert if active
      current_state = blackout;
    }

    if (mock_gas_read > 180 && sudden_light_change == true && current_state != standby){     //overwrites only gas/ only blackout case
      current_state = multi_fault;                  
    }
    if (current_state==multi_fault && gas_read <130 && sudden_light_change ==true){ //gas fixed blackout remains
      current_state = blackout;
    }
    if (current_state==multi_fault && gas_read >130 && sudden_light_change == false){ //light fixed gas remains
      current_state = gas_alert;
    }
    if (current_state==multi_fault && gas_read <130 && sudden_light_change == false){  //both fixed
      current_state = active_monitor;
    }


    // to exit gas and blackout 
    if (current_state == gas_alert && gas_read < 130) {
      current_state = active_monitor;
      }
    if (current_state == blackout && sudden_light_change == false) { 
      current_state = active_monitor;
      }

  }


  switch(current_state){
    case standby:
    ventservo.write(0);
    lcd.setCursor(0,0);
    lcd.print("AWAITING RITUAL ");
    lcd.setCursor(0,1);
    lcd.print("PRESS RED BUTTON");
    //checking the button input 
    if (remote_input == exit_standby){
      current_state = active_monitor;
      break;
    }
    break;

    case temp_emergency:
    lcd.setCursor(0,0);
    lcd.print("COOKED          ");
    lcd.setCursor(0,1);
    lcd.print("PRESS 0 TO RESET");
    ventservo.write(180); //turns servo to 180 degrees
    if (remote_input == restart){
      current_state = standby;
    }
    break;

    case multi_fault:
    lcd.setCursor(0,0);
    lcd.print("MULTIPLE PROBLEMS");
    lcd.setCursor(0,1);
    lcd.print("DETECTED        ");
    digitalWrite(piezo_pin,HIGH);
    break;

    case gas_alert :
    lcd.setCursor(0,0);
    lcd.print("TOXIC PURGE     ");
    lcd.setCursor(0,1);
    lcd.print("                ");
    Serial.println(mock_gas_read);
    break;

    case blackout :
    lcd.setCursor(0,0);
    lcd.print("NOCTIS PROTOCOL ");
    lcd.setCursor(0,1);
    lcd.print("                ");

    break;

    default : //active monitor 
    if (remote_input == 3 || remote_input ==4 ||remote_input == 5 ){
      current_display =remote_input;      //fixes problem where slave gives 3,4 or 5 then immediately gives back 0 due to its coding
    }
    switch(current_display){
      case 3:
      lcd.setCursor(0,0);
      lcd.print("Toxic Gas Units ");
      lcd.setCursor(0,1);
      lcd.print("                "); //spaces to clear old numbers/ text
      lcd.setCursor(0,1);
      lcd.print(mock_gas_read);
      break;
      case 4:
      lcd.setCursor(0,0);
      lcd.print("Light Lumen     ");
      lcd.setCursor(0,1);
      lcd.print("                ");
      lcd.setCursor(0,1);
      lcd.print(current_light_read);
      break;
      case 5:
      lcd.setCursor(0,0);
      lcd.print("Temperature in C");
      lcd.setCursor(0,1);
      lcd.print("                ");
      lcd.setCursor(0,1);
      lcd.print(deg_c);
      break;

      default:
      lcd.setCursor(0,0);
      lcd.print("Toxic Gas Units ");
      lcd.setCursor(0,1);
      lcd.print("                  ");
      lcd.setCursor(0,1);
      lcd.print(mock_gas_read);
      break;

    }
    }
  
  if(current_state != multi_fault){
    digitalWrite(piezo_pin,LOW);
  }
}

/*FIXES
1. Fixed logic bug in delayed measure of sudden light drop
if light suddenly increases by amount greater than 500, blackout is still triggered
set difference previous - current > 500, that way previous must be greater than 500 ensure the light change is a drop not an increase*

2. due to coding of slave, it gives the button pressed then immediately gives 0 to the master (empty enum of slave), this will cause 
switch case under the default active monitor state which is used to toggle between sensor readings on screen to always display
gas sensor reading (default)
added another variable current_display which immediately stores value of remote_input if 3,4,5 is gives

3. added two if statements to exit gas and blackout state to active monitor if conditions go back to normal

4. switching from 1.1 volt refrence voltage to default reference voltage takes some time and this switch time can mess up gas and light readings
so we add a dummy analog read to read this value and not store it. 1 dummy read after switcing to default 1 dummy read after switching to internal


5. in tinker cad MCP23008 based i2c doesnt work,PCF8574based i2c works, need to change address to 0x27by selecting i2c screen and drop down menu
code uses #include <LiquidCrystal_I2C.h>. This specific library was written exclusively to talk to PCF8574 chips.


6. stuck in toxic purge, gas sensor only reading 250 , sensore wiring was incorrect resistor to be placed on a1 and output from a2
7. nortis porotcol not working sensor measure between 6 and 679, 500 is very large gap, shorten it to 100 change resistor value to 220 ohm, varies bw 1 and 300
8. changes time to register compare 2 light reading to 100 ms as 1 sec was too long to identify sudden light changes
9. nortis protocol doesnt hold for long, changed such that nortis protocal doesnt change until light rises above 180
10. cant go from multiple problem detected to nortis, added 3 new rules while assigning current_state to exit the multi_fault state effectively 
11. missed multiplication by 1000 in milivolts, so temp shows in negative
12. servo not turning; connect negative terminal of voltage generator to common ground
also servo was glitching, resetting arduino initially when connected to it 5 volt supply 



joing gnd of slave arduino and gnd of master arduino and gnd of i2c screen to a common ground rain on breadboard.
*/


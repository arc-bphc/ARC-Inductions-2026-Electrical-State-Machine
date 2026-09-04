//MASTER CODE 

//NOTE : change address of i2c LCD to 0x20  && change screen type to PCF857s4, | LiquidCrystali2c doesnt work with MCP230008

//NOTE 
/* IR Remote buttons mapped as following 
- Red Power Button > press to exit standby state 
- 0 button > Reset after Cooked state 
- Fast Forward Button > Toggle between gas/light/temprature readings
*/

//defining connections
const int light_sensor = A3;
const int piezo_pin = 13;
const int gas_sensor = A2;
const int tmp_sensor = A1;
const int servo_pin = 11;
// A4 A5 to i2c lcd and slave arduino (both parallely connected)

//temprature variables-----------------------------------------------------------------------------------------------------------------
int raw_tmp_read;
float milivolts;
float deg_c;
const float aref_voltage =1.1;

//light sensor variables----------------------------------------------------------------------------------------------------------------
int previous_light_read = 0;
int light_change;
bool sudden_light_change;
const int light_read_delay = 100; // in mili seconds
long last_light_update = 0;

//defining states-----------------------------------------------------------------------------------------------------------------------
enum state_name  {  //enum labels in number 0 to 1 the values stored in custom data type state_name 
  standby,
  active_monitor,
  gas_alert,
  blackout,
  multi_fault,
  temp_emergency
};

state_name current_state;   //defined variable current state of data type state_name

//defining button press(as defined in slave using enum)--------------------------------------------------------------------------------
int remote_input;       //var to store incoming input from wire.read
int restart = 1;
int exit_standby = 2;
int current_display =3; //as slave sends 1 ping of the button press then insta resets to 0, we will use this in display toggle in active monitor 

//----------------------------------------------------------------------------------------
#include<Servo.h>
#include<Wire.h>                  //library for i2c communication
#include<LiquidCrystal_I2C.h>     //library to control i2c lcd

LiquidCrystal_I2C lcd(0x20,16,2); //set address as 0x20, create object called lcd, 
Servo ventservo;                  //creating object for our servo motor (directional)

//-----------------------------------------------------------------------------------------------------------------------------
void setup() {

Wire.begin();                 //i2c comm start for master 
pinMode(piezo_pin,OUTPUT);    //declare pin modes
ventservo.write(0);
ventservo.attach(11);         //declare servo pin 
lcd.init();                   // setup i2c lcd 
lcd.backlight();              // start lcd backlight

current_state = standby;      //set state to standby once at power up

}
//------------------------------------------------------------------------------------------------------------------------------

void loop() {

  Wire.requestFrom(8,1);          //read 1 bytes from slave with address 8(slave arduino)
  remote_input = Wire.read();     //now we read input only once in start of every loop & store it in remote_input


  //Read temp and convert to deg_c
  analogReference(INTERNAL);                           //sets refrence voltage to around 0 to 1.1V, maps 0-1023 values to this
  analogRead(tmp_sensor);                              //dummy reading, as switching refrence voltage takes a few microseconds and it can give jumbled reading 
  raw_tmp_read = analogRead(tmp_sensor);               //store actual reading 
  milivolts = (raw_tmp_read*aref_voltage/1023)*1000;   //convert digital values from adc back to analog voltage
  deg_c = (milivolts -500)/10;                         // use formula dervived from spec sheet of tmp36 to convert voltage to celcius
  analogReference(DEFAULT);                            //set refrence voltage back to default for other components 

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
  
  //method to detect sudden light change over 1 second
  light_change = previous_light_read - current_light_read; 
  if (light_change > 100){                      //if drop of greater than 100 measured in light sensor over 1 second (for 220 ohm, ldr measures 1 to 306)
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
  //code to set the state of the machine, based on sensor input and state heirarchy
  //heirarchy standby > temp_emergency > multi fault > only gas / only blackout

  if (current_state != standby && deg_c > 45) {   
      current_state = temp_emergency;
  }
  //only check for other state if system is not in temperature emergency
  if(current_state != temp_emergency && current_state != standby){ 

    //GAS ALERT 
    if (current_state == gas_alert && gas_read>130                       //gas alert not be fixed till gas falls below 130                      
     or current_state == active_monitor && gas_read>180){                //can't overwrite multifault/standby/temp emergency or blackout if active
      current_state = gas_alert;   
    }

    if (current_state == gas_alert && gas_read < 130) {                  //exit statement for gas alert 
      current_state = active_monitor;                                      
    }

    // BLACKOUT 
    if (current_state == active_monitor && sudden_light_change == true){   //can't overwrite multifault/standby/temp emergency or gas alert if active
      current_state = blackout;
    }
    if (current_state == blackout && sudden_light_change == false) {      //exit statement for blackout 
      current_state = active_monitor;
    }

    //MULTIFAULT STATE

    if (mock_gas_read > 180 && sudden_light_change == true && current_state != standby){     //overwrites only gas/ only blackout case, as code written after them
      current_state = multi_fault;                  
    }
    if (current_state==multi_fault && gas_read <130 && sudden_light_change ==true){  //in multifault, gas fixed blackout remains
      current_state = blackout;
    }
    if (current_state==multi_fault && gas_read >130 && sudden_light_change == false){ //in multifault, light fixed gas remains
      current_state = gas_alert;
    }
    if (current_state==multi_fault && gas_read <130 && sudden_light_change == false){ //both fixed, exit statement for multifault
      current_state = active_monitor;
    }
  }



//Now that our system state is defined, we execute the code relevant for that statement, using switch case 

  switch(current_state){
    case standby:
    ventservo.write(0);               //reset servo to 0 degree, when system restarts from cooked state 
    lcd.setCursor(0,0);               //print to screen
    lcd.print("AWAITING RITUAL ");
    lcd.setCursor(0,1);
    lcd.print("PRESS RED BUTTON");
    //checking the button input 
    if (remote_input == exit_standby){   //check for power button press from IR remote
      current_state = active_monitor;
      break;
    }
    break;

    case temp_emergency:
    lcd.setCursor(0,0);                 //print text to screen
    lcd.print("COOKED          ");
    lcd.setCursor(0,1);
    lcd.print("PRESS 0 TO RESET");
    ventservo.write(180);               //turns servo to 180 degrees
    if (remote_input == restart){       //check 0 button press from IR remote 
      current_state = standby;
    }
    break;

    case multi_fault:
    lcd.setCursor(0,0);                 //print to screen 
    lcd.print("MULTIPLE PROBLEMS");
    lcd.setCursor(0,1);
    lcd.print("DETECTED        ");
    tone(piezo_pin,1000,250);      //make the buzzer buzz
    break;

    case gas_alert :
    lcd.setCursor(0,0);                 //print to screen 
    lcd.print("TOXIC PURGE     ");
    lcd.setCursor(0,1);
    lcd.print("                ");
    break;

    case blackout :
    lcd.setCursor(0,0);                //print to screen
    lcd.print("NOCTIS PROTOCOL ");
    lcd.setCursor(0,1);
    lcd.print("                ");

    break;

    default : //active monitor 
    if (remote_input == 3 || remote_input ==4 ||remote_input == 5 ){   //reads IR remote for fast forward button press to toggle display
      current_display =remote_input;      //store remote input in a variable, set to 3 initially 
    }                                     //fixes problem where slave gives 3,4 or 5 then immediately gives back 0, # see slave code for reason
    switch(current_display){
      case 3:                     //gas reading displayed
      lcd.setCursor(0,0);
      lcd.print("Toxic Gas Units ");
      lcd.setCursor(0,1);
      lcd.print("                "); //spaces to clear old numbers/ text
      lcd.setCursor(0,1);
      lcd.print(mock_gas_read);
      break;
      case 4:                     //light reading displayed
      lcd.setCursor(0,0);
      lcd.print("Light Lumen     ");
      lcd.setCursor(0,1);
      lcd.print("                ");
      lcd.setCursor(0,1);
      lcd.print(current_light_read);
      break;
      case 5:                      // temprature reading displayed
      lcd.setCursor(0,0);         
      lcd.print("Temperature in C");
      lcd.setCursor(0,1);
      lcd.print("                ");
      lcd.setCursor(0,1);
      lcd.print(deg_c);
      break;

      default:                   //gas reading displayed by default 
      lcd.setCursor(0,0);
      lcd.print("Toxic Gas Units ");
      lcd.setCursor(0,1);
      lcd.print("                  ");
      lcd.setCursor(0,1);
      lcd.print(mock_gas_read);
      break;

    }
    }
  
}


/*FIXES
1. Fixed logic bug in delayed measure of sudden light drop
if light suddenly increases by amount greater than 500 (should activate on decrease only), blackout is still triggered
set difference previous - current > 500, that way previous must be greater than 500 ensure the light change is a drop not an increase*

2. nortis porotcol not working : sensor measure between 6 and 679, 500 is very large gap, shorten it to 100 change resistor value to 220 ohm, varies bw 1 and 300

3. changes time to register compare 2 light reading to 100 ms as 1 sec was too long to identify sudden light changes

4. nortis protocol doesnt hold for long, changed such that nortis protocal doesnt change until light rises above 180

5. cant go from multiple problem detected to nortis, added 3 new rules while assigning current_state part of code to exit the multi_fault state effectively 

6. added two if statements to exit gas and blackout state to active monitor if conditions go back to normal

7. code of function called by slave when master requests IR remote input gives the button pressed then immediately gives 0 to the master (empty enum defined in slave code), 
this will cause switch case under the default active monitor state which is used to toggle between sensor readings on screen to always display
gas sensor reading (default), added another variable current_display which immediately stores value of remote_input if 3,4,5 is given and replaced it in switch case comparison. 

8. switching from 1.1 volt refrence voltage to default reference voltage takes some time and this switch time can mess up gas and light readings
so we add a dummy analog read to read this value and not store it. 1 dummy read after switcing to default 1 dummy read after switching to internal


9. in tinker cad MCP23008 based i2c doesnt work with LiquidCrystali2c library, PCF8574based i2c works.
also need to change address i2c lcd address to 0x27 [or whatever is address is used in code] by selecting i2c screen and drop down menu
code uses #include <LiquidCrystal_I2C.h>. This specific library was written exclusively to talk to PCF8574 chips.

10.stuck in toxic purge, gas sensor only reading 250 , sensore wiring was incorrect resistor to be placed on a1 and output from a2

11. added missed multiplication by 1000 in milivolts, which was causing temp to shows in negative, cooked was never triggered

12. servo not turning; connect negative terminal of voltage generator powering servo to common ground
also servo was glitching, resetting arduino initially when connected to it 5 volt supply : added external voltage supply of 5V

13. replace digitalWrite() with tone() to make piezo buzzing cleaner, tone time set to 250 ms to automatically turns off when the state is exited at and tone
function doesnt reprompt the buzzer to make sound again 

14. joing gnd of slave arduino and gnd of master arduino and gnd of i2c screen to a common ground rain on breadboard.

15. ventservo.write(0); added to the setup, tell servo to stay at 0 deg at startup and avoids it from spinning to 90 degree tehn back to 0 at startup
*/


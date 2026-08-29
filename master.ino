// 'p' - powerbutton
// 't' - 1 - toggle between the what to select

/**
  - Bhaiya pls tell me how to implement the i2c display making slave as master pls :) (any resources pls ;-;)

  I2C Communication: 
  - I have not implemented a command system over i2c communication (basicly cheesed it, 
    would implement cmd system in actual system if i were to make it)
  - used i2c only to send text to display on screen 
  - when master request input from slave it returns previously pressed button

  State Machine:
  - Self explanatory nothing special just switch and if statements
  - Took liberty to add temperature display to the toggle

  Extra Shit
  - there was no need for ir command blocking or lcd telementry blocking logic required 
    but added it because problem statement asked for it
*/

#include <Wire.h>
#include <Servo.h>

const int buzz_pin = 6;
const int photo_pin = A0;
const int temp_pin = A1;
const int servo_pin = 9;
const int gas_pin = A2;

Servo vent_servo;

int light_value = 1000;
int gas_value = 0;
float temp_celsius = 0.0;

int light_threshold = 900;
int gas_threshold = 180;
float temp_threshold = 45.0;

const long buzz_freq = 1000;

enum State {
  STANDBY,
  ACTIVE_MONITORING,
  GAS_ALERT,
  BLACKOUT_ALERT,
  TEMPERATURE_EMERGENCY,
  MULTI_FAULT
};

State current_state = STANDBY;
State prev_state = ACTIVE_MONITORING;

enum DispState {
  GAS_DISP,
  LIGHT_DISP,
  TEMP_DISP
};

DispState curr_disp = GAS_DISP;

bool poll_sensors = false;
bool lcd_telem = true; // not req but for question
bool allow_ir_cmds = true; // not req but for question
bool run_warning_sound = false;

void setup()
{
  Wire.begin();
  vent_servo.attach(servo_pin);
  Serial.begin(9600);
}

void loop()
{
  if(poll_sensors) {
    get_light_data();
    get_temp_data();
    get_gas_data();
  }
  
  handle_ir_input();  

  set_state();
  handle_state(); // state handling
  
  handle_buzzer();

  prev_state = current_state;
  delay(100);
}
void set_state() {
  if (current_state != STANDBY) {
    if (temp_celsius > temp_threshold) {
  	  current_state = TEMPERATURE_EMERGENCY;
      
      // Lil jugad going away from principles
      vent_servo.write(180);
      write_screen("COOKED");
    } else if(light_value < light_threshold && gas_value > gas_threshold) {
      current_state = MULTI_FAULT;
    } else if(light_value < light_threshold) {
      current_state = BLACKOUT_ALERT;
    } else if (gas_value > gas_threshold) {
      current_state = GAS_ALERT;
    } else if (current_state != TEMPERATURE_EMERGENCY) {
      current_state = ACTIVE_MONITORING;
    }
  }
}

void handle_state(){
  poll_sensors = true;
  lcd_telem = true;
  allow_ir_cmds = true;
  run_warning_sound = false;
  
  if (current_state == TEMPERATURE_EMERGENCY) return;
  
  if(current_state == STANDBY) {
    write_screen("STANDBY");
    poll_sensors = false;
  } else if (current_state == ACTIVE_MONITORING ){
      String text_disp = "";
      switch(curr_disp){
        case GAS_DISP:
          text_disp = "Air Purity: " + String(gas_value);
        break;
        case LIGHT_DISP:
          text_disp = "Light Level: " + String(light_value);
        break;
        case TEMP_DISP:
          text_disp = "Temperature:    " + String(temp_celsius) + ((char)0xB0) + "C";
        break;
    }
    write_screen(text_disp.c_str());
    
  } else if (current_state == GAS_ALERT) {
    write_screen("TOXIC PURGE");
    lcd_telem = false;
  } else if (current_state == BLACKOUT_ALERT) {
    allow_ir_cmds = false;
    if (current_state != prev_state){ // So that it doesn't spam serial monitor
      Serial.println("NOCTIS PROTOCOL ACTIVATE!");
      Serial.print("Light Level: ");
      Serial.println(light_value);
      write_screen("NOCTIS PROTOCOL");
    }
  } else if (current_state == MULTI_FAULT){
    write_screen("MULTIPLE PROBLEMDETECTED");
    run_warning_sound = true;
  }
}
void handle_ir_input() {
  if(!allow_ir_cmds) return;
  
  Wire.requestFrom(9,1);
  if(Wire.available()){
    char c = Wire.read();

    if (c == 'p'){
      if (current_state == STANDBY) {
        current_state = ACTIVE_MONITORING;
      } else if(current_state == TEMPERATURE_EMERGENCY) {
        vent_servo.write(0);
        current_state = STANDBY;
      }
    } else if(c == 't'){
      switch(curr_disp){
        case GAS_DISP:
          curr_disp = LIGHT_DISP;
        break;
        case LIGHT_DISP:
          curr_disp = TEMP_DISP;
        break;
        case TEMP_DISP:
          curr_disp = GAS_DISP;
        break;
      }
    }
  }
}

// Sends i2c command to the slave to write to screen
void write_screen(const char *msg) {
  if(!lcd_telem) return;
  Wire.beginTransmission(9);
  Wire.write(msg);
  Wire.endTransmission();
}

void get_light_data() {
  light_value = analogRead(photo_pin);
}

void get_temp_data(){
  int sensor_value = analogRead(temp_pin);
  float voltage = sensor_value * (5.0/1023.0);
  temp_celsius = (voltage - 0.5) * 100.0;
}

void get_gas_data() {
  gas_value = analogRead(gas_pin);
}

void handle_buzzer() {
  // Had Implemented a pulsating buzzer but tinkercad fking with it so left it be
  if (run_warning_sound) {
    tone(buzz_pin, 1000);
  } else {
    noTone(buzz_pin); // this can be optmized but lazy
  }
}
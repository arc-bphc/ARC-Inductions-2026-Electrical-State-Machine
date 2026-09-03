#include <Wire.h>
#include <IRremote.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27,16,2);

int val1 = 20, val2 = 234, val3 = 0; //What actually accepts the Transmission values
//Assigned Initial Values to minimise risk of errors on startup.

int temp,light = 234,gas;    //Senses

int state;   // States inside the switch-case.

void request() {
  Wire.write(state);
}

void receive(int howMany) {
  while (Wire.available() >= 3) {
    val1 = Wire.read();
    val2 = Wire.read();
    val3 = Wire.read();
  }
  delay(10);
}

void setup() 
{
  Wire.begin(0x08); //Slave Address
  Wire.onReceive(receive);
  Wire.onRequest(request);

  lcd.init();
  lcd.backlight();

  IrReceiver.begin(11); //IR Sensor Port
}

bool heat = false; //Boolean attributed to Temperature reading.
int on = 0; //Power Button
int gt = 0;  //Toggle between Gas Purity display and Temperature display.
void infra() { //Checks for IR Input
  int button = -1;
  if (IrReceiver.decode()) {
  	button = IrReceiver.decodedIRData.command;
    if (button == 0) {
      on += 1;
    } else if (button == 5) {
      heat=false;  //Temperature Reset.
    } else if (button == 8 || button == 10) {
      gt += 1;
    }
    IrReceiver.resume();
  }
}


bool smoke = false;  // For state 2.
bool noctis = false; // For state 3.
int delta;           // also for state 3.
int dim_lvl; //Only used in the below function. But need to declare as global.

int stateFinder() 
{ 
  delta = val2 - light; //Latest minus old value (Used in Detecting State 3)
  temp = val1;
  light = val2;  //Now assigning properly
  gas = val3;
  delay(10);

  if (temp>45) {
    heat = true;
  } //Deactivation takes place in IR function infra()

  if (gas>180) {        //Smoke Triggered
    smoke = true;
  } else if (gas<130) { //Smoke warning goes away
    smoke = false;
  }

  if (delta<=-100) { //Noctis triggered if you reduce the light reading sharply in just 1 second.
    noctis = true;
    dim_lvl = light;
  } else if (light - dim_lvl >= 50) { //Checking if light has been restored by atleast 50 since noctis was triggered.
    noctis = false;
  }

  if (heat==true) {
    return 4;
  } else if (on%2==0) {
    return 0;
  } else if (smoke==false && temp<=45 && noctis==false) {
    return 1;
  } else if (smoke==true && noctis==true) {
    return 5;
  } else if (smoke==true) {
    return 2;
  } else if (noctis==true) {
    return 3;
  }
  delay(10);
}


void loop() 
{	
  state = stateFinder();
  switch (state) {
    case 0: //Turned off
      lcd.clear();
      lcd.print("AWAITING RITUAL");
      break;
    case 1: //Active Monitoring
      if (gt%2==0) {
        lcd.clear();
        lcd.print("Light Level");
        lcd.setCursor(0,1);
        lcd.print(light);
      } else {
        lcd.clear();
        lcd.print("Gas Purity %");
        lcd.setCursor(0,1);
        lcd.print((1-((gas-85.0)/280))*100.0); //Percentage Printing. (180 is around 66% purity)
      }
      break;
    case 2: //Gas Alert
      lcd.clear();
      lcd.print("TOXIC PURGE");
      break;
    case 3: //Blackout Alert
      lcd.clear();
      lcd.print("NOCTIS PROTOCOL");
      break;
    case 4: //Temperature Emergency
      lcd.clear();
      lcd.print("COOKED");
      break;
    case 5: // Multi-Fault
      lcd.clear();
      lcd.print("MULTIPLE PROBLEMS");
      lcd.setCursor(0,1);
      lcd.print("DETECTED");
      break;
  }

  infra();
  delay(990);
}

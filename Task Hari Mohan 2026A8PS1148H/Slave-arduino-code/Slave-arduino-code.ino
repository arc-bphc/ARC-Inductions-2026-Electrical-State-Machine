//IR remote button mapping ------------------------------------------
enum ir_command {
  empty, //0
  restart,//1
  exit_standby,//2
  show_gas,//3
  show_light,//4
  show_tmp //5
};
ir_command current_cmd;

//toggle for the fast forward button 
ir_command last_toggle = show_gas;

//-----------------------------------------------------------
#include<IRremote.hpp>     
const int ir_input = 10;                       //setup IR sensor & remote
#include<Wire.h>                               //library for i2c communication

//define function declared as event in setup
void sendIRcmd(){         
  Wire.write(current_cmd);
  current_cmd = empty;       //when this function is called by master to read, it will give value and reset current_cmd to 0 for noting next button press
}

void setup() {
  Wire.begin(8);
  Wire.onRequest(sendIRcmd);
  Serial.begin(9600);
  IrReceiver.begin(ir_input);
}

void loop() {
  // reading from IR 
  if(IrReceiver.decode()) { //decode checks if a packet came in and decodes it
  int raw_ir_cmd = IrReceiver.decodedIRData.command; // prints the decoded command from the button pressed 
  IrReceiver.resume(); // compulsory else reciever stays locked in the given button command !!! could be used 

  switch (raw_ir_cmd){  //switch case must be inside if, else it keeps reading the same button code written in raw_ir_cmd over & over again

    case 0x0C: //0 button pressed
    current_cmd = restart; // sending this via i2c, master will read integer command of 0 
    break;

    case 0x00: //red power button 
    current_cmd = exit_standby;
    break;

    case 0x06:
    current_cmd = last_toggle;
    
    if (last_toggle == show_gas){
      last_toggle = show_light;
    }
    else if (last_toggle == show_light){
      last_toggle = show_tmp;
    }
    else if (last_toggle == show_tmp){
      last_toggle = show_gas;
    }

    break;
  }
  }
}




//IR remote button mapping ------------------------------------------
enum ir_command {
  empty,
  restart,
  exit_standby,
  show_gas,
  show_light,
  show_tmp,
};
ir_command current_cmd;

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
  raw_ir_cmd = IrReceiver.decodedIRData.command; // prints the decoded command from the button pressed 
  IrReceiver.resume(); // compulsory else reciever stays locked in the given button command !!! could be used 

  switch (raw_ir_cmd){  //switch case must be inside if, else it keeps reading the same button code written in raw_ir_cmd over & over again

    case 0x0C: //0 button pressed
    current_cmd = restart; // sending this via i2c, master will read integer command of 0 
    break;

    case 0x00: //red power button 
    current_cmd = exit_standby;
    break;

    default:
    break;
  }
  }
}



/*  ARC Inductions 2026 - Electrical State Machine
    SLAVE : display board (16x2 LCD, IR receiver)

    Tinkercad: https://www.tinkercad.com/things/2zVjx5aO3pg-aryan-2026b5ps0914h?sharecode=mBHKnOyzP5j7Clpaqlc31huEIYCoEhINFShFIbWdsIg

    Deliberately dumb. It renders whatever state the master sends and reports
    which remote button was last pressed. All decisions live on the master.

    CONTROLS   1 = activate     2 = toggle display     3 = reset from COOKED
    PINS       LCD 12,11,5,4,3,2    IR D8    A4/A5 I2C (addr 8)            */

#include <Wire.h>
#include <LiquidCrystal.h>
#include <IRremote.h>

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// command bytes read off this remote - a different remote sends different ones
const unsigned long IR_ACTIVATE = 0x10;
const unsigned long IR_TOGGLE   = 0x11;
const unsigned long IR_RESET    = 0x12;

volatile byte pending = 0, state = 0, mode = 0, lightPct = 0, purityPct = 0;
byte lastState = 255, lastMode = 255, lastL = 255, lastP = 255;

// Interrupt context. Copy bytes and nothing else - calling the LCD or Serial
// from inside an I2C handler hangs the board.
void receiveEvent(int n) {
  if (n >= 4) {
    state = Wire.read();
    mode = Wire.read();
    lightPct = Wire.read();
    purityPct = Wire.read();
  }
  while (Wire.available()) Wire.read();
}

// Clearing after the send makes it consume-once, so one press is one action
// rather than the master re-reading it ten times a second.
void requestEvent() {
  Wire.write(pending);
  pending = 0;
}

void setup() {
  lcd.begin(16, 2);
  IrReceiver.begin(8);
  Wire.begin(8);
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
}

void draw() {
  lcd.clear();
  switch (state) {
    case 0: lcd.print("AWAITING RITUAL"); break;
    case 2: lcd.print("TOXIC PURGE");     break;
    case 3: lcd.print("NOCTIS PROTOCOL"); break;
    case 4: lcd.print("COOKED");          break;
    case 5: lcd.print("MULTIPLE");
            lcd.setCursor(0, 1);
            lcd.print("PROBLEMS DETECT"); break;
    default:
      if (mode == 0) { lcd.print("LIGHT: ");  lcd.print(lightPct);  lcd.print('%'); }
      else           { lcd.print("PURITY:");  lcd.print(purityPct); lcd.print('%'); }
  }
}

void loop() {
  if (IrReceiver.decode()) {
    unsigned long c = IrReceiver.decodedIRData.command;
    if      (c == IR_ACTIVATE) pending = 1;
    else if (c == IR_TOGGLE)   pending = 2;
    else if (c == IR_RESET)    pending = 3;
    IrReceiver.resume();
  }

  // redraw only on change - clearing every pass makes the screen flicker
  if (state != lastState || mode != lastMode || lightPct != lastL || purityPct != lastP) {
    draw();
    lastState = state; lastMode = mode; lastL = lightPct; lastP = purityPct;
  }
}

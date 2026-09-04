// Tinkercad link: https://www.tinkercad.com/things/kv1jNeQOA4l-swanky-habbi-hillar/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard

#include <Wire.h>
#include <LiquidCrystal.h>
#include <IRremote.hpp>

#define SLAVE_ADDR   0x08
#define IR_RECV_PIN  2

LiquidCrystal lcd(8, 7, 6, 5, 4, 3);

enum IrCommand : uint8_t {
  IR_NONE            = 0,
  IR_ACTIVATE        = 1,
  IR_TOGGLE_DISPLAY  = 2,
  IR_RESET           = 3
};

enum SystemState : uint8_t {
  STATE_STANDBY        = 0,
  STATE_ACTIVE         = 1,
  STATE_GAS_ALERT      = 2,
  STATE_BLACKOUT       = 3,
  STATE_TEMP_EMERGENCY = 4,
  STATE_MULTI_FAULT    = 5
};

const unsigned long REMOTE_CODE_ACTIVATE = 0xEF10BF00;
const unsigned long REMOTE_CODE_TOGGLE   = 0xEE11BF00;
const unsigned long REMOTE_CODE_RESET    = 0xED12BF00;
volatile uint8_t pendingIrCommand = IR_NONE;
volatile bool     newTelemetry   = false;
volatile uint8_t  rxState        = STATE_STANDBY;
volatile uint8_t  rxDisplayMode  = 0;
volatile int16_t  rxValue        = 0;

uint8_t lastDrawnState   = 255;
uint8_t lastDrawnMode    = 255;
int16_t lastDrawnValue   = -1;


void setup() {
  Serial.begin(9600);

  Wire.begin(SLAVE_ADDR);
  Wire.onReceive(onReceiveEvent);
  Wire.onRequest(onRequestEvent);
  IrReceiver.begin(IR_RECV_PIN, DISABLE_LED_FEEDBACK);
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print(F("AWAITING RITUAL"));

  Serial.println(F("Slave (Display/Control) Arduino ready. Plain LCD mode."));
}


void loop() {
  pollIrRemote();
  if (newTelemetry) {
    noInterrupts();
    uint8_t state = rxState;
    uint8_t mode  = rxDisplayMode;
    int16_t value = rxValue;
    newTelemetry = false;
    interrupts();
    updateDisplay(state, mode, value);
  }
}


void pollIrRemote() {
  if (IrReceiver.decode()) {
    unsigned long code =
      IrReceiver.decodedIRData.decodedRawData;
    if (code == REMOTE_CODE_ACTIVATE) {
      pendingIrCommand = IR_ACTIVATE;
    } else if (code == REMOTE_CODE_TOGGLE) {
      pendingIrCommand = IR_TOGGLE_DISPLAY;
    } else if (code == REMOTE_CODE_RESET) {
      pendingIrCommand = IR_RESET;
    }
    IrReceiver.resume();
  }
}


void onReceiveEvent(int numBytes) {
  if (numBytes < 4) {
    while (Wire.available()) {
      Wire.read();
    }
    return;
  }
  uint8_t b0 = Wire.read();
  uint8_t b1 = Wire.read();
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  rxState       = b0;
  rxDisplayMode = b1;
  rxValue       = (int16_t)((hi << 8) | lo);
  newTelemetry  = true;
}


void onRequestEvent() {
  Wire.write(pendingIrCommand);
  pendingIrCommand = IR_NONE;
}


void updateDisplay(uint8_t state, uint8_t mode, int16_t value) {
  if (state == lastDrawnState &&
      mode == lastDrawnMode &&
      value == lastDrawnValue) {
    return;
  }
  lastDrawnState = state;
  lastDrawnMode  = mode;
  lastDrawnValue = value;
  lcd.clear();
  lcd.setCursor(0, 0);
  switch (state) {
    case STATE_STANDBY:
      lcd.print(F("AWAITING RITUAL"));
      break;
    case STATE_ACTIVE:
      if (mode == 0) {
        lcd.print(F("LIGHT LEVEL"));
        lcd.setCursor(0, 1);
        lcd.print(value);
        lcd.print(F(" / 1023"));
      } else {
        lcd.print(F("AIR PURITY"));
        lcd.setCursor(0, 1);
        int purity =
          constrain(map(value, 0, 1023, 100, 0), 0, 100);
        lcd.print(purity);
        lcd.print(F(" %"));
      }
      break;
    case STATE_GAS_ALERT:
      lcd.print(F("TOXIC PURGE"));
      break;
    case STATE_BLACKOUT:
      lcd.print(F("NOCTIS PROTOCOL"));
      break;
    case STATE_TEMP_EMERGENCY:
      lcd.print(F("COOKED"));
      break;
    case STATE_MULTI_FAULT:
      lcd.print(F("MULTIPLE PROBLEMS"));
      lcd.setCursor(0, 1);
      lcd.print(F("DETECTED"));
      break;
    default:
      lcd.print(F("STATE ERROR"));
      break;
  }
}
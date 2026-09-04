#include <Wire.h>
#include <LiquidCrystal.h>
#include <IRremote.h>

const int IR_PIN = 11;

LiquidCrystal lcd(    7,  6,   5,   4,   3,   2);

#define DORMANCY    0
#define VIGILANCE   1
#define MIASMA      2
#define SHADOWFALL  3
#define EXTREMIS    4
#define MULTI_ERROR 5

volatile int currentState = DORMANCY;
volatile int temperature  = 0;
volatile int gasLevel     = 0;
volatile int lightLevel   = 0;
volatile int lastEcho     = 0;
volatile bool newData     = false;

volatile int pendingCommand = 0;

bool showLight = true;

void receiveEvent(int howMany) {
    if (howMany >= 5) {
        currentState = Wire.read();
        temperature  = Wire.read();
        gasLevel     = Wire.read() * 4;
        lightLevel   = Wire.read() * 4;
        lastEcho     = Wire.read();
        newData = true;
    }
    while (Wire.available()) {
        Wire.read();
    }
}

void requestEvent() {
    Wire.write(pendingCommand);
    pendingCommand = 0;
}

void setup() {
    Serial.begin(9600);

    lcd.begin(16, 2);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("AWAITING RITUAL");

    IrReceiver.begin(IR_PIN);

    Wire.begin(8);
    Wire.onReceive(receiveEvent);
    Wire.onRequest(requestEvent);

    Serial.println("Arduino #2 (Slave) Ready");
}

void loop() {
    if (IrReceiver.decode()) {
        int btn = IrReceiver.decodedIRData.command;

        Serial.print("IR Button: ");
        Serial.println(btn);

        switch (btn) {
            case 0:
                if (currentState == DORMANCY) {
                    pendingCommand = 1;
                    Serial.println(">> Sending WAKE command");
                }
                else if (currentState == EXTREMIS) {
                    pendingCommand = 3;
                    Serial.println(">> Sending RESET command");
                }
                break;

            case 1:
            case 2:
                if (currentState == VIGILANCE) {
                    showLight = !showLight;
                    pendingCommand = 2;
                    Serial.println(">> Toggling display");
                }
                break;
        }

        IrReceiver.resume();
    }

    if (newData) {
        newData = false;
        lcd.clear();

        switch (currentState) {
            case DORMANCY:
                lcd.setCursor(0, 0);
                lcd.print("AWAITING RITUAL");
                break;

            case VIGILANCE:
                lcd.setCursor(0, 0);
                lcd.print("VIGILANCE MODE");
                lcd.setCursor(0, 1);
                if (showLight) {
                    lcd.print("Light: ");
                    lcd.print(lightLevel);
                } else {
                    lcd.print("Gas: ");
                    lcd.print(gasLevel);
                }
                break;

            case MIASMA:
                lcd.setCursor(0, 0);
                lcd.print("!! WARNING !!");
                lcd.setCursor(0, 1);
                lcd.print("TOXIC PURGE");
                break;

            case SHADOWFALL:
                lcd.setCursor(0, 0);
                lcd.print("!! ALERT !!");
                lcd.setCursor(0, 1);
                lcd.print("NOCTIS PROTOCOL");
                break;

            case EXTREMIS:
                lcd.setCursor(0, 0);
                lcd.print("!!! EXTREMIS !!!");
                lcd.setCursor(0, 1);
                lcd.print("COOKED");
                break;

            case MULTI_ERROR:
                lcd.setCursor(0, 0);
                lcd.print("MULTIPLE PRBLMS");
                lcd.setCursor(0, 1);
                lcd.print("DETECTED!");
                break;
        }
    }

    delay(100);
}
/**
 * BasicRead — PS2Controller_DUE example
 *
 * Reads digital buttons and analog stick axes from a DualShock 2 controller
 * and prints them to the Serial monitor at 115200 baud.
 *
 * Wiring (Arduino DUE):
 * ┌──────────────────────────────────────────────────────────────────────┐
 * │  PS2 Connector      Wire colour   Arduino DUE pin                    │
 * ├──────────────────────────────────────────────────────────────────────┤
 * │  1  DATA            brown         SPI-MISO  (pin 74 / ICSP-1)        │
 * │                                   + 1 kΩ pull-up resistor to 3.3 V  │
 * │  2  CMD             orange        SPI-MOSI  (pin 75 / ICSP-4)        │
 * │  3  VMOTOR          grey          6–9 V (separate supply, optional)  │
 * │  4  GND             black         GND                                │
 * │  5  VCC             red           3.3 V                              │
 * │  6  ATT             yellow        pin 10  (configurable below)       │
 * │  7  CLK             blue          SPI-SCK   (pin 76 / ICSP-3)        │
 * │  8  N/C             white         —                                  │
 * │  9  ACK             green         not used                           │
 * └──────────────────────────────────────────────────────────────────────┘
 *
 * Notes:
 *  - The DUE operates at 3.3 V, which matches the PS2 controller perfectly.
 *    No level-shifting is required.
 *  - The DATA (MISO) line is open-collector on the controller side, so it
 *    MUST have a pull-up resistor (1–10 kΩ) to 3.3 V.
 *  - The SPI pins are on the 6-pin ICSP header between the digital
 *    connectors (pin 74 = MISO, pin 75 = MOSI, pin 76 = SCK).
 */

#include <PS2Controller_DUE.h>

/* ── Configuration ── */
static const uint8_t ATT_PIN = 10;   /* Change to any free digital output pin */

PS2Controller ps2(ATT_PIN);

/* ── Helpers ── */
static void printError(uint8_t code)
{
    switch (code) {
        case PS2X_ERR_NO_CONTROLLER:
            Serial.println(F("Error 1: No controller found. Check wiring and pull-up."));
            break;
        case PS2X_ERR_NOT_ACCEPTING:
            Serial.println(F("Error 2: Controller found but not accepting commands."));
            Serial.println(F("         Try a longer byteDelayUs (e.g. ps2.byteDelayUs = 12)."));
            break;
        case PS2X_ERR_NO_PRESSURE:
            Serial.println(F("Error 3: Pressures requested but not available on this controller."));
            break;
        default:
            Serial.print(F("Unknown error code: "));
            Serial.println(code);
            break;
    }
}

/* ────────────────────────────────────────────────────────────────────────── */

void setup()
{
    Serial.begin(115200);
    while (!Serial) { ; }  /* wait for Serial Monitor on DUE's native USB */

    Serial.println(F("PS2Controller_DUE — BasicRead example"));
    Serial.println(F("--------------------------------------"));

    /* Optional: tune timing before begin() for slower/wireless controllers */
    // ps2.byteDelayUs = 12;     /* default is 6 µs */
    // ps2.spiClockHz  = 250000; /* default is 500 000 Hz */

    uint8_t err = ps2.begin(/* pressures= */ false, /* rumble= */ false);

    if (err != PS2X_OK) {
        printError(err);
        Serial.println(F("Halting. Reset the board after fixing the issue."));
        while (true) { ; }
    }

    Serial.print(F("Controller found. Type: "));
    switch (ps2.readType()) {
        case PS2X_DUALSHOCK:   Serial.println(F("DualShock 2"));        break;
        case PS2X_WIRELESS_DS: Serial.println(F("Wireless DualShock")); break;
        case PS2X_GUITAR_HERO: Serial.println(F("Guitar Hero"));        break;
        case PS2X_GH_DIGITAL:  Serial.println(F("Guitar Hero (digital mode)")); break;
        default:               Serial.println(F("Unknown"));            break;
    }
    Serial.println();
}

void loop()
{
    /* Poll the controller every 50 ms */
    bool ok = ps2.read();

    if (!ok) {
        Serial.println(F("[read() returned false — controller not in analog mode]"));
        delay(50);
        return;
    }

    /* ── Print all state on one line ── */
    Serial.print(F("SELECT:")); Serial.print(ps2.button(PSB_SELECT));   Serial.print(F(", "));
    Serial.print(F("START:"));  Serial.print(ps2.button(PSB_START));    Serial.print(F(", "));
    Serial.print(F("UP:"));     Serial.print(ps2.button(PSB_PAD_UP));   Serial.print(F(", "));
    Serial.print(F("DOWN:"));   Serial.print(ps2.button(PSB_PAD_DOWN)); Serial.print(F(", "));
    Serial.print(F("LEFT:"));   Serial.print(ps2.button(PSB_PAD_LEFT)); Serial.print(F(", "));
    Serial.print(F("RIGHT:"));  Serial.print(ps2.button(PSB_PAD_RIGHT));Serial.print(F(", "));
    Serial.print(F("TRIANGLE:"));Serial.print(ps2.button(PSB_TRIANGLE));Serial.print(F(", "));
    Serial.print(F("CIRCLE:"));  Serial.print(ps2.button(PSB_CIRCLE));  Serial.print(F(", "));
    Serial.print(F("CROSS:"));   Serial.print(ps2.button(PSB_CROSS));   Serial.print(F(", "));
    Serial.print(F("SQUARE:"));  Serial.print(ps2.button(PSB_SQUARE));  Serial.print(F(", "));
    Serial.print(F("L1:"));      Serial.print(ps2.button(PSB_L1));      Serial.print(F(", "));
    Serial.print(F("L2:"));      Serial.print(ps2.button(PSB_L2));      Serial.print(F(", "));
    Serial.print(F("L3:"));      Serial.print(ps2.button(PSB_L3));      Serial.print(F(", "));
    Serial.print(F("R1:"));      Serial.print(ps2.button(PSB_R1));      Serial.print(F(", "));
    Serial.print(F("R2:"));      Serial.print(ps2.button(PSB_R2));      Serial.print(F(", "));
    Serial.print(F("R3:"));      Serial.print(ps2.button(PSB_R3));      Serial.print(F(", "));
    Serial.print(F("LX:"));      Serial.print(ps2.analog(PSS_LX));      Serial.print(F(", "));
    Serial.print(F("LY:"));      Serial.print(ps2.analog(PSS_LY));      Serial.print(F(", "));
    Serial.print(F("RX:"));      Serial.print(ps2.analog(PSS_RX));      Serial.print(F(", "));
    Serial.print(F("RY:"));      Serial.println(ps2.analog(PSS_RY));

    // delay(50);
}

/**
 * FullFeatures — PS2Controller_DUE example
 *
 * Demonstrates:
 *   • Analog button pressure values (requires genuine DualShock 2)
 *   • Vibration motor control (requires a 6–9 V VMOTOR supply)
 *   • buttonPressed() / buttonReleased() edge-detection
 *   • readType() controller identification
 *   • Runtime feature enable after begin()
 *
 * Wiring (Arduino DUE):
 * ┌──────────────────────────────────────────────────────────────────────┐
 * │  PS2 Connector      Wire colour   Arduino DUE pin                    │
 * ├──────────────────────────────────────────────────────────────────────┤
 * │  1  DATA            brown         SPI-MISO  (pin 74 / ICSP-1)        │
 * │                                   + 1 kΩ pull-up resistor to 3.3 V  │
 * │  2  CMD             orange        SPI-MOSI  (pin 75 / ICSP-4)        │
 * │  3  VMOTOR          grey          6–9 V (separate supply)            │
 * │  4  GND             black         GND  (common with motor supply)    │
 * │  5  VCC             red           3.3 V                              │
 * │  6  ATT             yellow        pin 10                             │
 * │  7  CLK             blue          SPI-SCK   (pin 76 / ICSP-3)        │
 * │  8  N/C             white         —                                  │
 * │  9  ACK             green         not used                           │
 * └──────────────────────────────────────────────────────────────────────┘
 */

#include <PS2Controller_DUE.h>

/* ── Configuration ── */
static const uint8_t ATT_PIN = 10;

PS2Controller ps2(ATT_PIN);

/* ── Demo state ── */
static uint8_t  largeMotor  = 0;    /* 0x00–0xFF; values < 0x40 won't spin  */
static bool     smallMotor  = false;
static uint32_t motorOffAt  = 0;    /* millis() when to stop motors          */

/* ── Helpers ── */
static void printType()
{
    Serial.print(F("Controller type: "));
    switch (ps2.readType()) {
        case PS2X_DUALSHOCK:   Serial.println(F("DualShock 2"));          break;
        case PS2X_WIRELESS_DS: Serial.println(F("Wireless DualShock 2")); break;
        case PS2X_GUITAR_HERO: Serial.println(F("Guitar Hero"));          break;
        case PS2X_GH_DIGITAL:  Serial.println(F("Guitar Hero (digital)")); break;
        default:               Serial.println(F("Unknown"));              break;
    }
}

/* ────────────────────────────────────────────────────────────────────────── */

void setup()
{
    Serial.begin(115200);
    while (!Serial) { ; }

    Serial.println(F("PS2Controller_DUE — FullFeatures example"));
    Serial.println(F("-----------------------------------------"));

    /* Request both pressure values and rumble in begin().
     * If the controller does not support pressure mode (e.g. a cheap clone),
     * begin() returns PS2X_ERR_NO_PRESSURE.  We fall back gracefully. */
    uint8_t err = ps2.begin(/* pressures= */ true, /* rumble= */ true);

    if (err == PS2X_ERR_NO_CONTROLLER) {
        Serial.println(F("FATAL: No controller found. Check wiring."));
        while (true) { ; }
    }
    if (err == PS2X_ERR_NOT_ACCEPTING) {
        Serial.println(F("FATAL: Controller not accepting commands."));
        while (true) { ; }
    }
    if (err == PS2X_ERR_NO_PRESSURE) {
        Serial.println(F("Note: Pressures not available on this controller — "
                         "continuing without them."));
    }

    printType();

    Serial.println(F("\nControls:"));
    Serial.println(F("  CROSS    → pulse large motor (half-power for 500 ms)"));
    Serial.println(F("  CIRCLE   → pulse large motor (full-power for 500 ms)"));
    Serial.println(F("  SQUARE   → toggle small motor"));
    Serial.println(F("  SELECT   → print raw button word"));
    Serial.println();
}

void loop()
{
    /* Build rumble command from current motor state */
    bool    m1 = smallMotor;
    uint8_t m2 = largeMotor;

    /* Auto-stop motors after the pulse duration expires */
    if (largeMotor != 0 && millis() >= motorOffAt) {
        largeMotor = 0;
    }

    bool ok = ps2.read(m1, m2);

    if (!ok) {
        delay(100);
        return;
    }

    /* ── Edge-detection examples ── */
    if (ps2.buttonPressed(PSB_CROSS)) {
        Serial.println(F("CROSS pressed  → large motor half-power for 500 ms"));
        largeMotor = 128;
        motorOffAt = millis() + 500UL;
    }
    if (ps2.buttonPressed(PSB_CIRCLE)) {
        Serial.println(F("CIRCLE pressed → large motor full-power for 500 ms"));
        largeMotor = 255;
        motorOffAt = millis() + 500UL;
    }
    if (ps2.buttonPressed(PSB_SQUARE)) {
        smallMotor = !smallMotor;
        Serial.print(F("SQUARE pressed → small motor "));
        Serial.println(smallMotor ? F("ON") : F("OFF"));
    }
    if (ps2.buttonPressed(PSB_SELECT)) {
        Serial.print(F("SELECT pressed → raw button word = 0x"));
        Serial.println(ps2.buttonData(), HEX);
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

    delay(20);  /* ~50 Hz poll rate */
}

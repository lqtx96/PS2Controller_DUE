/**
 * @file    PS2Controller_DUE.h
 * @brief   Sony PlayStation 2 DualShock controller library for Arduino DUE
 *          using hardware SPI (SAM3X8E).
 *
 * Protocol references:
 *   https://store.curiousinventor.com/guides/PS2
 *   https://gamesx.com/controldata/psxcont/psxcont.htm
 *
 * Hardware notes (Arduino DUE / SAM3X8E):
 *   - The DUE operates at 3.3 V, which matches the PS2 controller supply
 *     voltage — no level shifting is required.
 *   - SPI pins (native SPI header between digital connectors 50 and 53,
 *     also accessible via the 6-pin ICSP header):
 *       MOSI  → SPI-MOSI  (pin 75 / ICSP-4)
 *       MISO  → SPI-MISO  (pin 74 / ICSP-1)   ← needs 1–10 kΩ pull-up to 3.3 V
 *       SCK   → SPI-SCK   (pin 76 / ICSP-3)
 *   - ATT (Attention/CS, PS2 pin 6) → any free digital output pin (e.g. 10).
 *   - The DATA (MISO) and ACK lines on the controller are open-collector and
 *     REQUIRE a pull-up resistor (1–10 kΩ to 3.3 V).
 *   - Motor power (PS2 pin 3, grey wire) needs a separate 6–9 V supply.
 *     Connect GND in common with the Arduino DUE GND.
 *
 * PS2 connector pin-out (looking at plug):
 *   1  DATA   (brown)  → SPI MISO + 1-10 kΩ pull-up to 3.3 V
 *   2  CMD    (orange) → SPI MOSI
 *   3  VMOTOR (grey)   → 6-9 V (for rumble motors, optional)
 *   4  GND    (black)  → GND
 *   5  VCC    (red)    → 3.3 V
 *   6  ATT    (yellow) → any GPIO output  (e.g. pin 10)
 *   7  CLK    (blue)   → SPI SCK
 *   8  N/C    (white)
 *   9  ACK    (green)  → optional, not used by this driver
 *
 * SPI configuration:
 *   - Mode 3  (CPOL = 1, CPHA = 1): clock idle HIGH, data changes on
 *     falling edge, sampled on rising edge.
 *   - Clock  ≤ 500 kHz  (Guitar Hero controllers prefer ≤ 250 kHz).
 *   - LSB first — the SAM3X8E SPI peripheral transmits MSB first; this
 *     driver reverses bits on every byte before transmit and after receive.
 *
 * Ported / re-written from:
 *   - Bill Porter's PS2X AVR library  (http://www.billporter.info/?p=240)
 *   - ATSAM3X8E fork by various contributors
 *   - STM32 HAL port in this repository
 *
 * License: GNU GPL v3 or later
 */

#ifndef PS2CONTROLLER_DUE_H
#define PS2CONTROLLER_DUE_H

#include <Arduino.h>
#include <SPI.h>
#include <stdint.h>
#include <string.h>

/* ── Optional debug output ────────────────────────────────────────────────── *
 * Uncomment to echo every command/response packet to the Serial monitor.      */
// #define PS2_DUE_DEBUG

/* ── Button bitmasks (active HIGH after inversion) ───────────────────────── */
/** @defgroup PS2_Buttons Button bit-masks
 *  Bits are SET when the button IS pressed.
 * @{ */
#define PSB_SELECT      0x0001U  /**< Select                  */
#define PSB_L3          0x0002U  /**< Left  stick push        */
#define PSB_R3          0x0004U  /**< Right stick push        */
#define PSB_START       0x0008U  /**< Start                   */
#define PSB_PAD_UP      0x0010U  /**< D-pad Up                */
#define PSB_PAD_RIGHT   0x0020U  /**< D-pad Right             */
#define PSB_PAD_DOWN    0x0040U  /**< D-pad Down              */
#define PSB_PAD_LEFT    0x0080U  /**< D-pad Left              */
#define PSB_L2          0x0100U  /**< L2 trigger              */
#define PSB_R2          0x0200U  /**< R2 trigger              */
#define PSB_L1          0x0400U  /**< L1 shoulder             */
#define PSB_R1          0x0800U  /**< R1 shoulder             */
#define PSB_TRIANGLE    0x1000U  /**< Triangle / Green        */
#define PSB_CIRCLE      0x2000U  /**< Circle   / Red          */
#define PSB_CROSS       0x4000U  /**< Cross    / Blue         */
#define PSB_SQUARE      0x8000U  /**< Square   / Pink         */

/* Colour aliases */
#define PSB_GREEN   PSB_TRIANGLE
#define PSB_RED     PSB_CIRCLE
#define PSB_BLUE    PSB_CROSS
#define PSB_PINK    PSB_SQUARE
/** @} */

/* ── Guitar Hero button bitmasks ─────────────────────────────────────────── */
/** @defgroup PS2_GH Guitar Hero button bit-masks
 * @{ */
#define GH_UP_STRUM     0x0010U
#define GH_DOWN_STRUM   0x0040U
#define GH_LEFT_STRUM   0x0080U
#define GH_RIGHT_STRUM  0x0020U
#define GH_STAR_POWER   0x0100U
#define GH_GREEN_FRET   0x0200U
#define GH_YELLOW_FRET  0x1000U
#define GH_RED_FRET     0x2000U
#define GH_BLUE_FRET    0x4000U
#define GH_ORANGE_FRET  0x8000U
#define GH_WHAMMY_BAR   8U       /**< Index into PS2data[] for whammy bar */
/** @} */

/* ── Analog stick byte indices into the raw data buffer ──────────────────── */
/** @defgroup PS2_Sticks Stick indices (use with analog())
 * @{ */
#define PSS_RX  5U   /**< Right stick X-axis  (0x00=left,  0xFF=right) */
#define PSS_RY  6U   /**< Right stick Y-axis  (0x00=up,    0xFF=down)  */
#define PSS_LX  7U   /**< Left  stick X-axis  (0x00=left,  0xFF=right) */
#define PSS_LY  8U   /**< Left  stick Y-axis  (0x00=up,    0xFF=down)  */
/** @} */

/* ── Analog button pressure byte indices ─────────────────────────────────── */
/** @defgroup PS2_Pressure Pressure indices (use with analog(), requires pressures=true)
 * @{ */
#define PSAB_PAD_RIGHT   9U
#define PSAB_PAD_LEFT   10U
#define PSAB_PAD_UP     11U
#define PSAB_PAD_DOWN   12U
#define PSAB_TRIANGLE   13U
#define PSAB_CIRCLE     14U
#define PSAB_CROSS      15U
#define PSAB_SQUARE     16U
#define PSAB_L1         17U
#define PSAB_R1         18U
#define PSAB_L2         19U
#define PSAB_R2         20U

/* Colour aliases */
#define PSAB_GREEN  PSAB_TRIANGLE
#define PSAB_RED    PSAB_CIRCLE
#define PSAB_BLUE   PSAB_CROSS
#define PSAB_PINK   PSAB_SQUARE
/** @} */

/* ── Controller type codes returned by readType() ────────────────────────── */
#define PS2X_UNKNOWN_CONTROLLER  0U
#define PS2X_DUALSHOCK           1U
#define PS2X_GUITAR_HERO         2U
#define PS2X_WIRELESS_DS         3U  /**< 2.4 GHz wireless DualShock clone */
#define PS2X_GH_DIGITAL          4U  /**< Guitar Hero in digital mode       */

/* ── Return codes from begin() ───────────────────────────────────────────── */
#define PS2X_OK                  0U  /**< Configuration successful                    */
#define PS2X_ERR_NO_CONTROLLER   1U  /**< No controller detected                      */
#define PS2X_ERR_NOT_ACCEPTING   2U  /**< Controller found but ignoring config cmds   */
#define PS2X_ERR_NO_PRESSURE     3U  /**< Pressures requested but not available       */

/* ── Default timing constants ────────────────────────────────────────────── */
/** SPI clock frequency (Hz).  500 kHz is the PS2 spec maximum.
 *  Use 250 kHz for Guitar Hero controllers or problematic wireless adapters. */
#define PS2X_CLK_FREQ            500000UL

/** Default inter-byte delay (µs).
 *  The controller needs ~12 µs to send ACK after each byte.
 *  12 µs provides adequate margin for genuine DS2 and most clones.
 *  Increase to 16–20 µs for wireless adapters or slow third-party pads. */
#define PS2X_BYTE_DELAY_DEFAULT  12U


/**
 * @brief Arduino DUE driver for the Sony PlayStation 2 DualShock controller.
 *
 * Usage (minimal):
 * @code
 *   #include <PS2Controller_DUE.h>
 *
 *   PS2Controller ps2(10);   // ATT connected to pin 10
 *
 *   void setup() {
 *     uint8_t err = ps2.begin();
 *     if (err) { Serial.println("Controller not found!"); while(1); }
 *   }
 *
 *   void loop() {
 *     ps2.read();
 *     if (ps2.button(PSB_CROSS))   Serial.println("Cross pressed");
 *     if (ps2.buttonPressed(PSB_START)) Serial.println("Start just pressed");
 *     Serial.println(ps2.analog(PSS_LX));  // Left stick X
 *     delay(50);
 *   }
 * @endcode
 */
class PS2Controller {
public:
    // ── Constructor ─────────────────────────────────────────────────────────

    /**
     * @brief Create a controller driver instance.
     * @param att_pin  Arduino pin wired to the controller ATT line (PS2 pin 6).
     *                 This pin is driven LOW during each SPI transaction.
     */
    explicit PS2Controller(uint8_t att_pin);

    // ── Initialisation ──────────────────────────────────────────────────────

    /**
     * @brief Initialise SPI and configure the controller.
     *
     * Must be called once in setup().  This function calls SPI.begin()
     * internally; do NOT call SPI.begin() yourself beforehand.
     *
     * @param pressures  true → request 21-byte mode with analog button
     *                   pressure values (requires genuine DS2 hardware).
     * @param rumble     true → map vibration motors to poll command bytes 4/5.
     *
     * @return  PS2X_OK (0) on success.
     *          PS2X_ERR_NO_CONTROLLER  (1) if nothing responds.
     *          PS2X_ERR_NOT_ACCEPTING  (2) if controller ignores config cmds.
     *          PS2X_ERR_NO_PRESSURE    (3) if pressures=true but unavailable.
     */
    uint8_t begin(bool pressures = false, bool rumble = false);

    // ── Main polling ────────────────────────────────────────────────────────

    /**
     * @brief Poll the controller for the latest button and analog state.
     *
     * Call this regularly (e.g. every 20–100 ms).  The internal adaptive
     * read-delay will slow down polling automatically if the controller
     * struggles to keep up.
     *
     * If no valid response is received for > 1.5 s the library will
     * automatically attempt to reconfigure the controller.
     *
     * @param motor1  Small vibration motor on/off  (true = on).
     * @param motor2  Large vibration motor power   (0x00 = off, 0xFF = full).
     *                Values below 0x40 will not spin the motor.
     *
     * @return  true if the controller responded in analog mode (data valid).
     *          false if the response was in digital mode or missing.
     */
    bool read(bool motor1 = false, uint8_t motor2 = 0x00);

    // ── Button state ────────────────────────────────────────────────────────

    /** @return true if the button is currently held. */
    bool button(uint16_t btn) const;

    /** @return true if the button was just pressed (off→on transition). */
    bool buttonPressed(uint16_t btn) const;

    /** @return true if the button was just released (on→off transition). */
    bool buttonReleased(uint16_t btn) const;

    /** @return true if ANY button changed state since the last read(). */
    bool newButtonState() const;

    /** @return true if the given button changed state since the last read(). */
    bool newButtonState(uint16_t btn) const;

    /**
     * @return Raw 16-bit button word where a SET bit means the button IS
     *         pressed.  (The PS2 wire protocol is active-low; this value is
     *         already inverted for convenience.)
     */
    uint16_t buttonData() const;

    // ── Analog values ───────────────────────────────────────────────────────

    /**
     * @brief Read an analog value from the last received packet.
     * @param index  PSS_RX / PSS_RY / PSS_LX / PSS_LY for sticks.
     *               PSAB_* constants for pressure-sensitive buttons
     *               (only valid when pressures were requested in begin()).
     * @return  0x00–0xFF.  Sticks rest at 0x7F.  Pressure 0x00 = not pressed.
     */
    uint8_t analog(uint8_t index) const;

    // ── Controller identification ────────────────────────────────────────────

    /**
     * @return  PS2X_DUALSHOCK, PS2X_GUITAR_HERO, PS2X_WIRELESS_DS,
     *          PS2X_GH_DIGITAL, or PS2X_UNKNOWN_CONTROLLER.
     */
    uint8_t readType() const;

    // ── Runtime feature control ─────────────────────────────────────────────

    /**
     * @brief Enable rumble (vibration motor mapping) at runtime.
     *        May also be enabled by passing rumble=true to begin().
     */
    void enableRumble();

    /**
     * @brief Enable analog button pressure reporting at runtime.
     *        May also be enabled by passing pressures=true to begin().
     * @return  true  → successfully entered 21-byte pressure mode.
     *          false → controller does not support pressure mode.
     */
    bool enablePressures();

    /**
     * @brief Re-enter analog mode and re-apply the active feature set.
     *        Called automatically by read() after a 1.5 s timeout.
     *        You can call it manually to force recovery.
     */
    void reconfigure();

    // ── Tuneable parameters ─────────────────────────────────────────────────

    /**
     * @brief Inter-byte delay in microseconds.
     *
     * The controller needs time to handle each byte and assert ACK.
     * Default: 6 µs.  Increase to 10–16 µs for wireless or third-party
     * controllers that are slower to respond.
     */
    uint8_t byteDelayUs;

    /**
     * @brief SPI clock frequency in Hz.
     *
     * Default: 500 000 Hz (PS2 specification maximum).
     * For Guitar Hero controllers or problematic wireless adapters, try
     * 250 000 Hz.  Change this BEFORE calling begin().
     */
    uint32_t spiClockHz;

private:
    // ── Hardware ─────────────────────────────────────────────────────────────
    uint8_t  _attPin;

    // ── Internal state ───────────────────────────────────────────────────────
    uint8_t  _PS2data[21];    /**< Raw receive buffer (up to 21 bytes)       */
    uint16_t _buttons;        /**< Current raw button word (active-low)      */
    uint16_t _lastButtons;    /**< Previous raw button word                  */
    uint32_t _lastRead;       /**< millis() timestamp of last successful read */
    uint8_t  _readDelay;      /**< Adaptive inter-command delay (ms)         */
    uint8_t  _controllerType; /**< Type byte returned by cmd 0x45            */
    bool     _enRumble;       /**< Rumble feature currently active           */
    bool     _enPressures;    /**< Pressure feature currently active         */

    // ── Private helpers ──────────────────────────────────────────────────────

    /**
     * @brief Reverse all 8 bits of a byte.
     *
     * The SAM3X8E SPI hardware transmits MSB first; the PS2 bus is LSB
     * first.  Every byte must be bit-reversed before transmit and after
     * receive to compensate.
     */
    static uint8_t _reverseBits(uint8_t b);

    /**
     * @brief Exchange one byte with the controller.
     *
     * Bit-reverses @p tx before handing it to the SPI hardware, then
     * bit-reverses the received byte before returning it.  A short busy-wait
     * of byteDelayUs microseconds follows the transfer to allow the
     * controller time to assert its ACK pulse and prepare the next byte.
     *
     * @pre  SPI.beginTransaction() must have been called and ATT must
     *       already be LOW.
     */
    uint8_t _transfer(uint8_t tx);

    /**
     * @brief Send a complete command string to the controller.
     *
     * Pulls ATT LOW, clocks out every byte in @p cmd while capturing
     * responses (which are discarded), then raises ATT HIGH and waits
     * _readDelay milliseconds before returning.
     *
     * The function handles beginTransaction / endTransaction internally.
     */
    void _sendCommandString(const uint8_t *cmd, uint8_t len);
};

#endif  /* PS2CONTROLLER_DUE_H */

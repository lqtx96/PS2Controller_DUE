# PS2Controller_DUE

Hardware SPI-based Sony DualShock 2 controller library for **Arduino DUE**

---

## Features

- Digital button reading for all 16 PS2 buttons
- Analog stick axes (left and right, X and Y)
- Analog button pressure values — DS2 genuine hardware only (optional)
- Dual vibration motor control — small (on/off) and large (variable speed)
- Automatic reconfiguration after 1.5 s timeout (controller watchdog recovery)
- Adaptive inter-poll delay to accommodate slow or wireless controllers
- Guitar Hero controller support
- Compatible with other Sony DualShock 2 and older PlayStation controllers 
- Debug output via `#define PS2_DUE_DEBUG`

---

## Hardware Requirements

- **Arduino DUE** (SAM3X8E, 3.3 V logic) — the 3.3 V supply matches the PS2 controller directly; no level shifting needed
- PS2 DualShock 2 controller (genuine or compatible clone)
- 1–10 kΩ pull-up resistor on the DATA (MISO) line to 3.3 V
- Separate 6–9 V supply for the rumble motors (optional, share GND with DUE)

---

## Wiring

The SPI pins are on the 6-pin ICSP header between the DUE's digital connectors (also accessible as pins 74–76).

| PS2 Pin | Wire colour | Function     | Arduino DUE pin                           |
|---------|-------------|--------------|-------------------------------------------|
| 1       | Brown       | DATA (MISO)  | SPI-MISO (pin 74 / ICSP-1) + 1–10 kΩ pull-up to 3.3 V |
| 2       | Orange      | CMD (MOSI)   | SPI-MOSI (pin 75 / ICSP-4)                |
| 3       | Grey        | VMOTOR       | 6–9 V (separate supply, optional)         |
| 4       | Black       | GND          | GND (common with motor supply if used)    |
| 5       | Red         | VCC          | 3.3 V                                     |
| 6       | Yellow      | ATT (CS)     | Any free digital output pin (e.g. pin 10) |
| 7       | Blue        | CLK (SCK)    | SPI-SCK (pin 76 / ICSP-3)                 |
| 8       | White       | N/C          | —                                         |
| 9       | Green       | ACK          | Not used                                  |

> **Important:** The DATA line is open-collector on the controller side and **must** have a pull-up resistor to 3.3 V or the controller will not be detected.

---

## Installation

### Arduino Library Manager (recommended)

1. Open the Arduino IDE.
2. Go to **Sketch → Include Library → Manage Libraries…**
3. Search for `PS2Controller_DUE` and click **Install**.

### Manual installation

1. Download or clone this repository.
2. Copy the `PS2Controller_DUE` folder into your Arduino `libraries` directory  
   (usually `Documents/Arduino/libraries/`).
3. Restart the Arduino IDE.

---

## Quick Start

```cpp
#include <PS2Controller_DUE.h>

PS2Controller ps2(10);   // ATT connected to pin 10

void setup() {
    Serial.begin(115200);

    uint8_t err = ps2.begin();
    if (err != PS2X_OK) {
        Serial.println("Controller not found!");
        while (true) { ; }
    }
}

void loop() {
    ps2.read();

    if (ps2.button(PSB_CROSS))        Serial.println("Cross held");
    if (ps2.buttonPressed(PSB_START)) Serial.println("Start just pressed");

    Serial.print("Left stick X: "); Serial.println(ps2.analog(PSS_LX));

    delay(50);
}
```

---

## API Reference

### Constructor

```cpp
PS2Controller ps2(uint8_t att_pin);
```

Creates a controller instance. `att_pin` is the Arduino pin wired to the PS2 ATT line (pin 6, yellow wire).

---

### `begin()`

```cpp
uint8_t begin(bool pressures = false, bool rumble = false);
```

Initialises SPI and configures the controller. Call once in `setup()`. Do **not** call `SPI.begin()` yourself.

| Parameter   | Description |
|-------------|-------------|
| `pressures` | `true` to request 21-byte mode with per-button pressure values (genuine DS2 only) |
| `rumble`    | `true` to map the vibration motors to the poll command |

**Return values:**

| Code | Value | Meaning |
|------|-------|---------|
| `PS2X_OK`                | 0 | Success |
| `PS2X_ERR_NO_CONTROLLER` | 1 | Nothing responded — check wiring and pull-up |
| `PS2X_ERR_NOT_ACCEPTING` | 2 | Controller found but ignoring config commands |
| `PS2X_ERR_NO_PRESSURE`   | 3 | `pressures=true` but this controller does not support it |

---

### `read()`

```cpp
bool read(bool motor1 = false, uint8_t motor2 = 0x00);
```

Polls the controller. Call this regularly (every 20–100 ms is typical).

| Parameter | Description |
|-----------|-------------|
| `motor1`  | Small vibration motor: `true` = on, `false` = off |
| `motor2`  | Large vibration motor speed: `0x00` = off, `0xFF` = full. Values below `0x40` will not spin the motor. |

Returns `true` if the controller responded in analog mode (data is valid), `false` otherwise.

---

### Button methods

```cpp
bool button(uint16_t btn) const;         // true while button is held
bool buttonPressed(uint16_t btn) const;  // true on the read() it was first pressed
bool buttonReleased(uint16_t btn) const; // true on the read() it was released
bool newButtonState() const;             // true if ANY button changed this read()
bool newButtonState(uint16_t btn) const; // true if this button changed this read()
uint16_t buttonData() const;             // raw 16-bit word, SET bit = pressed
```

`buttonPressed()` and `buttonReleased()` detect single-read edge transitions and are useful for triggering one-shot actions.

#### Button constants

| Constant       | Button          |
|----------------|-----------------|
| `PSB_SELECT`   | Select          |
| `PSB_START`    | Start           |
| `PSB_L3`       | Left stick push |
| `PSB_R3`       | Right stick push|
| `PSB_PAD_UP`   | D-pad Up        |
| `PSB_PAD_DOWN` | D-pad Down      |
| `PSB_PAD_LEFT` | D-pad Left      |
| `PSB_PAD_RIGHT`| D-pad Right     |
| `PSB_L1`       | L1              |
| `PSB_L2`       | L2              |
| `PSB_R1`       | R1              |
| `PSB_R2`       | R2              |
| `PSB_TRIANGLE` | Triangle        |
| `PSB_CIRCLE`   | Circle          |
| `PSB_CROSS`    | Cross           |
| `PSB_SQUARE`   | Square          |

Colour aliases `PSB_GREEN`, `PSB_RED`, `PSB_BLUE`, `PSB_PINK` map to Triangle, Circle, Cross, Square respectively.

---

### Analog values

```cpp
uint8_t analog(uint8_t index) const;
```

Returns a value in the range `0x00`–`0xFF`. Sticks rest at approximately `0x7F`.

#### Stick indices

| Constant | Axis            |
|----------|-----------------|
| `PSS_LX` | Left stick X    |
| `PSS_LY` | Left stick Y    |
| `PSS_RX` | Right stick X   |
| `PSS_RY` | Right stick Y   |

#### Pressure indices (requires `pressures=true` in `begin()`)

`PSAB_PAD_UP`, `PSAB_PAD_DOWN`, `PSAB_PAD_LEFT`, `PSAB_PAD_RIGHT`, `PSAB_TRIANGLE`, `PSAB_CIRCLE`, `PSAB_CROSS`, `PSAB_SQUARE`, `PSAB_L1`, `PSAB_R1`, `PSAB_L2`, `PSAB_R2`

---

### Controller identification

```cpp
uint8_t readType() const;
```

| Return value           | Controller |
|------------------------|------------|
| `PS2X_DUALSHOCK`       | DualShock 2 |
| `PS2X_WIRELESS_DS`     | 2.4 GHz wireless DualShock clone |
| `PS2X_GUITAR_HERO`     | Guitar Hero controller |
| `PS2X_GH_DIGITAL`      | Guitar Hero controller in digital mode |
| `PS2X_UNKNOWN_CONTROLLER` | Not identified |

---

### Runtime feature control

```cpp
void enableRumble();       // Enable vibration motors at runtime
bool enablePressures();    // Enable pressure mode at runtime; returns false if unsupported
void reconfigure();        // Force re-entry into analog mode (called automatically on timeout)
```

---

### Tuneable parameters

Set these **before** calling `begin()`:

```cpp
ps2.byteDelayUs = 12;      // Inter-byte delay in µs (default: 12). Increase for slow/wireless controllers.
ps2.spiClockHz  = 250000;  // SPI clock in Hz (default: 500000). Use 250000 for Guitar Hero controllers.
```

---

## Examples

Two examples are included under **File → Examples → PS2Controller_DUE** in the Arduino IDE:

- **BasicRead** — reads digital buttons and analog sticks, prints to Serial at 115200 baud.
- **FullFeatures** — demonstrates pressure values, rumble motor control, edge-detection, and controller identification.

---

## SPI Configuration Details

| Parameter   | Value |
|-------------|-------|
| Mode        | SPI Mode 3 (CPOL=1, CPHA=1) |
| Bit order   | LSB first (achieved via per-byte bit-reversal, as the SAM3X8E only supports MSB-first) |
| Clock       | ≤ 500 kHz (use ≤ 250 kHz for Guitar Hero or problematic wireless adapters) |

---

## Troubleshooting

| Symptom | Likely cause | Fix |
|---------|-------------|-----|
| `PS2X_ERR_NO_CONTROLLER` | Missing pull-up or wiring fault | Add 1–10 kΩ pull-up on DATA (MISO) to 3.3 V |
| `PS2X_ERR_NOT_ACCEPTING` | Controller too slow | Increase `ps2.byteDelayUs` to 16–20 before `begin()` |
| `read()` returns `false` repeatedly | Controller dropped out of analog mode | Happens automatically; `reconfigure()` is called after 1.5 s timeout |
| Analog sticks always read 0x7F | Controller in digital mode | Call `begin()` again; check for power issues |
| Rumble not working | No VMOTOR supply | Provide 6–9 V on PS2 pin 3; share GND with DUE |
| Wrong data on clones | SPI speed too high | Set `ps2.spiClockHz = 250000` before `begin()` |

Enable `#define PS2_DUE_DEBUG` at the top of `PS2Controller_DUE.h` to print every raw command/response packet to the Serial monitor.

---

## Protocol References

- [CuriousInventor PS2 Controller Interface Guide](https://store.curiousinventor.com/guides/PS2)
- [PSX Controller Interface (gamesx.com)](https://gamesx.com/controldata/psxcont/psxcont.htm)

---

## License

GNU General Public License v3.0 or later. See [LICENSE](LICENSE) for details.

# JD CNC MK2 Firmware

Custom [Marlin](https://marlinfw.org/) 2.1 firmware for **JD CNC MK2**, a home-built CNC that cuts foam board with a vibrating needle. It runs on an old 3D printer controller board, so Marlin does the motion, homing, bed leveling and LCD, and a small custom module drives the cutting spindle.

This is a fork of the Marlin 3D printer firmware with the configuration, a spindle (ESC) driver and a few CNC-flavored menu changes added. Everything not listed under [What's different from stock Marlin](#whats-different-from-stock-marlin) is stock Marlin.

## The machine

| | |
|---|---|
| **Controller** | MKS Gen 1.3 (ATmega2560) |
| **Display** | RepRap Discount Full Graphic Smart Controller (LCD + encoder + SD card) |
| **Work area** | 755.5 x 494 mm (X x Y), Z -9 to 32 mm |
| **Motion** | A4988 drivers. X single stepper. **Dual Y steppers with dual Y endstops**, so the gantry squares itself on every homing |
| **Z axis** | Stepper mounted on the tool head, so the frame does not move up and down |
| **Probe / leveling** | BLTouch with Unified Bed Leveling (UBL), mesh loaded from slot 0 |
| **Cutter** | A needle driven up and down by a cam on an RC-plane brushless motor, run by a BLHeli ESC on a servo port |
| **Material** | Foam board sheets cut over a sacrificial buffer sheet |
| **Frame** | 20x20 aluminium extrusion moving parts on a plywood and 2x6 base |
| **Power** | 24 V supply for the board and motors, a 5 A buck converter down to 12 V for the ESC. The BLTouch runs from the ESC's 5 V regulator on the tool head |

## What's different from stock Marlin

- **Machine configuration**: `Marlin/Configuration.h` and `Marlin/Configuration_adv.h` are set up for this machine (no extruders, dual Y with dual endstops, BLTouch + UBL, Z safe homing, MKS Gen 1.3 pins).
- **ESC spindle** (`Marlin/src/feature/esc_spindle.*`): auto-arming, smooth ramping, 0-100% speed, `M3`/`M5` support. See [Spindle control](#spindle-control).
- **LCD**: new **Spindle** menu, and the SD menu reads **Cut from Media** instead of "Print from Media".
- **`M280` on the ESC servo ramps** instead of jumping to the new value, so older G-code that uses `M280 P1 S...` still works.

## Spindle control

The spindle ESC is on servo index 1 (`ESC_SERVO_NR`). The BLTouch stays on servo 0.

**Arming happens automatically.** At boot the firmware starts sending the idle pulse and, after `ESC_ARM_TIME_MS`, accepts speed commands. You do not need to send any arming G-code. Speed commands that arrive before the ESC is armed are refused with `ESC not armed yet` (G-code waits for arming instead of failing).

**Speed is a percentage.** 0% is the idle pulse (stopped). 1-100% maps in a straight line from `ESC_START_US` to `ESC_MAX_US`. Every change ramps at `ESC_RAMP_UP_US_PER_S` / `ESC_RAMP_DOWN_US_PER_S`, and aborting a cut from the LCD ramps the spindle down.

### G-code

| Command | Action |
|---|---|
| `M3 S<0-100>` | Spindle on at that percentage. Ramps, and waits until the speed is reached before the next line runs |
| `M3` | Spindle on at the last speed used (or `ESC_DEFAULT_PERCENT` the first time) |
| `M3 U<us>` | Spindle on at a raw pulse width in microseconds (useful for tuning) |
| `M4` | Same as `M3` (the ESC only turns one direction) |
| `M5` | Spindle off, ramps down |
| `M280 P1 S<angle or us>` | Also ramps. Values under 544 are treated as an angle (0-180), larger values as microseconds |

### LCD

**Main Menu > Spindle**

- **Arm ESC**: drops straight to idle and re-runs the arm timer. Only needed to recover (for example after power cycling just the ESC).
- **Speed %**: 0-100. The spindle follows as you turn the knob, with the ramp. 0 stops it.

### Tuning (`Configuration_adv.h`)

| Setting | Meaning |
|---|---|
| `ESC_IDLE_US` | Pulse for 0% (stopped and armed). Default 1000 |
| `ESC_START_US` | Pulse for 1%. Raise or lower until 1% just turns the motor. Default 1100 |
| `ESC_MAX_US` | Pulse for 100%. Lower it to cap top speed. Default 2000 |
| `ESC_ARM_TIME_MS` | Idle time before speed commands are accepted |
| `ESC_RAMP_UP_US_PER_S` / `ESC_RAMP_DOWN_US_PER_S` | Ramp rates. Lower = gentler |
| `ESC_DEFAULT_PERCENT` | Speed for `M3` with no `S` before anything has run |

> **Never command full throttle while the ESC is arming.** BLHeli_S ESCs treat 100% during arming as the start of throttle calibration. The firmware only sends the idle pulse until the ESC is armed.

## Example cut program

```gcode
G21                 ; millimetres
G90                 ; absolute positioning
G28                 ; home all axes (Y squares itself with the dual endstops)
G29 L0              ; load the UBL mesh from slot 0
G29 A               ; turn UBL on
M3 S60              ; spindle on at 60%, waits for the ramp
G1 Z18 F720         ; raise to travel height
; ... cutting moves ...
G1 Z10
G28 X Y
M5                  ; spindle off, ramps down
```

## Building and flashing

The project builds with [PlatformIO](https://platformio.org/) (VS Code extension or CLI). The default environment is `mega2560`.

```sh
pio run                  # build
pio run -t upload        # build and flash over USB
```

The serial console is 250000 baud. After a reboot, Marlin prints why it restarted: `PowerUp`, `External Reset`, `Brown out Reset` or `Watchdog Reset`. If the board ever resets on its own while cutting, that line is the first clue.

## Repository layout

| Path | Contents |
|---|---|
| `Marlin/Configuration.h`, `Configuration_adv.h` | Machine configuration, including the ESC spindle settings |
| `Marlin/src/feature/esc_spindle.*`, `esc_ramp.h` | ESC spindle driver (arming, ramp, `M3`/`M5`) |
| `Marlin/src/lcd/menu/menu_esc_spindle.cpp` | LCD Spindle menu |
| `Marlin/src/gcode/control/M280.cpp` | `M280` routes the ESC servo through the ramp |
| `Marlin/src/MarlinCore.cpp` | Boot init, ramp tick, abort/kill hooks |
| everything else | Stock Marlin 2.1 |

## License and credits

Marlin is licensed under GPL-3.0 (see [LICENSE](LICENSE)). This project is built on the work of the [Marlin contributors](https://github.com/MarlinFirmware/Marlin/graphs/contributors) and keeps the same license. Upstream documentation lives at [marlinfw.org](https://marlinfw.org/).

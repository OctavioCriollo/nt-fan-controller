# Hardware — NT-IoT Board v3.x

The NT FAN Controller runs on the **NT-IoT Board** (Network Telemetrix), a
multipurpose plug-and-play IoT PCB built around an ESP32 module (NodeMCU-32S
footprint). This page explains what each connector does *in this firmware*.
Pin definitions live in [`include/IoT-NT.h`](../include/IoT-NT.h).

## Power

- **−48 VDC** (telecom plant) or **+5 VDC** input — only one at a time, chosen
  with the board's power-selector pins.
- The −48 V input has reverse-polarity and short-circuit protection.
- Fan ports are fused (5–6 A) and switch the 48 V fans directly.

## Pin map and use in this firmware

| Function | Macro | GPIO | Used for |
| --- | --- | --- | --- |
| Fan 1 PWM | `PWM_FAN_1` | 13 | Speed command, 10 kHz, 10-bit |
| Fan 2 PWM | `PWM_FAN_2` | 14 | Speed command, 10 kHz, 10-bit |
| Fan 1 tach | `TACH_FAN_1` | 2 | RPM feedback (interrupt, falling edge) |
| Fan 2 tach | `TACH_FAN_2` | 12 | RPM feedback (interrupt, falling edge) — see *GPIO12 note* |
| Relay OUT1 | `RELAY_OUT_1` | 17 | Alarm output (default: door) |
| Relay OUT2 | `RELAY_OUT_2` | 16 | Alarm output (default: fans) |
| Relay OUT3 | `RELAY_OUT_3` | 4 | Alarm output (default: temperature) |
| Relay OUT4 | `RELAY_OUT_4` | 15 | Spare (assignable) |
| Digital IN1 | `IN_1` | 32 | **Cabinet door switch** |
| Digital IN2–IN4 | `IN_2`…`IN_4` | 33, 25, 26 | Free |
| Analog AN1–AN4 | `AN_1`…`AN_4` | 36, 39, 34, 35 | Free (ADC1, input-only pins) |
| 1-Wire | `ONE_WIRE_PIN` | 27 | **DS18B20** cabinet temperature |
| I²C SDA / SCL | `I2C_SDA_PIN` / `I2C_SCL_PIN` | 21 / 22 | BME280 driver ready (dormant) |
| BOOT button | — | 0 | **Factory reset** (hold 10 s while running) |

## Inputs

### Temperature — DS18B20 (1-Wire, GPIO27)

- Read every control cycle at 10-bit resolution.
- The sensor's ROM address is re-acquired automatically if it stops answering,
  so a probe that was missing at boot or is hot-swapped is picked up without a
  reboot.
- Invalid readings (disconnected, `−127 °C`, outside −55…125 °C) become `NAN`
  and trigger the thermal failsafe (fans 100 %).

### Door switch (IN1, GPIO32)

- Configured with the internal **pull-up**: the input reads HIGH when the
  contact is *open*. The firmware treats HIGH as **door open**.
- Consequence: a disconnected or cut door-switch cable also reads as *open*,
  which raises the door alarm **and stops the fans** (design decision, see
  [architecture.md](architecture.md#design-decisions)). On a bench without a
  door switch, bridge IN1 to GND to simulate a closed door.

### Fan tachometers (GPIO2, GPIO12)

- Each fan's tach output (opto-isolated on board v3.2) is
  counted by an interrupt routine (IRAM, protected by a critical section so no
  pulse is lost between reading and clearing the counter).
- RPM = pulses × 60 000 / (pulses-per-revolution × elapsed ms). The firmware
  assumes **2 pulses per revolution** (typical DC fan; check the fan datasheet
  and adjust `fan_pulses_per_rev` if needed).

### GPIO12 note (board v3.x)

GPIO12 is an ESP32 **strapping pin**: its level at reset selects the flash
voltage. If FAN2's tach line happens to be HIGH at the moment of reset, a
module with 3.3 V flash may fail to boot. The board revision after v3.x moves
the tach away from strapping pins. For v3.x units going to the field, either
add a pull-down on GPIO12 or burn the flash-voltage eFuse once per module
(`espefuse.py set_flash_voltage 3.3V`) so GPIO12 is ignored at boot.

## Outputs

### Fan PWM (GPIO13, GPIO14)

- LEDC peripheral, **10 kHz, 10-bit** resolution (0…1023), both fans driven
  with the same duty. The duty is applied with fractional precision (65.97 %
  is applied as 65.97 %, not rounded down to 65 %).

### Relays OUT1–OUT4 (GPIO17, 16, 4, 15)

- NC/COM/NO contacts (ULN2003 relay driver on board v3.2).
- Any of the three alarms — **temperature**, **door**, **fans** — can be mapped
  to any relay from the dashboard (Control tab); a signal can only drive one
  relay (mutual exclusion). Relays left free, or freed by a re-mapping, are
  driven LOW.
- Default mapping: OUT1 = door, OUT2 = fans, OUT3 = temperature, OUT4 = free.
- **Polarity:** temperature and door relays are energised *during* the alarm.
  The **fan relay is inverted** — energised while the fans are fine — so a
  powered-off controller, a crashed firmware or a cut wire is seen by the site's
  alarm panel as a fan alarm (fail-safe).

## BOOT button — factory reset (GPIO0)

Hold the module's **BOOT** button for **10 seconds while the firmware is
running**. All saved settings are erased and the device reboots with factory
defaults (see [security.md](security.md#factory-reset)). Releasing earlier
cancels. Do **not** hold it while powering on or resetting: at power-up GPIO0
low selects the ESP32 ROM download mode (used for USB flashing) instead of the
firmware.

## Unused hardware (available)

Digital IN2–IN4, analog AN1–AN4, the SPI port, Bluetooth and the spare relay
OUT4 are free for future features. The BME280 (temperature, humidity, pressure)
driver is implemented and wakes up automatically when a sensor is connected to
the I²C port.

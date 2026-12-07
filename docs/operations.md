# Operations

Building, installing, updating and troubleshooting the NT FAN Controller.

## Build

Requirements: [PlatformIO](https://platformio.org/) (CLI or VS Code extension).
The project uses the **pioarduino** platform (Arduino core 3.x / ESP-IDF 5.x),
board `nodemcu-32s`.

```bash
cp include/secrets.h.example include/secrets.h   # edit: first-boot WiFi/MQTT defaults
pio run                                          # build
pio run -t upload                                # flash over USB (first time)
pio device monitor                               # serial log, 115200 baud
```

`secrets.h` is git-ignored. Its values are only first-boot defaults: once
settings are saved from the portal, NVS takes precedence.

## Installing a device on site

The usual commissioning path, with the device powered in the cabinet:

1. **Power up.** If the site WiFi is not configured yet (or unreachable), the
   board raises its rescue access point **`NT-FAN-XXXX`** after ~10 s.
2. **Join the AP** with a phone or laptop (password `ntfan-setup` on a factory
   device) and open `http://192.168.4.1`. Log in as `admin` (`ntfan-admin`).
3. **Device → Security:** set your own portal password and, if desired, the AP
   SSID/password (they must differ). *Save and Restart*, then rejoin the AP
   (with the new AP password if you changed it) and log in with the new portal
   password.
4. **Device → Device Info:** operator, city, site/RBS, subsystem and time zone
   (these build the MQTT topics). *Save and Restart*.
5. **Network → MQTT Setup:** broker, port, credentials, publish interval and,
   for a non-Let's-Encrypt broker, its CA certificate. *Save and Restart*.
6. **Network → WiFi Client Setup:** the site WiFi. *Save and Restart* — the
   board joins the site network and drops the AP.
7. **On the site network** open `http://fan-controller.local` (or the IP). Check
   the Network pills (WiFi and MQTT *Online*) and the broker (client
   `<site>-<MAC>` connected, telemetry arriving).
8. **Telemetry / Control:** set the temperature thresholds, the hysteresis, the
   fan curve and the relay mapping to the site's alarm wiring. These apply live.
9. Verify the alarms end-to-end: open the door (door relay), stop a fan (fan
   relay), unplug the probe (fans to 100 %, temperature alarm).

Tip: reserve the board's IP for its MAC in the site router (DHCP reservation) so
the address never changes — `.local` names do not resolve on many Android
phones.

## Updating firmware

- **CI:** every push to `main` builds the firmware on GitHub Actions (artifact
  `firmware`). Pushing a tag `v*` publishes a **Release** with
  `fan-controller-<tag>.bin`.
- **Over the air:** Device → Firmware OTA → choose the `.bin` → *Save and
  Restart*. Progress and result are shown; the page reconnects after the reboot.
  Settings in NVS are preserved.
- **Over USB:** `pio run -t upload` (also preserves NVS).

## Factory reset

Hold the ESP32 module's **BOOT** button for **10 s while the device is
running** (the serial log announces the countdown; releasing cancels). Every
setting returns to factory values. Do not hold BOOT while powering on: that
enters the USB flashing mode instead.

## Reading the serial log

At 115200 baud the device prints, every control cycle, the cabinet state
(door, temperature, fan status, RPM, PWM) and, at each publish, the topic and
the JSON sent. Useful lines:

| Line | Meaning |
| --- | --- |
| `Connecting to WiFi.. SUSSCEFUL!!!` | Joined the site network |
| `AP RESCUE MODE: SSID NT-FAN-XXXX …` | Could not join; rescue AP up |
| `STA link recovered, leaving AP rescue` | Site WiFi back; AP dropped |
| `Connecting to MQTT broker... SUSSCEFUL!!!` | MQTT/TLS session established |
| `NO CONNECTED!, Error: n` | MQTT refused (see [mqtt.md](mqtt.md#troubleshooting)) |
| `SENT MESSAGE (ok)` | Telemetry published |
| `RECEIVED MESSAGE` | A message arrived on `/control` |
| `SECURITY: factory portal password in use …` | Reminder at boot |
| `BOOT held: factory reset in 10 s …` | BOOT button pressed |
| `DS18B20 NOT FOUND: degraded boot` | Probe missing at boot (fans 100 %) |

## Troubleshooting

| Symptom | Cause and fix |
| --- | --- |
| `fan-controller.local` does not open | Android often ignores `.local` → use the IP. Also check the device is powered and on the same network. |
| Board raises `NT-FAN-XXXX` | It cannot join the site WiFi: wrong SSID/password or router down. Fix it in Network → WiFi Client Setup via the AP. While in rescue it retries the site network every 3 min. |
| MQTT pill *Offline* | Broker unreachable, wrong credentials/ACL or CA. See the serial error code. |
| MQTT comes back slowly after a broker restart | Reconnect happens at the next publish tick (up to one *Publish interval*). |
| Fans at 0 % although it is hot | The door input reads *open* (no door switch connected, or cable cut). Bridge IN1–GND on the bench. |
| Fans at 100 % and `Sensor Failure` | Temperature probe disconnected or faulty (thermal failsafe). |
| `Fan Stopped` alarm | A fan is commanded to run but reports 0 RPM: fan, wiring or tach line. |
| Board does not boot after a reset with fans connected (v3.x) | GPIO12 strapping issue — see [hardware.md](hardware.md#gpio12-note-board-v3x). |
| Portal password lost | Factory reset with the BOOT button. |

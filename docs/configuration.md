# Configuration

Every operating parameter of the NT FAN Controller can be changed from the web
portal and is stored in the ESP32's non-volatile storage (NVS, namespace
`fanctl`). Nothing needs a recompile in the field.

## Where values come from

1. **First boot (blank NVS):** WiFi and MQTT values come from the compile-time
   file `include/secrets.h` (copy of `secrets.h.example`, never committed). The
   portal and rescue-AP passwords start at their public factory values (see
   [security.md](security.md)). Everything else uses the defaults below.
2. **After the first save from the portal:** NVS wins, across reboots and
   firmware updates (OTA or USB). `secrets.h` is then only a fallback.
3. **Factory reset** (BOOT button, 10 s): NVS is erased and step 1 applies again.

Every value is validated when saved *and* when loaded, so a malformed request or
a corrupted NVS entry is replaced by a safe default rather than breaking
cooling.

## Applying changes

- **Live** — the control task reads the value every second; the change is
  effective immediately, no reboot.
- **Reboot** — saved immediately; the device restarts ~2 s later to apply it.
- **Next connect** — used the next time the MQTT/TLS session is established.

## Control (Telemetry and Control tabs)

| Setting | Portal | Default | Valid range | Applies |
| --- | --- | --- | --- | --- |
| Low temperature threshold | Telemetry → thresholds | 24.0 °C | −20…100 °C, finite, < High | Live |
| High temperature threshold | Telemetry → thresholds | 43.0 °C | −20…100 °C, finite, > Low | Live |
| Alarm reset band (hysteresis) `n` | Telemetry → hysteresis editor | 3.0 °C | 0 … 20 % of (High − Low) | Live |
| PWM curve floor `n` | Control → tap a fan gauge | 0.10 | 0 … 1 | Live |
| PWM curve exponent `p` | Control → tap a fan gauge | 1.0 | 1 … 10 | Live |
| General fan-alarm logic | Telemetry → tap the general fan-alarm light | FAN1 **OR** FAN2 | OR, AND, FAN1 only, FAN2 only | Live |
| Relay mapping OUT1–OUT4 | Control → Output Relays | door, fans, temperature, free | each alarm on at most one relay | Live |

Notes:

- Changing the thresholds re-clamps the hysteresis band if it no longer fits in
  20 % of the new range.
- The PWM curve is shared by both fans. `n = 0` lets the fans stop completely
  below the Low threshold; `p = 1` is a straight line, `p = 2` a parabola.

## Network (Network tab)

| Setting | Portal | Default | Valid range | Applies |
| --- | --- | --- | --- | --- |
| WiFi SSID / password | WiFi Client Setup | `secrets.h` | password: empty = keep current | Reboot |
| MQTT server / port | MQTT Setup | `secrets.h` (port 8883) | port 1…65535 | Reboot |
| MQTT user / password | MQTT Setup | `secrets.h` | password: empty = keep current | Reboot |
| Publish interval | MQTT Setup | every 1 s | 1, 2, 5, 10, 30 s; 1, 2, 5 min | Reboot |
| CA certificate | MQTT Setup → CA Certificate | built-in ISRG Root X1 (Let's Encrypt) | PEM, ≤ 3 KB; *Factory CA* restores the built-in one | Next connect |

The client ID and the publish/subscribe topics are shown read-only in MQTT
Setup: they are derived from the device identity (below) and the MAC. See
[mqtt.md](mqtt.md).

## Device (Device tab)

| Setting | Portal | Default | Valid range | Applies |
| --- | --- | --- | --- | --- |
| Operator | Device Info | Claro | Claro, CNT, Tigo | Reboot |
| City | Device Info | Guayaquil | free text (≤ 23 chars) | Reboot |
| Site / RBS | Device Info | RBS-000 | free text (≤ 23 chars) | Reboot |
| Subsystem | Device Info | Power | Power, Generador, Baterias, Seguridad | Reboot |
| Time zone | Device Info | UTC−5 (Guayaquil / Bogotá) | UTC−6 … UTC+1 presets, no DST | Reboot |
| Portal password (user `admin`) | Security → Portal Login | `ntfan-admin` (factory) | 8…63 printable chars, ≠ AP password | Reboot |
| Rescue AP SSID | Security → WiFi AP Setup | `NT-FAN-XXXX` (MAC tail) | ≤ 32 printable chars | Reboot |
| Rescue AP password | Security → WiFi AP Setup | `ntfan-setup` (factory) | 8…63 printable chars, WPA2, ≠ portal password | Reboot |

Operator, city, site and subsystem build the MQTT topic hierarchy; they are
stored as typed and lower-cased only inside topics.

## Fixed in firmware (compile time)

| Parameter | Value | Where |
| --- | --- | --- |
| Control cycle | 1 s | control task |
| PWM frequency / resolution | 10 kHz / 10-bit | `pwm_freq`, `pwm_resolution` |
| Tach pulses per revolution | 2 | `fan_pulses_per_rev` |
| WiFi association window at boot | ~10 s | `WIFI_BOOT_ATTEMPTS` |
| STA retry while in rescue AP | 3 min | `AP_RESCUE_RETRY_MS` |
| MQTT reconnect back-off | 15 s | `MQTT_RETRY_MS` |
| MQTT keepalive / buffer | 15 s / 2 KB | PubSubClient default / `mqtt-NT.h` |
| TLS handshake timeout | 10 s | `setHandshakeTimeout` |
| Loop watchdog | 30 s | `esp_task_wdt` |
| SNTP server | `pool.ntp.org` | `NTP_SERVER` |
| mDNS name | `fan-controller.local` | `webPortal.begin()` |
| Factory reset hold time | 10 s | `FACTORY_RESET_MS` |

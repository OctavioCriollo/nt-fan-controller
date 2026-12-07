# Changelog

All notable user-facing changes to the NT FAN Controller firmware.
Format inspired by [Keep a Changelog](https://keepachangelog.com/);
versions follow the `v*` release tags (each tag publishes a flashable
`.bin` on the Releases page).

## [Unreleased]

### Changed — ⚠️ BREAKING
- **Telemetry topic suffix renamed:** the device now publishes to
  `<operator>/<city>/<site>-<mac>/<subsystem>/telemetry` (was
  `/telemetria`). Broker authorization rules and subscriber wildcards must
  be updated to match. `/control` is unchanged.

### Added
- **Publish interval** (MQTT Setup): dropdown presets from 1 s to 5 min for
  the MQTT publish cadence, NVS-persisted (default 1 s = previous behavior).
- **CA Certificate upload** (MQTT Setup): load your broker's CA from a file
  (Choose File), stored in NVS and applied on the next reconnect; a
  Factory CA button restores the built-in Let's Encrypt root. Brokers with
  a non-Let's Encrypt chain no longer require a reflash.
- **Configurable PWM curve**: power-law `n + (1−n)·xᵖ` edited by dragging
  two points on a live graph (tap a FAN gauge in Control); live FAN1/FAN2
  radial gauges colored by duty.
- **Configurable temperature hysteresis**: draggable alarm reset band
  (Schmitt trigger) beside the High Temp threshold.
- **Configurable relay mapping** (OUT1–4 → temp/door/fan alarms, mutual
  exclusion) and **fan-alarm logic** (OR / AND / single fan).
- **BME280 driver** (I2C temperature/humidity/pressure) — ready, dormant
  until a sensor is connected.
- Tab persistence across reloads; OTA upload progress with inline result.
- **Documentation set** in `docs/`: architecture, hardware, configuration,
  web portal & HTTP API, MQTT (payload field reference, broker setup),
  security and operations (commissioning, OTA, troubleshooting). README
  telemetry sample corrected to the real payload schema; Network and Device
  screenshots refreshed.
- **Network status indicators**: WiFi Setup and MQTT Setup show a live
  Online / Offline / Rescue AP pill plus a status line (signal and IP, AP
  address, broker state), driven by the existing 2 s status poll.

### Security
- **Device → Security card**: portal login (moved out of Device Info) and
  **WiFi AP Setup** — the rescue AP now has its own SSID/password, no longer
  the portal password. Passwords 8–63 printable characters; the AP password
  must differ from the portal password.
- **Factory credentials** (public, manual-documented): AP `NT-FAN-XXXX`
  (MAC tail) / `ntfan-setup`, portal `admin` / `ntfan-admin`. While a factory
  password is in use the portal shows a reminder; changing them is
  *temporarily optional* during the test campaign (forced first-login change
  to be re-enabled before field deployment). Devices on the pre-6.1 portal
  default are flagged too.
- **Factory reset**: hold BOOT 10 s while running.
- Network: "WiFi Setup" renamed **WiFi Client Setup** (it always configures
  the router the device joins, in both modes).
- NVS strings are HTML-escaped in the portal; portal password buffer
  enlarged to 63 chars (a valid long password was silently truncated).
- Portal POSTs (config, relays, reboot, OTA upload chunks) reject requests
  whose `Origin` is not the device itself (CSRF guard; 403).
- `/api/status` now requires the portal login (it exposed door state and
  site identity).
- Input validation: MQTT port 1–65535; temperature thresholds must be finite
  and within −20..100 °C (API and NVS load).

### Fixed
- **MQTT session drops with Publish interval ≥ 30 s**: the client loop ran
  only at publish time, so the keepalive ping was never sent and the broker
  closed the session between publishes; every other publish reconnected and
  one could be written to an already-closed socket. The loop now runs every
  pass (verified on hardware: 0 reconnects at 1 min; `/control` messages are
  delivered immediately).
- PWM duty applied with float precision (Arduino `map()` truncated it to
  1 % steps, so 65.97 % ran as 65 %).
- TLS handshake capped at 10 s (core default 120 s exceeded the 30 s
  watchdog and could cause reboot loops against a stalled broker).
- Offline detection now shows within ~5–7 s (bounded requests, no more
  minute-long TCP hangs) and no longer flaps on reconnect.
- Intermittent blank dashboard on reload (portal now streamed chunked with
  a size-tracking reserve).
- Touch UX: no stray tap-highlight rectangles, taps no longer land on the
  neighboring element (the 2 s refresh updates data only, never layout),
  no reload flicker (snapshot restore).
- Tachometer pulse counter guarded with a critical section (no lost edges).
- Full English UI, including API error messages (config values such as the
  subsystem list remain user data).

## [6.0.0] — 2026-07-04
End-to-end modernization: pioarduino platform (Arduino core 3.x /
ESP-IDF 5.x), real TLS validation (ISRG Root X1), NVS runtime config with
web portal + browser OTA, dedicated FreeRTOS control task decoupled from
networking, thermal failsafe, AP rescue mode with auto STA recovery,
SNTP timestamps, CI builds + tagged releases.

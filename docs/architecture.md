# Architecture

How the NT FAN Controller firmware works inside, and why it is built this way.
For the hardware side see [hardware.md](hardware.md); for every tunable value see
[configuration.md](configuration.md).

## The big picture

The controller has one job that must never stop — keep the cabinet cool — and
several jobs that may fail without consequence for that first one: talk to the
network, publish telemetry, serve the dashboard. The firmware is split along
exactly that line.

```
                 ┌───────────────────────────── ESP32 (dual core) ─────────────────────────────┐
 DS18B20 ──1-Wire──►│  CONTROL TASK  (core 1, prio 2, every 1 s)                                 │
 Door switch ──GPIO─►│   read temp → fan curve / failsafe → hysteresis alarm → door override    ├──PWM──► Fan 1/2
 Tach 1/2 ──ISR────►│   → RPM + fan alarms → relay router                                        ├──GPIO─► Relays OUT1-4
                 │            │ shared state (stateMutex for snapshots)                          │
                 │            ▼                                                                    │
                 │  LOOP TASK (Arduino loop)            ASYNC_TCP TASK (web server)               │
                 │   WiFi / AP rescue, BOOT reset        portal page, /api/* endpoints            │
                 │   publish tick → MQTT/TLS             reads cached state, never touches I/O   │
                 │   MQTT keepalive + /control           writes config → NVS                       │
                 └─────────────────────────────────────────────────────────────────────────────┘
```

- **Control task** — a dedicated FreeRTOS task pinned to core 1. It owns every
  sensor read and every output write. Nothing it does depends on WiFi, MQTT or
  the web server, so a network outage, a slow TLS handshake or a browser hammering
  the portal can never stall thermal regulation.
- **Loop task** (the Arduino `loop()`) — networking: WiFi supervision, the AP
  rescue mode, the MQTT session and the periodic telemetry publish. It also polls
  the BOOT button for the factory reset.
- **Async web server** (`ESPAsyncWebServer` on its own task) — serves the
  dashboard and the JSON API. Handlers only read cached values (e.g. the last
  temperature the control task measured) so a page refresh never triggers a slow
  1-Wire conversion.

## Boot sequence

1. Serial at 115200 baud; BOOT button configured as input.
2. **Configuration** loaded from NVS (`Preferences`, namespace `fanctl`). On a
   blank device the compile-time defaults from `include/secrets.h` are used for
   WiFi/MQTT, and the public factory credentials for the portal and the rescue
   AP. Every loaded value is sanity-checked (ranges, finite numbers) so a corrupt
   NVS entry can never disable cooling.
3. **WiFi** association, up to ~10 s.
   - **Joined:** set the broker CA, start SNTP and wait up to 8 s for a valid
     clock (TLS certificate dates need it), connect to MQTT, subscribe to the
     control topic and publish a plain-text `Hello I am <client-id>` on the
     telemetry topic.
   - **Not joined:** start the **rescue access point** (`NT-FAN-XXXX`) in
     `WIFI_AP_STA` mode, so the portal is reachable at `http://192.168.4.1`
     while the station keeps retrying the configured network in the background.
4. Outputs to a **safe state**: relay mapping applied, both fans at 100 %.
5. **Temperature sensor** detection, up to 10 attempts. If the DS18B20 is
   missing the boot continues in *degraded* mode (fans stay at 100 %, the
   failure is reported) instead of hanging.
6. Hardware **watchdog** (30 s) armed for the loop task, state mutex created,
   control task started, web portal and mDNS (`fan-controller.local`) started,
   tachometer interrupts attached.

## The control cycle (every second)

1. **Temperature.** `readTemperature()` returns a real value or `NAN` — never a
   stale "last good" value. A disconnected probe, the `-127 °C` sentinel or a
   value outside the DS18B20 range (−55…125 °C) are all `NAN`.
2. **Fan speed.** With a valid reading, both fans follow the power-law curve
   `PWM = 100 % · (n + (1 − n) · xᵖ)` between the Low and High thresholds (see the
   README for the math). With `NAN`, both fans go to **100 %** (thermal
   failsafe) and the sensor reports `Sensor Failure`.
3. **High-temperature alarm.** A Schmitt trigger: it trips above `HIGH_T` and
   only resets below `HIGH_T − n` (the reset band, max 20 % of the range). The
   intermediate state is reported as `Temperature decreasing`.
4. **Door.** If the cabinet door is open, both fans are commanded to 0 %. This
   is a deliberate **design decision** of this product (fans stop while a
   technician works in the open cabinet). See *Design decisions* below.
5. **Fans' health.** RPM is computed from the pulses counted by interrupts since
   the previous cycle. A fan is in alarm only if it is *commanded to spin* and
   reads 0 RPM — a fan intentionally off (door open, cold) never false-alarms.
   The general fan alarm combines both fans with a configurable logic (OR, AND,
   FAN1 only, FAN2 only).
6. **Relay router.** Each alarm (temperature, door, fans) drives the relay it is
   mapped to. The fan-alarm relay is **inverted** (energised while the fans are
   OK), so a dead controller or a cut wire reads as an alarm on the site's
   alarm panel.

The control task reads thresholds, curve, hysteresis, fan logic and relay map
straight from the configuration every cycle, which is why those settings apply
live from the dashboard without a reboot.

## Sampling model

The controller is a **sampled system**: inputs are acquired once per control
cycle (1 s). Everything derived from them — fan speed, alarms, relays — is
computed in the same cycle, so the reaction to a new sample is immediate; the
worst-case *detection* latency of a change is one cycle. Telemetry is a
separate, slower rate (the **Publish interval**, 1 s … 5 min): it decides how
often the broker hears about the state, not how fast the device reacts.

## Networking loop

- **Publish tick** (every *Publish interval*): take a snapshot of the whole
  device under the state mutex, release the mutex, then publish over MQTT/TLS.
  Network I/O never happens while holding the mutex, so a slow broker cannot
  block the control task.
- **MQTT session maintenance runs on every pass of `loop()`**: it sends the
  keepalive ping (15 s) and delivers `/control` messages. (Before v6.1 it only
  ran at publish time, so with intervals ≥ 30 s the broker dropped the session
  between publishes.)
- **Reconnect** after a lost session happens at the next publish tick, at most
  every 15 s. With long publish intervals this means a reconnect can take up to
  one interval; making it independent of the interval is planned (see
  *Known limitations*).
- **TLS handshake** capped at 10 s so a stalled broker cannot trip the 30 s
  watchdog.
- **AP rescue recovery:** while in rescue mode the station retries every 3 min;
  when it associates, the AP is shut down and normal networking resumes.

## Failure handling

| Failure | What the controller does |
| --- | --- |
| Temperature probe lost / invalid | Fans 100 %, `Sensor Failure`, alarm relay fires |
| WiFi lost | Control unaffected; reconnects in the background |
| WiFi unreachable at boot | Rescue AP `NT-FAN-XXXX` + background STA retries |
| Broker down / rejected | Retries with 15 s back-off (no heap churn) |
| Broker accepts TCP but stalls TLS | Handshake aborted after 10 s |
| Loop task hangs | Watchdog reboot after 30 s (fans start at 100 %) |
| Corrupt or out-of-range saved setting | Replaced by a safe default at load |
| Lost portal password | Hold BOOT 10 s → factory defaults |

## Memory budget

| Item | Size | Notes |
| --- | --- | --- |
| Firmware image | ~1.36 MB | 69 % of the app partition (OTA-capable layout) |
| Static RAM | ~58 KB | 18 % |
| Dashboard page | ~60 KB in flash | Built into a pre-reserved heap string and streamed in chunks, so a fragmented heap never yields a blank page |
| Telemetry document | ~1.8 KB | MQTT buffer is 2 KB: adding sensors requires raising the buffer (the firmware refuses to publish a truncated document) |

## Design decisions

- **Door open ⇒ fans at 0 %**, even above `HIGH_T` or with a failed sensor.
  Intentional for this deployment; a broken door-switch wire reads as *open*
  (pull-up input), so a field installation must use a reliable contact. Other
  products built on this code may choose a thermal override instead.
- **Factory credentials are public** (like networking gear) and changing them is
  *temporarily optional* during the test campaign; the portal shows a reminder.
  A forced first-login change will be re-enabled before field deployment. See
  [security.md](security.md).
- **No filesystem**: the dashboard lives in flash (PROGMEM) as a single page with
  no external assets, so the device works fully offline and in the rescue AP.

## Known limitations

- MQTT reconnect waits for the next publish tick (up to one *Publish interval*).
- `/control` messages are received and logged but not acted upon yet — the topic
  is reserved for future remote commands.
- The MQTT buffer (2 KB) leaves ~250 bytes of margin over today's telemetry.
- Board revision v3.x routes FAN2's tachometer to GPIO12, a boot-strapping pin
  (see [hardware.md](hardware.md)).

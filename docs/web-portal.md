# Web portal & HTTP API

The dashboard is a single self-contained page served by the ESP32 itself — no
filesystem, no CDN, no external fonts — so it works on a site LAN with no
internet and in the rescue access point.

## Access

| Situation | Address |
| --- | --- |
| Device on the site WiFi | `http://<device-ip>/` or `http://fan-controller.local/` |
| Device in rescue AP (`NT-FAN-XXXX`) | `http://192.168.4.1/` |

- Login: HTTP Basic, user **`admin`**, the portal password (factory
  `ntfan-admin`, change it in Device → Security).
- `.local` names use mDNS. Windows, macOS, iOS and Linux resolve them; many
  **Android** browsers do not — use the IP. A DHCP reservation for the board's
  MAC on the site router makes the IP permanent.
- The page and every API endpoint require the login. The browser caches it, so
  the dashboard's background requests reuse it transparently.

## How the page stays live (and light)

- The page is generated once per load (identity, settings and options are filled
  in on the device) and streamed in chunks.
- Every **2 s** the browser polls `GET /api/status` (~400 bytes of JSON) and
  updates only the values that changed. The layout itself is never redrawn, so
  touches never land on a moving element and the ESP32 does almost no work per
  refresh.
- **Online / Offline** (header): each poll is bounded to 2.5 s; two consecutive
  failures flip the badge to *Offline* (~5–7 s after the device disappears).
  Only one poll is in flight at a time.
- On reload the last values are restored instantly from the browser session
  while the first poll is on its way (no flicker).
- The last open tab is remembered across reloads and reboots.

## Tabs

The approved [Dimple V4](ui/dimple-v4.md) menu uses six SVG icons, a luminous selection indicator and a width-aware animated notch. All animation runs locally in the browser; no extra HTTP calls. The saved tab and status polling are preserved.

### Telemetry

- Cabinet temperature with a history sparkline and level colours.
- Two separate badges: **sensor health** (OK / FAILURE) and **temperature level**
  (OK / LOW / HIGH). A dead probe is never shown as "temperature OK".
- Low / High thresholds (applied live) and the **hysteresis editor** (drag the
  reset band next to the High threshold).
- Per-fan RPM and alarm, the general fan alarm (tap it to choose OR / AND /
  single-fan logic), door state, WiFi signal, uptime.

### Control

- **Fan PWM gauges** (both fans). Tap a gauge to open the **curve editor**: drag
  two points on a live graph to set the floor `n` and exponent `p`.
- **Output Relays**: tap OUT1–OUT4 to assign temperature, door or fan alarm;
  an alarm already used by another relay is disabled (mutual exclusion).

### Alarms

Read-only summary of existing sensor, temperature, per-fan, general fan and door states, using the same poll. Before the first live status and when offline, alarm values are not presented as live. Existing alarm settings remain in Telemetry and Control.

### Network

- **WiFi Client Setup** — the router network the device joins. Status pill:
  *Online* (with signal and IP), *Offline*, or *Rescue AP* (with the AP
  address). The same card is used in both modes: in rescue mode it is where the
  site WiFi is corrected.
- **MQTT Setup** — broker, port, credentials, publish interval and the broker
  CA certificate (upload a `.pem`, or *Factory CA*). Client ID and topics are
  shown read-only. Status pill: *Online* / *Offline* (with the reason).
- Each card has its own *Save and Restart*.

If the dashboard loses the device, both status pills turn grey instead of
showing a stale green.

### Device

- **Device Info** — operator, city, site, subsystem, time zone, MAC.
- **Security** — portal login and rescue-AP SSID/password (see
  [security.md](security.md)). Shows *Factory*, *Portal default*, *AP default*
  or *Custom*; while the portal password is a factory value a reminder banner
  is shown on every page.
- **Firmware OTA** — upload the `.bin` built by CI; progress and result are
  shown inline and the page reconnects after the reboot.

### AI

Reserved for future functionality; no model, inference or AI control is implemented.

## HTTP API

All endpoints require HTTP Basic auth (`admin` + portal password). All `POST`
endpoints also reject cross-site requests: if the browser sends an `Origin`
header that is not the device itself, the answer is **403** (protection against
a malicious web page using the cached login). Parameters are form-encoded.

| Method & path | Parameters | Effect | Response |
| --- | --- | --- | --- |
| `GET /` | — | Dashboard page | HTML (chunked) |
| `GET /api/status` | — | Live state for the dashboard | JSON (below) |
| `POST /api/thresholds` | `lowTemp`, `highTemp` | Set thresholds (live) | JSON `{ok, lowT, highT, n}` or 400 |
| `POST /api/hysteresis` | `n` | Set reset band (live) | JSON `{ok, n, resetT}` or 400 |
| `POST /api/pwmcurve` | `pwmN`, `pwmP` | Set fan curve (live) | JSON `{ok, pwmN, pwmP}` or 400 |
| `POST /api/fanlogic` | `logic` = 0 OR, 1 AND, 2 FAN1, 3 FAN2 | Fan-alarm logic (live) | JSON or 400 |
| `POST /api/relays` | `r0`…`r3` = 0 free, 1 temp, 2 door, 3 fan | Relay mapping (live) | JSON or 400 |
| `POST /api/config` | any of `wifiSsid`, `wifiPass`, `mqttServer`, `mqttPort`, `mqttUser`, `mqttPass`, `pubSecs`, `mqttOper`, `mqttCity`, `mqttSite`, `mqttSubsys`, `tzOffset`, `lowTemp`, `highTemp` | Save settings, reboot | HTML countdown page |
| `POST /api/cacert` | `pem` (PEM text) or `action=reset` | Custom / factory broker CA | JSON `{ok, custom}` or 400 |
| `POST /api/security` | `webPass`, `apSsid`, `apPass` (empty = keep) | Credentials, reboot | JSON `{ok}` or 400 with reason |
| `POST /update` | multipart file `firmware` | OTA flash, reboot | text, 200 / 500 |
| `POST /reboot` | — | Restart | text |

`GET /api/status` fields: `temp`, `pwm1`, `pwm2`, `fan1Rpm`, `fan2Rpm`,
`fan1Alarm`, `fan2Alarm`, `fanAlarm`, `fanGeneral`, `fanLogic`, `door`,
`tempAlarm`, `tempCode`, `relayMap[4]`, `highT`, `lowT`, `rssi`, `uptime`,
`version`, `node`, `mqtt`, `wifi`, `ap`, `ip`.

## Resource notes

The page is ~60 KB in flash and is assembled in a pre-reserved heap buffer at
each load, then streamed in chunks; this keeps peak memory at about one page
size even on a fragmented heap. Animations and charts run in the browser; the
device only answers the 2-second status poll.

# Dimple V4 integration

Baseline: [a049e09](https://github.com/OctavioCriollo/nt-fan-controller/commit/a049e091e45e8b16883924b7a5bde7950cff0cf0), branch [backup/pre-dimple-v4](https://github.com/OctavioCriollo/nt-fan-controller/tree/backup/pre-dimple-v4).

Implements [approved V4](dimple-v4.md) in the firmware portal: same palette, 40 px borderless bulb, outward notch, active solid icon, normalized spring and reduced-motion behaviour. Existing header, authentication, server, telemetry, PWM, relay, MQTT and OTA logic preserved. Six tabs in approved order. Alarms and AI are both reserved pending owner-approved functional specifications. Existing live alarms remain in their original sections. No extra HTTP requests.

## Static checks and resource budget

- PORTAL_HTML before: 64015 UTF-8 bytes; after: 70371; delta: 6356 (6.21 KiB). Under 8 KiB budget; actual flash/heap impact requires build and board measurements.
- C++ server code following raw HTML literal byte-identical; placeholder tokens preserved; HTML IDs unique. JS syntax: passed with mock template substitutions.
- Pending: CI PlatformIO build; browser tests at 320/375/390/414 px, all six tabs, offline, rapid taps, keyboard/reduced motion; hardware heap, OTA and control loop tests per dimple-v4.md. Do not flash production hardware until validated.

## Visual quality audit

Compared against the approved dimple-v4.html: all six outline and solid icon paths match; Bézier notch formula is identical; 40 px bulb, 82 px nav, radial fill, all three glow shadows, label glow and spring constants .085/.74 are unchanged. CSS changes only reset inherited button styles, adapt outer spacing and select Telemetry by default (stored tab takes precedence). No visual-effect quality reduction. Browser rendering and physical-device tests remain pending.

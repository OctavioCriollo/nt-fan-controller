# Dimple V4 integration

Baseline: [a049e09](https://github.com/OctavioCriollo/nt-fan-controller/commit/a049e091e45e8b16883924b7a5bde7950cff0cf0), branch [backup/pre-dimple-v4](https://github.com/OctavioCriollo/nt-fan-controller/tree/backup/pre-dimple-v4).

Implements [approved V4](dimple-v4.md) in the firmware portal: same palette, 40 px borderless bulb, outward notch, active solid icon, normalized spring and reduced-motion behaviour. Existing header, authentication, server, telemetry, PWM, relay, MQTT and OTA logic preserved. Six tabs in approved order. Alarms reuses existing live status read-only; AI is reserved. No extra HTTP requests.

## Static checks and resource budget

- PORTAL_HTML before: 64015 UTF-8 bytes; after: 71400; delta: 7385 (7.21 KiB). Under 8 KiB budget; actual flash/heap impact requires build and board measurements.
- C++ server code following raw HTML literal byte-identical; placeholder tokens preserved; HTML IDs unique. JS syntax: passed with mock template substitutions.
- Pending: CI PlatformIO build; browser tests at 320/375/390/414 px, all six tabs, offline, rapid taps, keyboard/reduced motion; hardware heap, OTA and control loop tests per dimple-v4.md. Do not flash production hardware until validated.

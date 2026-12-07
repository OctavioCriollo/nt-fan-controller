# Dimple V4 — approved FAN Controller navigation

Owner approved 2026-12-07. Visual reference only; no firmware or backend functionality changed.

![Dimple V4 static reference](dimple-v4.svg)

[Interactive HTML/CSS/JS prototype](dimple-v4.html): download and open in a browser. Offline, no external dependencies. Online status is illustrative. Static SVG is a reconstruction, not a screenshot; the HTML is the interactive source of truth.

## Design contract

- Order: Telemetry, Control, Alarms, Network, Device, AI. Preserve the six icon concepts and separate solid active variants. Outline icons based on Lucide; [license](LUCIDE-LICENSE.txt).
- Top navigation; no additional dynamic title, description or counter. 82 px bar, six equal columns, 21 px outline icons, 10 px labels (8.5 on narrow screens).
- Borderless 40 px light at top 8 px, white core with cyan glow, 22 px solid icon. Active outline icon disappears; illuminated text remains.
- Open, outward-flaring notch, upper shoulders y=18, up to 49 px spread each side, soft Bézier slopes, basin near y=52. Width-aware geometry. Glow illuminates bar and text.
- Movement: normalized x; target=(index+.5)/6; v=(v+(target-x)*.085)*.74. requestAnimationFrame stops at displacement and velocity <.0002. Notch and glow follow x. ResizeObserver tracks width. Reduced-motion snaps. Apparent rolling is visual, no actual icon rotation. V3 spring constants unchanged; V4 responsive geometry improves motion.
- Preserve existing firmware tab state, authentication, status and control loop. No per-frame HTTP calls. AI and Alarms functions require separate specification.

## ESP32 feasibility and resource budget

Inspected baseline commit 4d98bcf177ba89a2587a18680eb7a7aaba87ff1c. NodeMCU-32S / Arduino / ESPAsyncWebServer; min_spiffs OTA slots ~1.9 MB. Raw PORTAL_HTML measured 64,015 UTF-8 bytes (62.51 KiB); runtime token expansions vary. platformio.ini comments report ~65% flash use after partition change, not a new build measurement.

Standalone V4 HTML 8114 bytes; flat reference 5596 bytes; difference 2518 bytes. These are measured documentation artifacts, not integrated firmware delta.

- Flash: integrated uncompressed asset delta roughly increases app image by same amount, subject to compiler/linker. No additional native library.
- Heap: _renderPortal() reserves sizeof(PORTAL_HTML)+4096 and expands tokens in a String. Each concurrent root response retains a separate shared String via chunked response. Chunking avoids the second full copy, not the first. Added inline bytes increase contiguous heap demand roughly byte-for-byte per request. Source explicitly notes MQTT/TLS fragmentation. Actual available heap unknown.
- CPU: all animation and SVG rendering in browser; server serves bytes only. No new network requests during tab animations. Existing /api/status polls every 2 seconds.
- Network: initial transfer increases by integrated delta; no animation traffic. Optional future static flash-served assets with cache/gzip, preserving auth; do not compress dynamic templates indiscriminately.
- Proposed integrated delta budget <=8 KiB, prefer <=5 KiB. This is a target, not measured. No React, animation packages, fonts or image assets.
- Phone performance: stop animation when settled, respect reduced motion; verify low-end phone and responsive layout.

## Integration acceptance gates (not yet executed)

1. Build baseline and candidate with identical PlatformIO configuration; compare app bytes and OTA headroom.
2. Instrument ESP.getFreeHeap(), ESP.getMinFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) before/after render and on response completion with MQTT/TLS connected and reconnecting.
3. Test 1, 2, 3 simultaneous authenticated clients, repeated loads, rescue AP, MQTT reconnect, OTA, status polling. No blank pages, allocation failures, watchdogs, resets or control-loop regression.
4. Verify 320/375/390/414 px, landscape, all six tabs, edge geometry, keyboard, reduced motion, offline navigation and rapid taps; no permanent animation loop.
5. AI inference and alarm functionality outside this design approval.

Sources: [platformio.ini](../../platformio.ini), [web-NT.h](../../include/web-NT.h). Feasible in principle; no hardware, browser or firmware-build validation performed in this documentation task.

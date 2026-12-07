# Portal blank page: Arduino String 64 KB limit (2026-12-07)

**Status:** blocker found while testing `feat/dimple-v4-navigation` (32d2fba). Decision taken: option C now, option D later.

## Symptom
Dimple V4 build flashes and runs (control, MQTT, sensors OK) but the web portal loads **blank**.

## Root cause (verified)
- Arduino-ESP32 `String` max capacity is **65 535 bytes** without PSRAM (`cores/esp32/WString.h`, `CAPACITY_MAX`).
- Dimple V4 `PORTAL_HTML` = **71 205 B**, so `page = FPSTR(PORTAL_HTML)` in `WebPortal::_renderPortal()` fails silently and an empty page is streamed.
- Heap probe (serial): idle free 125-128 KB, min free 110.8 KB, largest free block 81.9-86 KB. Min free never dropped by the ~75 KB a successful build costs, confirming the String was never filled.
- **main is at risk too:** its page is 64 015 B (~64.4 KB rendered), about 1 KB from the same ceiling; `reserve(sizeof(PORTAL_HTML)+4096)` already fails silently on main.

## Options
| Option | Notes |
| --- | --- |
| A. Minify | Fragile; breaks again with Alarms/AI content |
| B. Two Strings | Still needs ~75 KB heap per page load |
| **C. Stream PROGMEM in chunks, substitute %TOKEN% on the fly** | No 64 KB limit, no heap spike, identical HTML, small change in the `/` handler |
| **D. Static gzip page + JSON config endpoint** | Zero heap, ~4x less transfer; larger refactor (~25 tokens to JS + gzip build step) |

## Decision (owner, 2026-12-07)
Implement **C** first, then **D** when Alarms/AI content is designed (they need JSON endpoints anyway). Nothing merged to `main` without the owner's OK.

## Implementation plan for C
1. Restore the portal: flash `main` (= `backup/pre-dimple-v4`) with `pio run -t upload` (keeps NVS; never erase_flash).
2. Branch `fix/portal-progmem-stream` from `main`.
3. `include/web-NT.h`, handler `GET /`: stop building the page in a `String`. Serve `PORTAL_HTML` from PROGMEM with `beginChunkedResponse` and replace `%TOKEN%` on the fly. The page contains literal `%` (CSS `100%`, data-URI `%3E`): replace only known token names, emit any other `%` unchanged, and handle a token split across two chunks. Keep `_auth`, the CSRF guard and `_esc` HTML escaping.
4. Verify: build, flash, temporary serial heap probe (free/min/largest block, never committed), load the page 5 times, all tabs; delivered HTML identical to before.
5. Rebase `feat/dimple-v4-navigation` on the fix and re-test (6 tabs, animations, 320/390/1280 px).

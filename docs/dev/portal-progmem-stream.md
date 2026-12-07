# Decision C — PROGMEM portal streaming

Based on [portal-string-limit.md](portal-string-limit.md). Branch: fix/portal-progmem-stream. Baseline 7e23e3ba6c531b51971bd5590c8b8e1b58346662 (portal source identical to backup/pre-dimple-v4).

- The 27 existing replacement expressions and _esc are retained. Per authenticated GET /, snapshot only the replacement Strings. The template remains flash-resident. No whole-page String or reserve.
- Cursor streams literal spans and known tokens, with pending segment offset across arbitrary chunk sizes. Unknown percent signs and data-URI escapes survive verbatim. Values are not recursively interpreted as template syntax (intentional: data must not become a token). Ordinary values are byte-equivalent to old sequential replace; values containing another known token are intentionally literal.
- The existing authentication, CSRF check, token escaping and other endpoint code are unchanged. No change to control, MQTT, NVS or visual design. This preserves existing escaping behavior; separate audit needed for legacy raw derived identity fields (CLIENTID/TOPIC and operator/subsystem).
- Host test compares the real portal template against legacy replacement using fixture values; also checks >64 KiB, 1-byte chunks, empty tokens, literals, retry and independent cursors. CI build/test pending.
- Physical steps (must execute on development PC with COM10): restore baseline without erase_flash; capture baseline HTML with same NVS config and credentials; flash fix using pio run -t upload --upload-port COM10. Add temporary serial heap probe (free/min/largest block) locally, never commit it. Five authenticated reloads; compare decoded body bytes with baseline (no configuration changes); exercise all four tabs and verify MQTT/control. Record heap and no blank/truncated pages. Only then rebase V4 and repeat six-tab/browser-width checks (320/390/1280). Main must not be merged without Octavio's approval.
- Option D remains deferred.

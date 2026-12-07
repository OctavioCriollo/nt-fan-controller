# Integration gate: Option C + Dimple V4

Owner reported physical validation of Option C as complete on 2026-12-07 (Australia/Brisbane).

| Check | Reported result |
|---|---|
| Complete portal load | OK |
| Five reloads | OK |
| Telemetry | OK |
| Control | OK |
| Network | OK |
| Device | OK |
| Five-minute stability | OK |
| Serial heap measurements | OK |

Actual free heap, minimum free heap and largest free block readings were not supplied. A device-side baseline byte-for-byte HTML comparison was not separately reported. Host regression tests passed in [CI run 47821902967](https://github.com/OctavioCriollo/nt-fan-controller/actions/runs/47821902967).

The original two Dimple commits were replayed onto Option C commit `fe47fc16544c924c5d248344b4ad41de7f773cb0`. Previous Dimple head `32d2fba3f9d848d9b6f787b2aa65d7aadf12afd2` is preserved at `backup/dimple-v4-before-stream-rebase`. The Dimple HTML literal and JS/CSS are unchanged from the previous feature head; the streaming server suffix is unchanged from Option C. The 27 known tokens remain unchanged. AI Memory documents and prototype inherited from main are preserved. AI and Alarms remain reserved tabs, not functional implementations.

Next: CI host regression and firmware build; then local development-board upload preserving NVS (no erase_flash). Test six tabs, animation/reduced motion, 320/390/1280 px, five reloads, five-minute stability, MQTT/PWM/sensors and actual serial heap readings. Compare delivered HTML with expected substitution. Do not merge into main without explicit authorization.

AI design references: [Monitoring AI](../ui/monitoring-ai-proposal.md) and [AI Memory](../ui/ai-memory.md). Latest UI grouping: AI Engine, Monitoring Profile, Knowledge & Context, AI Memory, AI Analysis. Advanced analysis policy deferred. Multipurpose, advisory-only, one active provider initially, no voice initially. Cloud, LAN and bounded On-device memory. Direct API vs gateway remains open.

# AI Memory — three-tier architecture and visual specification

**Date:** 2026-12-07 · **Status:** design discussion / documentation authorized; not authorization to implement AI, modify firmware, or provision Supabase. Applies to multipurpose monitoring, not just temperature or fan control.

[Interactive HTML/CSS/JS visual reference](ai-memory.html) — download and open locally. No external dependencies or network requests. The same SVG rendering functions generate the interactive visuals and the static snapshots; the HTML overlays actual editable controls. This is a faithful portable reconstruction of the conversational mockup, not a screen capture of ChatGPT. Test and Save remain disabled. Examples are fictitious; no real server URLs or keys.

## Visual record

| Cloud Memory | LAN Memory | On-device Memory |
|---|---|---|
| ![Cloud state](ai-memory-cloud.svg) | ![LAN state](ai-memory-lan.svg) | ![On-device state](ai-memory-device.svg) |

![Architecture, connections, memory levels, REST flow, failover and AI sections](ai-memory-architecture.svg)

![Memory estimator](ai-memory-estimator.svg)

## 1. Owner's requirements

A monitoring agent should retain useful context and continuity. Do not install a database server on the ESP32. Support externally hosted memory (owner has a Supabase server), externally hosted memory within the site LAN (e.g. Raspberry Pi running a memory service), and a limited internal fallback, around 5–10 interactions if neither external memory is available. The owner wants a separate **AI Memory** configuration module, adaptable to multipurpose monitoring. Visual quality must not be sacrificed simply to reduce code size.

## 2. Clarification: existing and additional connections

The examined firmware's WebPortal uses AsyncWebServer port 80 (HTTP, not HTTPS); external TLS termination is possible but not confirmed. MQTT/TLS to the broker already exists. Direct AI API requests require a separate outbound HTTPS/TLS client; direct cloud-memory requests likewise require HTTPS. A LAN endpoint should also use authenticated TLS where practical; do not send secrets over plaintext. Extra connections incur temporary RAM use for TLS state, certificates and buffers. Avoid simultaneous additional handshakes where possible, use bounded timeouts, close/reuse connections appropriately, and keep control tasks independent.

The JSON request carries the agent instructions, current measured values, selected context and requested task; the response carries analysis, recommendations and any uncertainty. Example (illustrative, not existing API or actual measurements):

```json
{"device":"NT-IoT-001","measurements":{"temperature":38.5,"humidity":65,"voltage":48.2},"events":["Equipment alarm activated"],"instructions":"Analyze current conditions"}
```
```json
{"status":"warning","analysis":"An abnormal condition was detected.","recommendation":"Inspect the monitored equipment.","confidence":"limited"}
```

Provider-specific envelopes differ. Avoid multiple full JSON copies, bound response size, fetch only relevant memory, process in chunks where supported. No measured TLS/JSON heap budget yet.

## 3. Memory tiers

| Feature | Cloud | LAN | On-device |
|---|---|---|---|
| Location | Internet / remote server | Site network, separate computer | ESP32 |
| Example | Supabase / PostgreSQL | Raspberry Pi memory API | Bounded RAM ring buffer |
| Internet required for memory | Yes | No | No |
| Capacity | Expandable | Expandable | Strictly bounded |
| Persistence | External database | External database | RAM volatile; flash only if justified |
| Role | Primary or alternative | Primary or alternative | Contingency / selectable primary |

Cloud and LAN are both external to the microcontroller. LAN means network-local, not on-device. No local database engine or LLM. Memory availability alone does not make a remote AI provider available offline; offline inference would need a capable LAN-hosted model.

## 4. UI contract

Keep existing dark FAN Controller palette, 3 selectable cards with icons and colors, one conditional configuration panel. Cloud: Supabase provider, Project URL / Memory API endpoint, device credential (write-only), device namespace. LAN: endpoint, device credential, namespace. On-device: limited recent history. Remote modes: maximum retrieved context 1–8 KiB (illustrative default 4), Test connection, optional On-device fallback. Fallback/On-device: 3/5/10 interactions (default 5), also capped in bytes. Save configuration. Defaults, fields and exact visual states are in the HTML and SVG exports. The actual failover priority editor is deferred; this mockup selects a primary plus on-device fallback, not both external endpoints at once. Do not expose real credentials in HTML, logs or Git.

## 5. Supabase / LAN access

Use REST/HTTPS instead of a database driver. The ESP32 may call a small memory API with scoped per-device identity; alternatively use the Supabase Data API with RLS and authenticated device identity. A publishable key by itself is not a device identity. Never put secret/service-role keys or database administrator credentials on the ESP32. Restrict each device to its authorized records; validate access on the server, namespace alone is not a security boundary. Same protocol for a LAN service; certificate verification, limited credentials, endpoint validation, no arbitrary insecure redirects. No real Supabase configuration performed.

Suggested logical record categories: interactions, events, summaries, knowledge. Memory types: conversational (questions/responses), episodic (incidents), operational (readings/state), semantic (site/equipment knowledge), diagnostic (past hypotheses and verified outcomes). Separate measured facts, hypotheses and verified actions; preserve timestamps and provenance. Fetch bounded relevant summaries, not all historical raw telemetry. Existing telemetry remains the authoritative live source.

## 6. Internal fallback and capacity

Proposed ring buffer: maximum 5 brief interactions initially, configurable 3/5/10, byte budget 4–8 KiB as a trial target. Evict oldest entries when count or bytes exceed limit. RAM-only by default; power loss clears it. Flash persistence is optional and must consider wear; no continuous writes. Estimator: count × average bytes / 1024 = KiB of textual content only. 5 × 512 = 2.50 KiB; 10 × 2048 = 20 KiB (exceeds proposed budget). Metadata, JSON encoding and TLS buffers are additional. Verify actual available contiguous heap before reserving memory. These are design targets, not hardware measurements.

## 7. Failover and synchronization

Selectable order, e.g. Cloud → LAN → On-device, or LAN → Cloud → On-device. Timeout, retry/backoff, no indefinite blocking. When external memory returns, optionally synchronize pending records using unique IDs and idempotent writes. Distinguish pending, acknowledged and evicted items; avoid automatic copying between servers without explicit permission. Conflict policy, retention, offline queue and exact protocol remain to define. The visual failover diagram shows an example order rather than an implemented policy.

## 8. Direct API vs AI Gateway

| Characteristic | Direct | Gateway |
|---|---|---|
| ESP32 calls AI provider | Yes | No |
| ESP32 calls memory server | Yes | Not directly |
| Memory retrieval / prompt | ESP32 | Gateway |
| Additional infrastructure | Not necessarily | Yes |
| Resource impact | More potential client buffers | Potentially lower device load |

Gateway on remote server or Raspberry Pi: ESP32 sends bounded measurement snapshot/request; gateway retrieves memory, assembles prompt, invokes model, stores result and returns bounded response. Could use existing MQTT/TLS with a secured request/response protocol or HTTPS gateway; no choice yet. Evaluate both, especially simultaneous MQTT/TLS and portal rendering. Never allow AI errors to interrupt monitoring, PWM, deterministic alarm logic or control tasks. Initially advisory/read-only.

## 9. Updated AI structure

1. AI Engine — provider, model, API connection (preset/dynamic model selection inspired by Spectrum Dicta).
2. Monitoring Profile — name, multiline objectives and instructions, language.
3. Knowledge & Context — device/equipment, technical specs, additional context.
4. AI Memory — Cloud, LAN, On-device.
5. AI Analysis — on-demand analysis first; periodic/event-driven later.

## 10. Next engineering decisions / tests

Define shared memory API, authentication, namespaces, retention and response limits; compare direct vs gateway; test DNS/TLS failures and offline fallback. Measure free heap, minimum heap and largest contiguous internal block with MQTT/TLS connected, portal loads, memory retrieval, AI response, and concurrent operations. Prove bounded retries and no control-loop regression. No firmware or database changes in this documentation commit.

## References

- [ESP32 portal source at inspected implementation](https://github.com/OctavioCriollo/nt-fan-controller/blob/32d2fba3f9d848d9b6f787b2aa65d7aadf12afd2/include/web-NT.h)
- [Supabase Data REST API](https://supabase.com/docs/guides/api)
- [Supabase API keys](https://supabase.com/docs/guides/getting-started/api-keys)
- [Supabase Row Level Security](https://supabase.com/docs/guides/database/postgres/row-level-security)
- [Espressif Mbed TLS memory guidance](https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/protocols/mbedtls.html)
- [Spectrum Dicta model selector](https://github.com/OctavioCriollo/spectrum-dicta/blob/codex/product-v1/src/components/settings/PostProcessingSettingsApi/ModelSelect.tsx)

Visual files are deterministic vector exports of the same JavaScript renderer, not AI-generated illustrations. Code syntax checked; browser/device rendering not validated in this task.

# AI Memory over existing MQTT/TLS — proposal
2026-12-08. Owner suggested reusing broker connection and separating monitoring from AI messages. Recommended for Stage 4 with transport contract designed in Stage 2; no real broker, database, chat or provider integration performed. Do not modify telemetry payload or publish cadence.

## Transport and routes
ESP32 direct HTTPS for inference (architecture A), existing MQTT/TLS for memory. Cloud and LAN both use a subscriber/bridge or broker integration. Supabase is PostgreSQL with APIs, not an MQTT broker. EMQX Cloud documents PostgreSQL connector/Supabase sink and HTTP connector; exact deployment/edition/plan, rules, connectivity and pricing unknown. For independent LAN service or any broker, run a subscriber (Python/Node-RED/etc.) with scoped credentials that validates messages and writes to local PostgreSQL/SQLite or Supabase REST/PostgreSQL. Use verified TLS to remote DB/API. A remote broker still requires Internet even for LAN database: for site-offline LAN mode, broker/bridge must be reachable locally; do not claim offline access simply because DB is LAN. Do not automatically send conversations to both Cloud and LAN; explicit destination/consent and retention. Do not give ESP32 database admin or Supabase service-role credentials. Bridge holds limited server-side role; validate device identity and ACL, tenant isolation/RLS where appropriate.

## Topic hierarchy (illustrative)
Existing prefix P = <operator>/<city>/<site>-<mac>/<subsystem>, lower-case, unchanged.
| Topic | Direction | Purpose |
|---|---|---|
| P/telemetry | device -> broker | existing measurements and state, unchanged |
| P/control | broker -> device | existing log-only reserved control, unchanged |
| P/ai/memory/write | device -> broker | bounded interaction/event/summary records |
| P/ai/memory/ack | bridge -> device | ACK after durable committed storage, or explicit error |
| P/ai/memory/query | device -> broker | bounded relevant retrieval, request_id |
| P/ai/memory/result | bridge -> device | bounded response correlated to request |
| P/ai/alerts | device -> broker | advisory AI alerts, separate from deterministic alarm state |
| P/ai/chat/request | authorized app -> broker -> device | optional later remote user chat, no actuation |
| P/ai/chat/response | device -> broker -> authorized app | bounded model reply |
Topics proposal, exact naming/roles to review. No wildcard write from device; per-device ACL, bridge limited to required topics, reject forged identity and unauthorized request. Payload device ID not authentication. Distinct permissions for chat vs memory; use explicit user consent before remote conversation persistence; local dashboard chat can use authenticated portal (no secrets). Never retain private chat, query results or ACKs. Operational MQTT remains prioritized.

## Example envelopes (fictional, not deployed)
Write:
```json
{"v":1,"event_id":"example-unique-id","kind":"interaction","conversation_id":"example-session","ts":"2026-12-08T00:00:00Z","user":"Why is PWM elevated?","assistant":"Check the active curve and thresholds.","snapshot_ref":"example-snapshot","destination":"lan"}
```
ACK: {"v":1,"event_id":"example-unique-id","status":"stored"}
Query: {"v":1,"request_id":"example-query","limit":3,"max_bytes":1024,"kind":"diagnostic"}
Result: {"v":1,"request_id":"example-query","status":"ok","items":[],"truncated":false}
Use server receipt time plus device timestamp/quality, unique id (boot nonce + seq or UUID), strict size/enum schema, per-device unique(event_id), idempotent upsert, no raw secrets, store sanitized content. Distinguish raw telemetry, configuration snapshots (safe fields), AI alerts, questions/responses, summaries and verified diagnostic results. Link by device/time/event ID rather than duplicate telemetry inside each conversation. Server owns indexing, relevance and retention. ACK only after database success; delivery acknowledgement not durable commit. A pure PostgreSQL sink supports ingestion but not query/response by itself; retrieval requires subscriber/service or authorized HTTPS endpoint. Optional Supabase Realtime for applications is not MQTT ingestion.

## Current constraints verified from source
PubSubClient publishes QoS 0; publish bool not a broker/DB receipt. 2048 byte buffer includes topic and protocol overhead; current measureJson check only checks JSON length, so a near-limit packet may be rejected later by library. Docs describe existing telemetry ~1.8 KB. Do not append chat/history to it; separate messages. Proposed start payload cap 1024 B per AI frame, verify actual topic/header and full packet before send; existing telemetry unchanged; context 4/8 KiB cannot fit in one 2KiB packet; initially return small bounded summary, use negotiated fragmentation only later after tests; no blind buffer increase. Measure heap and traffic. Single network owner calls PubSubClient loop/publish/subscribe, no concurrent use. AI worker queues bounded requests to it; callback validates and enqueues, never waits for provider/DB. Telemetry and keepalive prioritized; bounded retry/backoff, no infinite queue or blocking; local RAM ring fallback count 3/5/10 and byte cap, default 5/4KiB target, evict oldest with counters. Retry same event ID until ACK with capped retries/expiry, dedup server. QoS 1 alternative library evaluation later; even QoS 1 needs application ACK/idempotency. RAM queue lost on reset; do not promise durable offline storage; flash wear and journal separate decision. On-device mode no external memory traffic; remote model still needs network.
## Acceptance tests
Mock bridge, DB outage, no ACK, duplicate, out-of-order, wrong topic/device/request ID, oversized JSON, malformed data, expired reply, reconnect, no network, LAN offline with local broker, cloud unreachable, retention/consent, memory cap/eviction, no chat to telemetry, existing MQTT no regressions, control latency and heap under concurrent MQTT+HTTPS. No cost/deployment until authorized.
## Official references
https://docs.emqx.com/en/cloud/latest/data_integration/supabase.html
https://docs.emqx.com/en/cloud/latest/data_integration/postgresql.html
https://docs.emqx.com/en/cloud/latest/data_integration/http_server.html
https://supabase.com/docs/guides/api
https://supabase.com/docs/guides/database/postgres/row-level-security
https://pubsubclient.knolleary.net/api.html

## Owner approval and expanded reference
Owner chose independent Memory Service as preferred, native EMQX sink for quick ingestion trial, chat deferred, no combined telemetry/chat. n8n candidate alongside Node-RED, Python and Node.js. See [full responsive visual reference and n8n evaluation](ai-mqtt-design-record.md).

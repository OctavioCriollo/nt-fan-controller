# AI monitoring — stage 1, draft configuration workspace

Base: `7917fdbc277ca224e06fd85262d0ea94720964b8` (Dimple V4 + PROGMEM streaming). Separate feature branch, no merge. This is initial UI implementation, not a running AI agent. The previously documented five-module organization is preserved: AI Engine, Monitoring Profile, Knowledge & Context, AI Memory, AI Analysis.

Stage 1: five actual sections in the served portal; provider/model and routing draft, multilingual profile, knowledge fields, Cloud/LAN/On-device choices with conditional fields, 3/5/10 interaction limits and 4/8 KiB textual estimator, read-only JSON preview in the current browser. No persistence, network requests, secret inputs, model fetching, inference, memory service or output control. Disabled Test/Save/Run actions explicitly communicate this. The visual memory reference remains in ai-memory.html; stage 1 adapts it to the real portal layout and is not a pixel-parity claim. No dynamic model catalog yet.

Stage 2: decide secure management transport (portal is HTTP), authenticated and CSRF-protected config endpoints, bounded validation, separate AI NVS namespace and credential strategy, no secrets in HTML/logs. Test migration and reset semantics. Do not accept real credentials over plaintext HTTP.

Stage 3: compare isolated HTTPS direct vs gateway; choose transport with measurements under MQTT/TLS and control task, use a worker with deadlines and bounded buffers; provider-neutral request/response schema, model discovery with safe custom IDs, manual advisory analysis, no actuation. Stage 4: bounded RAM memory ring and Cloud/LAN API with scoped device auth, no service-role keys, offline policy; tests for eviction, invalid data, disconnect and retries. Stage 5: browser, CI, real board and virtual lab tests; release only with explicit owner approval. No payment or external provisioning.

Checks performed in this commit: server code before/after raw template unchanged, token sequence unchanged. Browser rendering, CI build, actual heap and physical tests pending. Existing control, MQTT, configuration, OTA and alarms behavior unchanged by source comparison.

## Product copy refinement
Owner feedback during mobile testing: module descriptions must define product functions rather than narrate future implementation. Five concise functional descriptions and one separate preview status; connection and analysis availability indicated separately. No backend, JavaScript, device pane, credential fields, configuration persistence or control changes. Template tokens and IDs preserved by source comparison. Browser and CI validation of this revision pending.

## Field typography refinement
Owner observed larger AI placeholder typography compared with Device on mobile. Removed the AI-scoped `font:inherit` override so inputs/selects use the existing shared `.9rem` field typography and native font. AI textareas use `.9rem` and Arial/sans-serif to align with typical Chromium field typography. Actual computed family and placeholder appearance on the owner's mobile device remain to be verified. Device CSS, field dimensions, placeholder content, scripts, and backend unchanged. No new functionality.

## Dropdown consistency
Owner requested AI dropdowns match Device. Removed AI select from the scoped field override: it previously replaced the shared background (including SVG chevron), padding and border radius. All five AI selects now use the same shared native select CSS as Device, including .9rem typography, cyan 14px SVG chevron, 34px right padding, 9px radius and focus styling. Options, selected values, JS and backend unchanged. Physical/browser confirmation pending.

## Heading icon consistency
Owner requested replacement of numeric AI section markers 01–05 with functional icons using the Device header design. Replaced markers with inline SVGs for engine/chip, profile/clipboard, knowledge/book, memory/database and analysis/chart; removed obsolete ai-mark style. All five headings use existing shared section>h2 and section>h2 svg rules (.95rem, 16×16px cyan filled SVG, 8px gap, vertically centered). No custom icon badges or added dependencies. Device markup, template token sequence and application behavior unchanged. Browser and physical validation pending.

## Icon refinement
Owner requested a cleaner book and a less generic analysis icon. Knowledge uses a symmetric open book with no tiny internal lines. AI Analysis uses a magnifier with a signal trace, representing diagnostics. Same 16px cyan header styling, no layout or functionality change. Visual confirmation pending.

## Owner-selected icons
Owner selected K3 (technical open book) for Knowledge & Context, A2 (neural-node magnifier) for AI Analysis and reassigned A3 (AI-lettered microchip) to AI Engine. Exact proposed SVG geometry retained with shared accent variable and 16px header sizing/8px spacing. Replaced only three SVG contents; other markup, CSS, JS and firmware behavior unchanged. Physical and CI verification of this revision pending.

## Stage 2 approved direction (2026-12-08)
Owner approved direct inference first, modular alternative gateway documented. MQTT/TLS memory transport proposed with separate topics; see [Stage 2 audit](../dev/ai-stage2-architecture.md) and [memory protocol](../dev/ai-mqtt-memory-proposal.md). No runtime changes in this documentation batch.

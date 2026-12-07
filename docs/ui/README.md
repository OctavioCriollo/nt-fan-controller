# FAN Controller — Mobile navigation design reference

**Date:** 2026-12-07 · **Status:** owner-selected visual reference; documentation only, not firmware implementation.

![Six-tab dashboard navigation, AI selected](mobile-navigation.svg)

[Interactive HTML/CSS/JS prototype](mobile-navigation.html) — download the HTML and open it in any browser. No internet, dependencies, or ESP32 connection required. Clicking a tab only changes its selected appearance. The Online indicator is illustrative.

## Approved animated design — Dimple V4

**Preferred visual reference:** [V4 design contract and ESP32 resource analysis](dimple-v4.md) · [interactive prototype](dimple-v4.html) · [static preview](dimple-v4.svg).

The flat navigation above is retained as the earlier reference; the approved V4 supersedes its visual treatment.

## Exact icon selection and order

| Position | Label | Lucide SVG | Purpose | Existing tab key |
|---|---|---|---|---|
| 1 | Telemetry | [Gauge](https://lucide.dev/icons/gauge) | Live measurements | tele |
| 2 | Control | [Sliders Vertical](https://lucide.dev/icons/sliders-vertical) | Relay and PWM controls | ctrl |
| 3 | Alarms | [Bell](https://lucide.dev/icons/bell) | Alarm monitoring (proposed) | alarms (proposed) |
| 4 | Network | [Network](https://lucide.dev/icons/network) | Network topology, Wi-Fi and MQTT | net |
| 5 | Device | [CPU](https://lucide.dev/icons/cpu) | Device identity, security, firmware | dev |
| 6 | AI | [Brain Circuit](https://lucide.dev/icons/brain-circuit) | Artificial intelligence (proposed) | ai (proposed) |

Use the original outline SVGs, not horizontal sliders, a router icon for Network, a gear for Device, or AI-generated illustrations. SVG paths are embedded from Lucide 0.456.0; see [license](LUCIDE-LICENSE.txt).

## Layout and implementation handoff

- Preserve the existing FAN Controller header and the top navigation location. The prototype shows a snowflake, title, subtitle and sample Online indicator; keep live firmware status and existing branding when implementing.
- Six equal-width columns, icon above text, 20 px icons with consistent 2-unit strokes, approximately 11 px labels; no carousel or hidden tabs. Selected example: AI. Preserve the firmware's current selected-tab persistence and default behaviour.
- Palette: page #0b111f, nav #141d30, active surface #19364e, active icon/text #38bdf8, muted #8896ac, header #e6edf7, logo #2563eb, status #4ade80.
- Target file: [include/web-NT.h](../../include/web-NT.h). Existing dashboard is an embedded HTML/CSS/JS document; use inline SVG and retain existing tab handlers. No React/CDN dependency.
- Verify 320, 375, 390 and 414 CSS px widths, landscape, keyboard focus, no clipped labels or overflow. Desktop adaptation remains to be decided.
- AI and Alarms are navigation proposals, not implemented functionality. Do not invent APIs, data, alarm semantics, or AI capabilities; obtain a separate specification before implementing them. Do not alter existing telemetry, relay, PWM, Wi-Fi, security or OTA logic as part of the design reference.
- This is a portable reconstruction of the approved chat prototype, not a browser capture or a new dashboard design. The SVG is a static GitHub preview; the HTML is the interactive source of truth.

## AI Memory — architecture discussion (2026-12-07)

[Specification, security, resource analysis and visual states](ai-memory.md) · [Interactive HTML/CSS/JS prototype](ai-memory.html) · [Architecture diagrams](ai-memory-architecture.svg) · [Cloud](ai-memory-cloud.svg) · [LAN](ai-memory-lan.svg) · [On-device](ai-memory-device.svg) · [Memory estimator](ai-memory-estimator.svg).

Documentation only; no changes to firmware or database. Visual SVGs are exported from the same JavaScript rendering functions used by the interactive HTML.

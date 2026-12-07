# Multipurpose monitoring AI — preliminary proposal

Discussion only; not approved for implementation. The AI and Alarms tabs are reserved while requirements are defined. No voice initially.

- **AI Engine:** enable, provider, model/custom identifier, write-only API credential or gateway connection, Test Connection. One active engine initially; adapters for OpenAI, Anthropic, Google, DeepSeek and future compatible providers.
- **Monitoring Profile:** configurable assistant name, mission, monitoring scope, responsibilities/instructions and response language. Not a sales personality.
- **Knowledge & Context:** device/channel descriptions, units, site context, manuals, troubleshooting notes. Static references separate from live measurements and timestamps; never invent sensor data.
- **Analysis Policy:** manual analysis first; optional future event/periodic requests with limits, deduplication, timeouts and cost control. AI is advisory only, never directly controls outputs, thresholds or safety logic.
- **Analysis Results:** evidence, uncertainty and recommendations, history if storage permits.

Architecture: evaluate direct HTTPS requests from ESP32 vs. a remote gateway using existing telemetry. No local LLM. Direct API requires bounded buffers, verified TLS, protected credentials, worker isolation, fail-safe offline behavior, no blocking control loop. Gateway can isolate provider changes, secrets, TLS and document processing; additional infrastructure is a trade-off. Begin with manual, bounded, read-only analysis. No voice or PDF parsing on ESP32 initially. Actual provider capabilities and resource budget to be tested.

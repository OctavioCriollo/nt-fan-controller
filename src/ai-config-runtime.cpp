#include "ai-config-runtime.h"
#include "ai-config-service.h"
#include "ai-config-nvs.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
namespace ai_cfg {
namespace {
NvsBackend backend;
ConfigService service(backend);
uint32_t start=0;
bool later=false;
bool started=false;
void report(const char* phase){
    const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
    Capacity c;
    if(backend.capacity(c)){
        Serial.printf("\nAI_DIAG phase=%s nvs_total=%u nvs_used=%u nvs_free=%u reserve=%u\n",phase,
            unsigned(c.total),unsigned(c.used),unsigned(c.free),unsigned(kReserveEntries));
    }else Serial.printf("\nAI_DIAG phase=%s nvs_stats=unavailable\n",phase);
    Serial.printf("AI_DIAG phase=%s heap_internal_free=%u heap_internal_min=%u heap_internal_largest=%u\n",phase,
        unsigned(heap_caps_get_free_size(caps)),unsigned(heap_caps_get_minimum_free_size(caps)),
        unsigned(heap_caps_get_largest_free_block(caps)));
}
}
void bootInspect(){
    // Called after controller task, portal and tachometer initialization.
    // Read-only; do not persist defaults or enable inference.
    {
        std::unique_ptr<uint8_t[]> buf(new(std::nothrow) uint8_t[kPayloadMax]);
        if(buf){
            const Effective e=service.load(buf.get(),kPayloadMax);
            Serial.printf("\nAI_CFG storage=%s source=%s revision=%lu bytes=%u inference=disabled\n",
                statusName(e.storage),e.fromStorage?"saved":e.size?"defaults":"unavailable",
                (unsigned long)e.revision,unsigned(e.size));
        }else Serial.println("\nAI_CFG storage=no_memory source=unavailable inference=disabled");
    }
    report("boot");
    start=millis();later=false;started=true;
}
void diagnosticsTick(){
    if(started&&!later&&uint32_t(millis()-start)>=300000u){
        later=true;report("5min");
    }
}
bool factoryResetAi(){return service.resetAi();}
}

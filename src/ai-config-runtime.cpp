#include "ai-config-runtime.h"
#include "persistence-owner.h"
#include "ai-config-service.h"
#include "ai-config-api-runtime.h"
#include "ai-config-api-job.h"
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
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
ApiJob job;
SemaphoreHandle_t apiMutex=nullptr;
uint32_t epoch=0;
// Created before the web server starts. Short lock; no flash operations inside.
class ApiLock {
    bool held_;
public:
    ApiLock():held_(apiMutex&&xSemaphoreTake(apiMutex,pdMS_TO_TICKS(25))==pdTRUE){}
    ~ApiLock(){if(held_)xSemaphoreGive(apiMutex);}
    explicit operator bool() const{return held_;}
};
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
    auto lease=nt_persist::sharedGate().tryAcquire(nt_persist::Kind::Ai);
    if(!lease){
        Serial.println("\nAI_CFG boot_inspect=busy");
        start=millis();later=false;started=true;return;
    }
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
    nt_persist::sharedGate().finish(lease);
    start=millis();later=false;started=true;
}
void diagnosticsTick(){
    if(started&&!later&&uint32_t(millis()-start)>=300000u){
        auto lease=nt_persist::sharedGate().tryAcquire(nt_persist::Kind::Ai);
        if(!lease)return;
        later=true;report("5min");
        nt_persist::sharedGate().finish(lease);
    }
}
bool factoryResetAi(){return service.resetAi();}

// No write endpoint enabled in normal builds until lab/physical acceptance.
// An explicitly opted-in diagnostic build may enable the bounded write route.
#ifndef NT_AI_CONFIG_WRITE_TEST
#define NT_AI_CONFIG_WRITE_TEST 0
#endif
bool apiWritesEnabled(){return NT_AI_CONFIG_WRITE_TEST==1;}
void apiInit(){
    if(!apiMutex)apiMutex=xSemaphoreCreateMutex();
    if(!epoch){epoch=esp_random();if(!epoch)epoch=1;}
}
uint32_t apiEpoch(){return epoch;}
unsigned apiRead(uint32_t& ticket){
    ApiLock l;if(!l)return 503;
    return job.begin(Op::ReadConfig,0,0,0,millis(),ticket);
}
unsigned apiStartWrite(uintptr_t owner,size_t size,uint32_t expected,uint32_t& ticket){
    if(!apiWritesEnabled())return 503;
    ApiLock l;if(!l)return 503;
    return job.begin(Op::SaveConfig,owner,size,expected,millis(),ticket);
}
bool apiAppend(uintptr_t owner,const uint8_t* data,size_t len,size_t index,size_t total){
    ApiLock l;return l&&job.append(owner,data,len,index,total,millis());
}
bool apiSubmit(uintptr_t owner,uint32_t& ticket){
    if(!apiWritesEnabled())return false;
    ApiLock l;return l&&job.submit(owner,millis(),ticket);
}
void apiDisconnect(uintptr_t owner,uint32_t ticket){
    ApiLock l;if(l&&job.ticket()==ticket)job.disconnect(owner);
}
void apiAbort(uintptr_t owner){
    ApiLock l;if(l)job.disconnect(owner);
}
unsigned apiResult(uint32_t ticket,String& body){
    ApiLock l;if(!l)return 503;
    Reply r;const uint8_t* config=nullptr;
    const unsigned code=job.result(ticket,millis(),r,config);
    // A busy mutex and an expired/unknown ticket have no reply payload.
    if(code==202||code==404)return code;
    char meta[240];
    const int n=snprintf(meta,sizeof(meta),
      "{\"storage\":\"%s\",\"revision\":%lu,\"source\":\"%s\",\"inferenceEnabled\":false",
      statusName(r.storage),(unsigned long)r.revision,
      r.fromStorage?"saved":(r.hasConfig?"defaults":"none"));
    if(n<0||size_t(n)>=sizeof(meta)||!body.reserve(size_t(n)+r.size+24))return 503;
    if(!body.concat(meta,size_t(n))){body="";return 503;}
    if(config&&r.hasConfig){
        if(!body.concat(",\"config\":",10)||!body.concat(reinterpret_cast<const char*>(config),r.size)){body="";return 503;}
    }
    if(!body.concat('}')){body="";return 503;}
    return code;
}
void apiTick(){
    nt_persist::Gate::Lease lease;
    {
        ApiLock l;if(!l)return;
        job.expire(millis());
        if(job.phase()!=Phase::Queued)return;
        lease=nt_persist::sharedGate().tryAcquire(nt_persist::Kind::Ai);
        if(!lease)return; // queued operation retains its bounded expiry
        if(!job.claim(millis())){nt_persist::sharedGate().finish(lease);return;}
    }
    // Only Arduino loop calls execute. Async handlers see Running and never
    // touch the job payload/reply until finish publishes under the same lock.
    job.execute(service);
    // Once claimed the result must be published, not discarded on lock contention.
    if(apiMutex&&xSemaphoreTake(apiMutex,portMAX_DELAY)==pdTRUE){
        job.finish(millis());xSemaphoreGive(apiMutex);
    }
    nt_persist::sharedGate().finish(lease);
}
}


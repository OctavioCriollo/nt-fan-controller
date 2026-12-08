#pragma once
// Verified legacy fanctl key writer. No format migration or multi-key atomicity.
// Caller must serialize configuration access; a failed save may be partial.
// No data values are logged. Preserve Preferences 4.0.0 NVS types and commits.
#include "fanctl-config-fields.h"
#include <nvs.h>
#include <stddef.h>
#include <string.h>
#include <memory>
#include <new>

namespace fanctl_nvs {
enum class SaveResult { Ok, InvalidInput, NoMemory, OpenWrite, WriteOrCommit, OpenRead, Verify };
constexpr size_t kScratch = sizeof(AppConfig::caCert);

template<class V> bool visit(const AppConfig& c,V& v){
    return v.field("wifiSsid", c.wifiSsid) &&
           v.field("wifiPass", c.wifiPass) &&
           v.field("mqttServer", c.mqttServer) &&
           v.field("mqttPort", c.mqttPort) &&
           v.field("mqttUser", c.mqttUser) &&
           v.field("mqttPass", c.mqttPass) &&
           v.field("webPass", c.webPass) &&
           v.field("highTemp", c.highTemp) &&
           v.field("lowTemp", c.lowTemp) &&
           v.field("tempHyst", c.tempHysteresis) &&
           v.field("tzOffset", c.tzOffset) &&
           v.field("mqttOper", c.mqttOperator) &&
           v.field("mqttCity", c.mqttCity) &&
           v.field("mqttSite", c.mqttSite) &&
           v.field("mqttSubsys", c.mqttSubsystem) &&
           v.field("fanLogic", c.fanAlarmLogic) &&
           v.field("relayMap", c.relayMap) &&
           v.field("pwmN", c.pwmN) &&
           v.field("pwmP", c.pwmP) &&
           v.field("caCert", c.caCert) &&
           v.field("pubSecs", c.pubSecs) &&
           v.field("apSsid", c.apSsid) &&
           v.field("apPass", c.apPass);
}

struct Validate {
    template<size_t N> bool field(const char*,const char (&s)[N]){
        static_assert(N<=kScratch,"fanctl field exceeds scratch budget");
        return memchr(s,0,N)!=nullptr;
    }
    bool field(const char*,uint16_t){return true;}
    bool field(const char*,uint8_t){return true;}
    bool field(const char*,float){return true;}
    template<size_t N> bool field(const char*,const uint8_t (&)[N]){
        static_assert(N<=kScratch,"fanctl field exceeds scratch budget");
        return true;
    }
};

class Handle {
    nvs_handle_t h_{};
    bool opened_=false;
public:
    Handle()=default;
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle(){close();}
    bool open(const char* ns,nvs_open_mode_t mode){
        opened_=nvs_open_from_partition("nvs",ns,mode,&h_)==ESP_OK;
        return opened_;
    }
    void close(){if(opened_){nvs_close(h_);opened_=false;}}
    nvs_handle_t get()const{return h_;}
};

struct Write {
    nvs_handle_t h;
    bool commit(esp_err_t e){return e==ESP_OK && nvs_commit(h)==ESP_OK;}
    template<size_t N> bool field(const char* k,const char (&s)[N]){return commit(nvs_set_str(h,k,s));}
    bool field(const char* k,uint16_t x){return commit(nvs_set_u16(h,k,x));}
    bool field(const char* k,uint8_t x){return commit(nvs_set_u8(h,k,x));}
    bool field(const char* k,float x){return commit(nvs_set_blob(h,k,&x,sizeof(x)));}
    template<size_t N> bool field(const char* k,const uint8_t (&x)[N]){return commit(nvs_set_blob(h,k,x,N));}
};

struct Verify {
    nvs_handle_t h;
    uint8_t* scratch;
    template<size_t N> bool field(const char* k,const char (&s)[N]){
        size_t n=N;
        return nvs_get_str(h,k,reinterpret_cast<char*>(scratch),&n)==ESP_OK &&
               n==strlen(s)+1 && memcmp(scratch,s,n)==0;
    }
    bool field(const char* k,uint16_t x){uint16_t v=0;return nvs_get_u16(h,k,&v)==ESP_OK&&v==x;}
    bool field(const char* k,uint8_t x){uint8_t v=0;return nvs_get_u8(h,k,&v)==ESP_OK&&v==x;}
    bool field(const char* k,float x){return blob(k,&x,sizeof(x));}
    template<size_t N> bool field(const char* k,const uint8_t (&x)[N]){return blob(k,x,N);}
    bool blob(const char* k,const void* x,size_t expected){
        size_t n=expected;
        return nvs_get_blob(h,k,scratch,&n)==ESP_OK&&n==expected&&memcmp(scratch,x,n)==0;
    }
};

inline SaveResult save(const AppConfig& c,const char* ns){
    Validate validate;
    if(!ns||!visit(c,validate))return SaveResult::InvalidInput;
    // Allocate before the first write. Scratch may contain secrets; clear it
    // with volatile stores before deallocation. No extra copy of AppConfig.
    struct Scratch {
        std::unique_ptr<uint8_t[]> p{new(std::nothrow) uint8_t[kScratch]};
        ~Scratch(){if(p){volatile uint8_t* q=p.get();for(size_t i=0;i<kScratch;++i)q[i]=0;}}
    } scratch;
    if(!scratch.p)return SaveResult::NoMemory;
    Handle writer;
    if(!writer.open(ns,NVS_READWRITE))return SaveResult::OpenWrite;
    Write write{writer.get()};
    if(!visit(c,write))return SaveResult::WriteOrCommit;
    writer.close();
    Handle reader;
    if(!reader.open(ns,NVS_READONLY))return SaveResult::OpenRead;
    Verify verify{reader.get(),scratch.p.get()};
    if(!visit(c,verify))return SaveResult::Verify;
    return SaveResult::Ok;
}
}

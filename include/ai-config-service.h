#pragma once
#include "ai-config-validator.h"
namespace ai_cfg {
inline const char* statusName(Status s){
    switch(s){
    case Status::Ok:return "ok"; case Status::Missing:return "missing";
    case Status::Invalid:return "invalid"; case Status::Unsupported:return "unsupported";
    case Status::Io:return "io"; case Status::NoSpace:return "no_space";
    case Status::NoMemory:return "no_memory"; case Status::Conflict:return "conflict";
    case Status::Unchanged:return "unchanged"; case Status::InvalidInput:return "invalid_input";
    }
    return "unknown";
}
inline const char* defaultsV1(){
    return R"AICFG({"schemaVersion":1,"engine":{"provider":"openai","model":"","route":"direct"},"profile":{"name":"Monitoring assistant","objectives":"","instructions":"","language":"en"},"knowledge":{"equipment":"","context":""},"memory":{"primary":"device","maxInteractions":5,"textKiB":4},"analysis":{"enabled":false,"policy":"manual-read-only"}})AICFG";
}
struct Effective {
    Status storage=Status::Missing;
    uint32_t revision=0;
    size_t size=0;
    bool fromStorage=false;
};
// Single-owner service. Caller owns the buffer. No automatic write on boot,
// missing/corrupt record or storage error. Defaults are inactive and local only.
class ConfigService {
    Store store_;
public:
    explicit ConfigService(Backend& b):store_(b,validateConfigV1){}
    Effective load(uint8_t* out,size_t cap){
        Effective e;
        if(!out){e.storage=Status::InvalidInput;return e;}
        const Info i=store_.load(out,cap);
        e.storage=i.status;
        if(i.status==Status::Ok){
            e.revision=i.rev;e.size=i.size;e.fromStorage=true;return e;
        }
        const char* d=defaultsV1();
        const size_t n=strlen(d);
        if(n>cap)return e;
        memcpy(out,d,n);e.size=n;
        return e;
    }
    Status save(const uint8_t* p,size_t n,uint32_t rev){return store_.save(p,n,rev);}
    bool resetAi(){return store_.resetAi();}
};
}

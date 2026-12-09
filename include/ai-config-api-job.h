#pragma once
// Stage 2.4a: transport-independent single-operation API coordinator.
// All methods except execute() require the external owner lock. execute() may
// run without it ONLY after claim(); no other caller may mutate Running state.
#include "ai-config-service.h"
namespace ai_cfg {
constexpr size_t kApiWriteMax=2048; // initial physical budget, storage cap remains 4096
constexpr uint32_t kReceiveMs=10000, kResultMs=30000, kQueueMs=15000;
enum class Phase { Idle, Receiving, Queued, Running, Done };
enum class Op { ReadConfig, SaveConfig };
struct Reply {
    unsigned http=503;
    Status storage=Status::Io;
    uint32_t revision=0;
    bool fromStorage=false;
    bool hasConfig=false;
    size_t size=0;
};
inline unsigned httpStatus(Status s){
    switch(s){
    case Status::Ok:case Status::Unchanged:return 200;
    case Status::InvalidInput:return 400;
    case Status::Conflict:case Status::Invalid:case Status::Unsupported:return 409;
    case Status::NoSpace:return 507;
    case Status::Missing:return 404;
    default:return 503;
    }
}
inline bool parseRevision(const char* p,size_t n,uint32_t& out){
    if(!p||!n||n>10||(n>1&&p[0]=='0'))return false;
    uint32_t v=0;
    for(size_t i=0;i<n;++i){
        if(p[i]<'0'||p[i]>'9')return false;
        const uint32_t d=uint32_t(p[i]-'0');
        if(v>(UINT32_MAX-d)/10u)return false;
        v=v*10u+d;
    }
    out=v;return true;
}
class ApiJob {
    Phase phase_=Phase::Idle;
    Op op_=Op::ReadConfig;
    uint32_t ticket_=0, stamp_=0, expected_=0;
    size_t total_=0, received_=0;
    uintptr_t receiver_=0; // identity only, never dereferenced
    std::unique_ptr<uint8_t[]> data_;
    Reply reply_;
    void clear(){
        data_.reset();phase_=Phase::Idle;receiver_=0;total_=received_=0;reply_=Reply{};
    }
public:
    Phase phase()const{return phase_;}
    uint32_t ticket()const{return ticket_;}
    bool receiving(uintptr_t who)const{return phase_==Phase::Receiving&&receiver_==who;}
    void expire(uint32_t now){
        const uint32_t age=now-stamp_;
        if((phase_==Phase::Receiving&&age>=kReceiveMs)||(phase_==Phase::Done&&age>=kResultMs))clear();
        else if(phase_==Phase::Queued&&age>=kQueueMs){
            data_.reset();reply_=Reply{};phase_=Phase::Done;stamp_=now;
        }
        // Running cannot be cancelled: commit may have happened.
    }
    unsigned begin(Op op,uintptr_t who,size_t size,uint32_t expected,uint32_t now,uint32_t& id){
        expire(now);
        // Result can be read repeatedly during retention. A new operation may
        // replace it; callers must poll their ticket before issuing another.
        if(phase_!=Phase::Idle&&phase_!=Phase::Done)return 503;
        if(op==Op::SaveConfig&&(!who||!size||size>kApiWriteMax))return size>kApiWriteMax?413:400;
        if(ticket_==UINT32_MAX)return 503; // no ticket wrap in one boot
        std::unique_ptr<uint8_t[]> p(new(std::nothrow) uint8_t[op==Op::ReadConfig?kPayloadMax:size]);
        if(!p)return 503;
        clear();data_=std::move(p);++ticket_;id=ticket_;op_=op;stamp_=now;
        expected_=expected;total_=size;receiver_=who;
        phase_=op==Op::ReadConfig?Phase::Queued:Phase::Receiving;
        return 202;
    }
    bool append(uintptr_t who,const uint8_t* p,size_t n,size_t index,size_t total,uint32_t now){
        expire(now);
        if(!receiving(who))return false;
        if(!p||!n||total!=total_||index!=received_||n>total_-received_){clear();return false;}
        memcpy(data_.get()+received_,p,n);received_+=n;return true;
    }
    bool submit(uintptr_t who,uint32_t now,uint32_t& id){
        expire(now);
        if(!receiving(who))return false;
        if(received_!=total_){clear();return false;}
        id=ticket_;receiver_=0;phase_=Phase::Queued;stamp_=now;return true;
    }
    void disconnect(uintptr_t who){if(receiving(who))clear();}
    bool claim(uint32_t now){expire(now);if(phase_!=Phase::Queued)return false;phase_=Phase::Running;return true;}
    // Only the loop owner calls this; other callers only observe Running.
    void execute(ConfigService& svc){
        if(phase_!=Phase::Running)return;
        Reply r;
        if(op_==Op::ReadConfig){
            const Effective e=svc.load(data_.get(),kPayloadMax);
            r.storage=e.storage;r.revision=e.revision;r.fromStorage=e.fromStorage;
            r.hasConfig=e.size>0;r.size=e.size;
            r.http=e.storage==Status::Ok||e.storage==Status::Missing?200:httpStatus(e.storage);
        }else{
            const Status s=svc.save(data_.get(),total_,expected_);
            r.storage=s;r.http=httpStatus(s);
            if(s==Status::Ok){r.revision=expected_+1;r.fromStorage=true;}
            else if(s==Status::Unchanged){r.revision=expected_;r.fromStorage=true;}
            data_.reset(); // no candidate echo
        }
        reply_=r;
    }
    void finish(uint32_t now){if(phase_==Phase::Running){phase_=Phase::Done;stamp_=now;}}
    unsigned result(uint32_t id,uint32_t now,Reply& out,const uint8_t*& config){
        expire(now);config=nullptr;
        if(!id||id!=ticket_||phase_==Phase::Idle||phase_==Phase::Receiving)return 404;
        if(phase_!=Phase::Done)return 202;
        out=reply_;if(out.hasConfig)config=data_.get();return out.http;
    }
};
}

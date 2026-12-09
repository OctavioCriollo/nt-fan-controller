#pragma once
// Transport-independent ownership of configuration / flash operations.
// Shared by general/AI configuration, OTA, reboot and physical reset. No I/O inside.
#include <atomic>
#include <stdint.h>

namespace nt_persist {
enum class Kind : uint32_t { Idle=0, General=1, Ai=2, Ota=3, Reset=4, Reboot=5, RebootPending=6, RecoveryRequired=7 };
enum class Finish { Idle, RebootPending, RecoveryRequired };

class Gate {
    static constexpr uint32_t mask=15u;
    static constexpr uint32_t maxGeneration=UINT32_MAX>>4;
    std::atomic<uint32_t> state_{0};
    static Kind kind(uint32_t v){return static_cast<Kind>(v&mask);}
    static bool requestKind(Kind k){
        return k==Kind::General||k==Kind::Ai||k==Kind::Ota||k==Kind::Reset||k==Kind::Reboot;
    }
public:
    class Lease {
        friend class Gate;
        const Gate* gate_=nullptr;
        uint32_t word_=0;
        Lease(const Gate* g,uint32_t w):gate_(g),word_(w){}
    public:
        Lease()=default;
        explicit operator bool()const{return gate_!=nullptr&&word_!=0;}
        Kind operation()const{return Gate::kind(word_);}
    };
    Gate()=default;
    Gate(const Gate&)=delete;
    Gate& operator=(const Gate&)=delete;
    Kind owner()const{return kind(state_.load(std::memory_order_acquire));}
    Lease tryAcquire(Kind k){
        if(!requestKind(k))return {};
        uint32_t old=state_.load(std::memory_order_acquire);
        if(kind(old)!=Kind::Idle||(old>>4)==maxGeneration)return {};
        const uint32_t next=(((old>>4)+1u)<<4)|static_cast<uint32_t>(k);
        if(!state_.compare_exchange_strong(old,next,std::memory_order_acq_rel,std::memory_order_acquire))return {};
        return Lease(this,next);
    }
    // Explicit physical BOOT recovery only, after completed/aborted I/O.
    Lease tryPhysicalReset(){
        uint32_t old=state_.load(std::memory_order_acquire);
        if((kind(old)!=Kind::Idle&&kind(old)!=Kind::RecoveryRequired)||(old>>4)==maxGeneration)return {};
        const uint32_t next=(((old>>4)+1u)<<4)|static_cast<uint32_t>(Kind::Reset);
        if(!state_.compare_exchange_strong(old,next,std::memory_order_acq_rel,std::memory_order_acquire))return {};
        return Lease(this,next);
    }
    bool current(const Lease& l)const{
        return l.gate_==this&&bool(l)&&state_.load(std::memory_order_acquire)==l.word_;
    }
    bool finish(const Lease& l,Finish disposition=Finish::Idle){
        if(l.gate_!=this||!l||!requestKind(l.operation()))return false;
        Kind next;
        switch(disposition){
        case Finish::Idle:next=Kind::Idle;break;
        case Finish::RebootPending:
            if(l.operation()==Kind::Ai)return false;
            next=Kind::RebootPending;break;
        case Finish::RecoveryRequired:next=Kind::RecoveryRequired;break;
        default:return false;
        }
        uint32_t old=l.word_;
        return state_.compare_exchange_strong(old,(l.word_&~mask)|static_cast<uint32_t>(next),
            std::memory_order_acq_rel,std::memory_order_acquire);
    }
    // No generic release of terminal states. Recovery requires physical BOOT.
};
inline Gate& sharedGate(){static Gate gate;return gate;}
}

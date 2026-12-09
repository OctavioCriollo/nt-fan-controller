#pragma once
// Stage 2.3a: bounded dual-slot non-secret record store. No network/control I/O.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <memory>
#include <new>
namespace ai_cfg {
constexpr size_t kPayloadMax=4096; // provisional cap; actual board capacity gate pending
constexpr size_t kHeader=20, kRecordMax=kHeader+kPayloadMax;
constexpr size_t kReserveEntries=128; // conservative shared-NVS headroom; not a guarantee
enum class Status { Ok, Missing, Invalid, Unsupported, Io, NoSpace, NoMemory, Conflict, Unchanged, InvalidInput };
enum class Read { Ok, Missing, TooLarge, Io };
using Validator=bool(*)(const uint8_t*,size_t);
struct Backend {
    virtual ~Backend()=default;
    virtual Read read(unsigned slot,uint8_t* out,size_t cap,size_t& length)=0;
    virtual bool canWrite(size_t length)=0;
    virtual bool write(unsigned slot,const uint8_t* data,size_t length)=0;
    virtual bool clearAi()=0; // AI namespace only
};
inline uint32_t get32(const uint8_t* p){
    return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
inline void put32(uint8_t* p,uint32_t x){for(unsigned i=0;i<4;++i)p[i]=uint8_t(x>>(8*i));}
inline uint32_t checksum(const uint8_t* p,size_t n){
    uint32_t crc=0xffffffffu;
    for(size_t i=0;i<n;++i){
        crc^=(i>=16&&i<20)?0:p[i];
        for(unsigned j=0;j<8;++j)crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
    }
    return ~crc;
}
struct Info {Status status=Status::Missing;uint32_t rev=0;size_t size=0;unsigned slot=0;};
class Store {
    Backend& b_; Validator validator_;
    Info inspect(unsigned slot,uint8_t* work){
        Info i;i.slot=slot;size_t n=0;
        const Read r=b_.read(slot,work,kRecordMax,n);
        if(r==Read::Missing)return i;
        if(r==Read::Io){i.status=Status::Io;return i;}
        i.status=Status::Invalid;
        if(r!=Read::Ok||n<kHeader||n>kRecordMax||memcmp(work,"AICF",4))return i;
        if(get32(work+4)!=1){i.status=Status::Unsupported;return i;}
        i.rev=get32(work+8);i.size=get32(work+12);
        if(!i.rev||!i.size||i.size>kPayloadMax||n!=kHeader+i.size||
           checksum(work,n)!=get32(work+16)||!validator_(work+kHeader,i.size))return i;
        i.status=Status::Ok;return i;
    }
    Info select(uint8_t* work){
        const Info a=inspect(0,work),b=inspect(1,work);
        Info i;
        if(a.status==Status::Unsupported||b.status==Status::Unsupported){i.status=Status::Unsupported;return i;}
        if(a.status==Status::Io||b.status==Status::Io){i.status=Status::Io;return i;}
        if(a.status==Status::Ok&&b.status==Status::Ok){
            if(a.rev==b.rev){i.status=Status::Conflict;return i;}
            return a.rev>b.rev?a:b;
        }
        if(a.status==Status::Ok)return a;
        if(b.status==Status::Ok)return b;
        i.status=a.status==Status::Missing&&b.status==Status::Missing?Status::Missing:Status::Invalid;
        return i;
    }
public:
    Store(Backend& b,Validator v):b_(b),validator_(v){}
    // All operations must be serialized by one owner. Caller owns output.
    Info load(uint8_t* out,size_t cap){
        Info i;
        if(!validator_||!out){i.status=Status::InvalidInput;return i;}
        std::unique_ptr<uint8_t[]> w(new(std::nothrow) uint8_t[kRecordMax]);
        if(!w){i.status=Status::NoMemory;return i;}
        i=select(w.get());if(i.status!=Status::Ok)return i;
        if(i.size>cap){i.status=Status::NoSpace;return i;}
        const Info again=inspect(i.slot,w.get());
        if(again.status!=Status::Ok||again.rev!=i.rev||again.size!=i.size){i.status=Status::Io;return i;}
        memcpy(out,w.get()+kHeader,i.size);return i;
    }
    // Candidate validated before writes. expected=0 only on empty namespace.
    Status save(const uint8_t* data,size_t n,uint32_t expected){
        if(!validator_||!data||!n||n>kPayloadMax||!validator_(data,n))return Status::InvalidInput;
        std::unique_ptr<uint8_t[]> w(new(std::nothrow) uint8_t[kRecordMax]);
        if(!w)return Status::NoMemory;
        const Info i=select(w.get());
        if(i.status!=Status::Ok&&i.status!=Status::Missing)return i.status;
        if(i.rev!=expected||i.rev==0xffffffffu)return Status::Conflict;
        if(i.status==Status::Ok){
            const Info again=inspect(i.slot,w.get());
            if(again.status!=Status::Ok||again.rev!=i.rev||again.size!=i.size)return Status::Io;
            if(i.size==n&&!memcmp(w.get()+kHeader,data,n))return Status::Unchanged;
        }
        const unsigned target=i.status==Status::Missing?0:1-i.slot;
        const size_t length=kHeader+n;
        if(!b_.canWrite(length))return Status::NoSpace;
        memcpy(w.get(),"AICF",4);put32(w.get()+4,1);put32(w.get()+8,i.rev+1);
        put32(w.get()+12,uint32_t(n));put32(w.get()+16,0);
        memcpy(w.get()+kHeader,data,n);put32(w.get()+16,checksum(w.get(),length));
        if(!b_.write(target,w.get(),length))return Status::Io; // uncertain commit: reload before retry
        const Info verify=inspect(target,w.get());
        if(verify.status!=Status::Ok||verify.rev!=i.rev+1||verify.size!=n||memcmp(w.get()+kHeader,data,n))return Status::Io;
        return Status::Ok;
    }
    bool resetAi(){return b_.clearAi();}
};
}

#include "ai-config-record.h"
#include <assert.h>
#include <vector>
#include <stdio.h>
using namespace ai_cfg;
struct Fake final:Backend{
    std::vector<uint8_t> slots[2];bool room=true,fail=false,partial=false,io=false;unsigned writes=0;int fanctl=42;
    Read read(unsigned s,uint8_t* p,size_t cap,size_t& n) override{
        n=slots[s].size();if(io)return Read::Io;if(!n)return Read::Missing;if(n>cap)return Read::TooLarge;
        memcpy(p,slots[s].data(),n);return Read::Ok;
    }
    bool canWrite(size_t) override{return room;}
    bool write(unsigned s,const uint8_t* p,size_t n) override{
        ++writes;if(fail){if(partial)slots[s].assign(p,p+n/2);return false;}
        slots[s].assign(p,p+n);return true;
    }
    bool clearAi() override{slots[0].clear();slots[1].clear();return true;}
};
// Storage isolation tests use fake validator; firmware schema parser is a later gate.
bool valid(const uint8_t* p,size_t n){return n>=2&&p[0]=='{'&&p[n-1]=='}';}
int main(){
    Fake b;Store s(b,valid);uint8_t out[kPayloadMax];
    const uint8_t a[]="{a}",z[]="{z}",x[]="{x}";
    assert(s.load(out,sizeof out).status==Status::Missing);
    assert(s.save(a,3,0)==Status::Ok);assert(s.load(out,sizeof out).rev==1&&!memcmp(out,a,3));
    assert(s.save(a,3,1)==Status::Unchanged&&b.writes==1);
    assert(s.save(z,3,0)==Status::Conflict);
    assert(s.save(z,3,1)==Status::Ok);Store reboot(b,valid);
    assert(reboot.load(out,sizeof out).rev==2&&!memcmp(out,z,3));
    assert(reboot.load(out,2).status==Status::NoSpace);
    b.room=false;assert(s.save(x,3,2)==Status::NoSpace);b.room=true;
    b.fail=true;b.partial=true;assert(s.save(x,3,2)==Status::Io);b.fail=false;
    assert(s.load(out,sizeof out).rev==2&&!memcmp(out,z,3));
    assert(s.save(x,3,2)==Status::Ok);b.slots[0][16]^=1;
    assert(s.load(out,sizeof out).rev==2&&!memcmp(out,z,3));
    b.slots[1][4]=2;assert(s.load(out,sizeof out).status==Status::Unsupported);
    assert(s.save(x,3,2)==Status::Unsupported);
    assert(s.resetAi()&&b.fanctl==42&&s.load(out,sizeof out).status==Status::Missing);
    b.io=true;assert(s.load(out,sizeof out).status==Status::Io);b.io=false;
    assert(s.save(reinterpret_cast<const uint8_t*>("x"),1,0)==Status::InvalidInput);
    std::vector<uint8_t> large(kPayloadMax+1,'x');large.front()='{';large.back()='}';
    assert(s.save(large.data(),large.size(),0)==Status::InvalidInput);
    large.resize(kPayloadMax);large.back()='}';assert(s.save(large.data(),large.size(),0)==Status::Ok);
    assert(s.load(out,sizeof out).size==kPayloadMax);
    assert(s.resetAi());b.slots[0]={1,2,3};assert(s.load(out,sizeof out).status==Status::Invalid);
    assert(s.save(a,3,0)==Status::Invalid); // explicit recovery/reset, not destructive overwrite
    puts("PASS: AI record round-trip, reboot model, bounds, revision, no-op, capacity, failed write, corruption, unknown format, reset isolation and I/O");
}

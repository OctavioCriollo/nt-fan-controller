#include "ai-config-service.h"
#include <assert.h>
#include <stdio.h>
#include <vector>
using namespace ai_cfg;
struct Fake:Backend{
    std::vector<uint8_t> slot[2];bool io=false;int writes=0;
    Read read(unsigned s,uint8_t* p,size_t cap,size_t& n) override{
        n=slot[s].size();if(io)return Read::Io;if(!n)return Read::Missing;if(n>cap)return Read::TooLarge;
        memcpy(p,slot[s].data(),n);return Read::Ok;
    }
    bool canWrite(size_t) override{return true;}
    bool write(unsigned s,const uint8_t* p,size_t n) override{++writes;slot[s].assign(p,p+n);return true;}
    bool clearAi() override{slot[0].clear();slot[1].clear();return true;}
};
int main(){
    Fake b;ConfigService s(b);uint8_t out[kPayloadMax];
    const char* d=defaultsV1();const size_t n=strlen(d);
    assert(validateConfigV1(reinterpret_cast<const uint8_t*>(d),n));
    Effective e=s.load(out,sizeof out);
    assert(e.storage==Status::Missing&&!e.fromStorage&&e.revision==0&&e.size==n&&b.writes==0);
    assert(!memcmp(out,d,n));
    assert(s.load(out,1).size==0);
    assert(s.save(out,n,0)==Status::Ok); // short-buffer load did not overwrite prior bytes
    ConfigService reboot(b);e=reboot.load(out,sizeof out);
    assert(e.storage==Status::Ok&&e.fromStorage&&e.revision==1&&e.size==n);
    b.slot[0][16]^=1;e=reboot.load(out,sizeof out);
    assert(e.storage==Status::Invalid&&!e.fromStorage&&e.size==n&&b.writes==1);
    assert(s.save(out,n,0)==Status::Invalid);
    b.io=true;e=s.load(out,sizeof out);
    assert(e.storage==Status::Io&&!e.fromStorage&&e.size==n&&b.writes==1);
    b.io=false;assert(s.resetAi());assert(s.load(out,sizeof out).storage==Status::Missing);
    puts("PASS: AI config service inactive defaults, no boot writes, strict save/load, corrupt/I/O fallback and explicit reset");
    // Emit defaults for byte-for-byte schema fixture comparison.
    puts(d);
}

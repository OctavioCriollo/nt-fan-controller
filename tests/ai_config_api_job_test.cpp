#include "ai-config-api-job.h"
#include <assert.h>
#include <stdio.h>
#include <vector>
using namespace ai_cfg;
struct Fake:Backend{
    std::vector<uint8_t> slots[2];bool space=true;bool fail=false;unsigned writes=0;
    Read read(unsigned s,uint8_t* p,size_t cap,size_t& n) override{
        n=slots[s].size();if(!n)return Read::Missing;if(n>cap)return Read::TooLarge;
        memcpy(p,slots[s].data(),n);return Read::Ok;
    }
    bool canWrite(size_t) override{return space;}
    bool write(unsigned s,const uint8_t* p,size_t n) override{++writes;if(fail)return false;slots[s].assign(p,p+n);return true;}
    bool clearAi() override{slots[0].clear();slots[1].clear();return true;}
};
int main(){
    uint32_t rev=0;assert(parseRevision("0",1,rev)&&rev==0);
    assert(parseRevision("4294967295",10,rev)&&rev==UINT32_MAX);
    assert(!parseRevision("4294967296",10,rev)&&!parseRevision("01",2,rev)&&!parseRevision("-1",2,rev)&&!parseRevision("1x",2,rev));
    Fake b;ConfigService svc(b);ApiJob j;Reply r;const uint8_t* p=nullptr;
    uint32_t id=0,other=0;const char* d=defaultsV1();size_t n=strlen(d);auto raw=reinterpret_cast<const uint8_t*>(d);
    assert(j.begin(Op::ReadConfig,0,0,0,0,id)==202&&id==1);
    assert(j.result(id,1,r,p)==202&&j.begin(Op::ReadConfig,0,0,0,1,other)==503);
    assert(j.claim(2));j.execute(svc);assert(j.result(id,2,r,p)==202);j.finish(3);
    assert(j.result(id,3,r,p)==200&&r.storage==Status::Missing&&r.revision==0&&r.size==n&&!memcmp(p,d,n)&&b.writes==0);
    assert(j.begin(Op::SaveConfig,11,n,0,4,id)==202&&id==2);
    assert(!j.append(12,raw,10,0,n,4));assert(j.append(11,raw,10,0,n,4));assert(j.append(11,raw+10,n-10,10,n,5));
    assert(j.submit(11,6,id));j.disconnect(11);assert(j.claim(7));j.execute(svc);j.finish(8);
    assert(j.result(id,9,r,p)==200&&r.revision==1&&r.storage==Status::Ok&&!p&&b.writes==1);
    assert(j.begin(Op::SaveConfig,11,n,0,10,id)==202);assert(j.append(11,raw,n,0,n,10));assert(j.submit(11,10,id));assert(j.claim(11));j.execute(svc);j.finish(12);
    assert(j.result(id,12,r,p)==409&&b.writes==1);
    assert(j.begin(Op::SaveConfig,11,n,1,13,id)==202);assert(j.append(11,raw,n,0,n,13));assert(j.submit(11,13,id));assert(j.claim(14));j.execute(svc);j.finish(15);
    assert(j.result(id,15,r,p)==200&&r.storage==Status::Unchanged&&r.revision==1&&b.writes==1);
    assert(j.begin(Op::SaveConfig,11,kApiWriteMax+1,1,16,id)==413);
    assert(j.begin(Op::SaveConfig,11,n,1,17,id)==202);j.disconnect(11);assert(j.phase()==Phase::Idle);
    assert(j.begin(Op::SaveConfig,11,n,1,18,id)==202);assert(!j.append(11,raw,n,1,n,18));assert(j.phase()==Phase::Idle);
    assert(j.begin(Op::SaveConfig,11,n,1,19,id)==202);j.expire(19+kReceiveMs);assert(j.phase()==Phase::Idle);
    assert(j.begin(Op::ReadConfig,0,0,0,20000,id)==202);j.expire(20000+kQueueMs);assert(j.result(id,35000,r,p)==503);
    j.expire(35000+kResultMs);assert(j.result(id,65000,r,p)==404);
    const uint8_t invalid[]="{}";
    assert(j.begin(Op::SaveConfig,11,2,1,65001,id)==202);assert(j.append(11,invalid,2,0,2,65001));assert(j.submit(11,65001,id));assert(j.claim(65002));j.execute(svc);j.finish(65003);assert(j.result(id,65003,r,p)==400&&b.writes==1);
    puts("PASS: AI API single job, strict revision, chunks, disconnect, timeouts, read, save, stale revision, no-op and invalid data");
}

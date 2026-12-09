#include "ai-config-http-policy.h"
#include <assert.h>
#include <stdio.h>
#include <initializer_list>
using namespace ai_cfg;
int main(){
    unsigned checks=0;
    for(unsigned i=0;i<16;++i){
        bool auth=i&1,origin=i&2,same=i&4,custom=i&8;
        unsigned expected=!auth?401:((origin&&!same)||!custom?403:200);
        assert(accessPolicy(auth,origin,same,custom)==expected);++checks;
    }
    for(unsigned i=0;i<16;++i){
        bool enabled=i&1,json=i&2,epoch=i&4,rev=i&8;
        for(size_t n:{size_t(0),size_t(1),kApiWriteMax,kApiWriteMax+1,SIZE_MAX}){
            unsigned expected=!enabled?503:n>kApiWriteMax?413:!n?400:!json?415:!epoch?409:!rev?400:200;
            assert(writePolicy(enabled,n,json,epoch,rev)==expected);++checks;
        }
    }
    printf("PASS: %u HTTP metadata policy cases (not actual HTTP requests)\n",checks);
}

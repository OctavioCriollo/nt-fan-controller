#include "ai-config-validator.h"
#include <stdio.h>
int main(){
    uint8_t data[ai_cfg::kPayloadMax+1];size_t n=fread(data,1,sizeof data,stdin);
    return ai_cfg::validateConfigV1(data,n)?0:1;
}

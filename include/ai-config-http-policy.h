#pragma once
// Pure HTTP metadata rules shared by the firmware adapter and host tests.
// Transport parser/headers and Basic auth itself still require integration tests.
#include "ai-config-api-job.h"
namespace ai_cfg {
inline unsigned accessPolicy(bool authenticated,bool originPresent,bool sameOrigin,bool customHeader){
    if(!authenticated)return 401;
    return (originPresent&&!sameOrigin)||!customHeader?403:200;
}
inline unsigned writePolicy(bool enabled,size_t length,bool json,bool epochMatches,bool revisionValid){
    if(!enabled)return 503;
    if(length>kApiWriteMax)return 413;
    if(!length)return 400;
    if(!json)return 415;
    if(!epochMatches)return 409;
    return revisionValid?200:400;
}
}

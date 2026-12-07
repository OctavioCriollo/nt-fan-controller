#pragma once
#include <Arduino.h>
namespace ai_cfg {
// Runtime job interface; only API state lock is held, never during NVS I/O.
void apiInit();
void apiTick();
uint32_t apiEpoch();
unsigned apiRead(uint32_t& ticket);
unsigned apiStartWrite(uintptr_t owner,size_t size,uint32_t expected,uint32_t& ticket);
bool apiAppend(uintptr_t owner,const uint8_t* data,size_t len,size_t index,size_t total);
bool apiSubmit(uintptr_t owner,uint32_t& ticket);
void apiDisconnect(uintptr_t owner,uint32_t ticket);
void apiAbort(uintptr_t owner);
unsigned apiResult(uint32_t ticket,String& body);
bool apiWritesEnabled();
}

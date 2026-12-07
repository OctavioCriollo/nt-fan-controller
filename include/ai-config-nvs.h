#pragma once
#include "ai-config-record.h"
namespace ai_cfg {
// ESP-IDF backend. No boot/portal/reset hook yet; no NVS init/partition erase.
class NvsBackend final:public Backend {
public:
    Read read(unsigned slot,uint8_t* out,size_t cap,size_t& length) override;
    bool canWrite(size_t length) override;
    bool write(unsigned slot,const uint8_t* data,size_t length) override;
    bool clearAi() override;
};
}

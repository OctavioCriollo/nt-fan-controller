#include "ai-config-nvs.h"
#include <nvs.h>
#include <esp_err.h>
namespace ai_cfg {
namespace {
constexpr const char* kNamespace="ai_cfg";
constexpr const char* kPartition="nvs";
const char* key(unsigned s){return s==0?"slot0":"slot1";}
}
Read NvsBackend::read(unsigned slot,uint8_t* out,size_t cap,size_t& length){
    length=0;if(slot>1||!out)return Read::Io;
    nvs_handle_t h;
    esp_err_t e=nvs_open_from_partition(kPartition,kNamespace,NVS_READONLY,&h);
    if(e==ESP_ERR_NVS_NOT_FOUND)return Read::Missing;
    if(e!=ESP_OK)return Read::Io;
    e=nvs_get_blob(h,key(slot),nullptr,&length);
    if(e==ESP_ERR_NVS_NOT_FOUND){nvs_close(h);return Read::Missing;}
    if(e!=ESP_OK){nvs_close(h);return Read::Io;}
    if(length>cap){nvs_close(h);return Read::TooLarge;}
    size_t actual=length;
    e=nvs_get_blob(h,key(slot),out,&actual);nvs_close(h);
    return e==ESP_OK&&actual==length?Read::Ok:Read::Io;
}
bool NvsBackend::capacity(Capacity& out){
    nvs_stats_t s{};
    if(nvs_get_stats(kPartition,&s)!=ESP_OK)return false;
    out.total=s.total_entries;out.used=s.used_entries;out.free=s.free_entries;return true;
}
bool NvsBackend::canWrite(size_t length){
    if(length>kRecordMax||length<kHeader)return false;
    nvs_stats_t s{};
    if(nvs_get_stats(kPartition,&s)!=ESP_OK)return false;
    // Conservative estimate: actual fragmentation/GC may still reject the write.
    const size_t needed=(length+31)/32+8;
    return s.free_entries>=needed+kReserveEntries;
}
bool NvsBackend::write(unsigned slot,const uint8_t* data,size_t length){
    if(slot>1||!data||!canWrite(length))return false;
    nvs_handle_t h;
    if(nvs_open_from_partition(kPartition,kNamespace,NVS_READWRITE,&h)!=ESP_OK)return false;
    esp_err_t e=nvs_set_blob(h,key(slot),data,length);
    if(e==ESP_OK)e=nvs_commit(h);
    nvs_close(h);return e==ESP_OK;
}
bool NvsBackend::clearAi(){
    nvs_handle_t h;
    esp_err_t e=nvs_open_from_partition(kPartition,kNamespace,NVS_READONLY,&h);
    if(e==ESP_ERR_NVS_NOT_FOUND)return true;
    if(e!=ESP_OK)return false;
    nvs_close(h);
    if(nvs_open_from_partition(kPartition,kNamespace,NVS_READWRITE,&h)!=ESP_OK)return false;
    e=nvs_erase_all(h);if(e==ESP_OK)e=nvs_commit(h);
    nvs_close(h);return e==ESP_OK;
}
}

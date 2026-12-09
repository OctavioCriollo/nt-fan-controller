#include "fanctl-nvs-write.h"
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>
enum class Type{Str,U16,U8,Blob};
struct Value{Type type;std::vector<uint8_t> data;};
static std::map<std::string,Value> values;
static unsigned opens,closes,writes,commits,reads,failOpen,failWrite,failCommit,failRead,corruptRead;
static bool writer,reader;
static void reset(){
    values.clear();opens=closes=writes=commits=reads=failOpen=failWrite=failCommit=failRead=corruptRead=0;
    writer=reader=false;
}
esp_err_t nvs_open_from_partition(const char* p,const char* ns,nvs_open_mode_t m,nvs_handle_t* h){
    assert(!strcmp(p,"nvs")&&!strcmp(ns,"fanctl")&&!writer&&!reader);
    if(++opens==failOpen)return ESP_FAIL;
    writer=m==NVS_READWRITE;reader=!writer;*h=writer?1:2;return ESP_OK;
}
void nvs_close(nvs_handle_t h){assert((h==1&&writer)||(h==2&&reader));writer=reader=false;++closes;}
esp_err_t nvs_commit(nvs_handle_t h){assert(h==1&&writer);return ++commits==failCommit?ESP_FAIL:ESP_OK;}
static esp_err_t set(nvs_handle_t h,const char* k,const void* x,size_t n,Type t){
    assert(h==1&&writer);if(++writes==failWrite)return ESP_FAIL;
    const auto* p=static_cast<const uint8_t*>(x);values[k]=Value{t,{p,p+n}};return ESP_OK;
}
static esp_err_t get(nvs_handle_t h,const char* k,void* x,size_t* n,Type t){
    assert(h==2&&reader);if(++reads==failRead)return ESP_FAIL;
    auto i=values.find(k);if(i==values.end()||i->second.type!=t||*n<i->second.data.size())return ESP_FAIL;
    *n=i->second.data.size();memcpy(x,i->second.data.data(),*n);
    if(reads==corruptRead&&*n)static_cast<uint8_t*>(x)[0]^=1;
    return ESP_OK;
}
esp_err_t nvs_set_str(nvs_handle_t h,const char* k,const char* s){return set(h,k,s,strlen(s)+1,Type::Str);}
esp_err_t nvs_set_u16(nvs_handle_t h,const char* k,uint16_t x){return set(h,k,&x,sizeof(x),Type::U16);}
esp_err_t nvs_set_u8(nvs_handle_t h,const char* k,uint8_t x){return set(h,k,&x,sizeof(x),Type::U8);}
esp_err_t nvs_set_blob(nvs_handle_t h,const char* k,const void* x,size_t n){return set(h,k,x,n,Type::Blob);}
esp_err_t nvs_get_str(nvs_handle_t h,const char* k,char* x,size_t* n){return get(h,k,x,n,Type::Str);}
esp_err_t nvs_get_u16(nvs_handle_t h,const char* k,uint16_t* x){size_t n=sizeof(*x);return get(h,k,x,&n,Type::U16);}
esp_err_t nvs_get_u8(nvs_handle_t h,const char* k,uint8_t* x){size_t n=sizeof(*x);return get(h,k,x,&n,Type::U8);}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* k,void* x,size_t* n){return get(h,k,x,n,Type::Blob);}
int main(){
    using fanctl_nvs::SaveResult;
    AppConfig c{};strcpy(c.wifiSsid,"lab");strcpy(c.webPass,"synthetic");c.mqttPort=8883;c.highTemp=43;c.lowTemp=24;c.tempHysteresis=2;c.pubSecs=1;c.relayMap[0]=2;
    // Include empty strings and max-length certificate fixture.
    memset(c.caCert,'x',sizeof(c.caCert)-1);c.caCert[sizeof(c.caCert)-1]=0;
    unsigned cases=0;
    reset();assert(fanctl_nvs::save(c,"fanctl")==SaveResult::Ok);assert(opens==2&&closes==2&&writes==23&&commits==23&&reads==23&&values.size()==23);
    assert(values.at("wifiPass").type==Type::Str&&values.at("wifiPass").data==std::vector<uint8_t>{0});
    assert(values.at("mqttPort").type==Type::U16&&values.at("fanLogic").type==Type::U8&&values.at("tempHyst").type==Type::Blob&&values.at("relayMap").data.size()==4);
    ++cases;
    for(unsigned i=1;i<=23;++i){
        reset();failWrite=i;assert(fanctl_nvs::save(c,"fanctl")==SaveResult::WriteOrCommit);assert(writes==i&&commits==i-1&&reads==0&&closes==1);++cases;
        reset();failCommit=i;assert(fanctl_nvs::save(c,"fanctl")==SaveResult::WriteOrCommit);assert(writes==i&&commits==i&&reads==0&&closes==1);++cases;
        reset();failRead=i;assert(fanctl_nvs::save(c,"fanctl")==SaveResult::Verify);assert(writes==23&&reads==i&&closes==2);++cases;
        reset();corruptRead=i;assert(fanctl_nvs::save(c,"fanctl")==SaveResult::Verify);assert(writes==23&&reads==i&&closes==2);++cases;
    }
    reset();failOpen=1;assert(fanctl_nvs::save(c,"fanctl")==SaveResult::OpenWrite&&writes==0&&closes==0);++cases;
    reset();failOpen=2;assert(fanctl_nvs::save(c,"fanctl")==SaveResult::OpenRead&&writes==23&&closes==1);++cases;
    reset();memset(c.wifiSsid,'x',sizeof(c.wifiSsid));assert(fanctl_nvs::save(c,"fanctl")==SaveResult::InvalidInput&&opens==0);++cases;
    reset();assert(fanctl_nvs::save(c,nullptr)==SaveResult::InvalidInput&&opens==0);++cases;
    std::cout<<"PASS "<<cases<<" fanctl checked-writer cases (23 keys; set, commit, read and mismatch injections)\n";
}

#pragma once
#include <stdint.h>
#include <stddef.h>
typedef int esp_err_t;
constexpr esp_err_t ESP_OK=0, ESP_FAIL=-1;
typedef unsigned nvs_handle_t;
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
esp_err_t nvs_open_from_partition(const char*,const char*,nvs_open_mode_t,nvs_handle_t*);
void nvs_close(nvs_handle_t);
esp_err_t nvs_commit(nvs_handle_t);
esp_err_t nvs_set_str(nvs_handle_t,const char*,const char*);
esp_err_t nvs_set_u16(nvs_handle_t,const char*,uint16_t);
esp_err_t nvs_set_u8(nvs_handle_t,const char*,uint8_t);
esp_err_t nvs_set_blob(nvs_handle_t,const char*,const void*,size_t);
esp_err_t nvs_get_str(nvs_handle_t,const char*,char*,size_t*);
esp_err_t nvs_get_u16(nvs_handle_t,const char*,uint16_t*);
esp_err_t nvs_get_u8(nvs_handle_t,const char*,uint8_t*);
esp_err_t nvs_get_blob(nvs_handle_t,const char*,void*,size_t*);

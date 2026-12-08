/*config-NT.h — Persistent runtime configuration (NVS-backed).
==========================================================================
Item G of the modernization plan: parameters that previously required a
recompile (WiFi/MQTT credentials, temperature thresholds) now live in the
ESP32 NVS partition via Preferences.

- First boot: values fall back to the compile-time defaults in secrets.h,
  so flashing behaves exactly as before.
- After a save (e.g. from the web portal, item H), NVS wins and survives
  both reboots and reflashes.
- factoryReset() wipes the namespace back to compile-time defaults.
==========================================================================*/
#pragma once
#include <Preferences.h>
#include <esp_mac.h>
#include "secrets.h"

#ifndef WEB_ADMIN_PASS
#define WEB_ADMIN_PASS "changeme"
#endif

/*Factory credentials (public, documented in the installer manual, like any
networking gear). Changing them is OPTIONAL — TEMPORARILY, during the test
campaign (owner's decision, 2026-12-06): while either is still a factory
value the portal shows a reminder (banner + Security pill), it never blocks.
TODO before field deployment: re-enable the forced first-login change of the
portal password (ETSI EN 303 645 / UK PSTI accept a shared password only in
the factory-default state).
WEB_ADMIN_PASS is the pre-6.1 portal default: devices still on it are
treated as factory too. The BOOT button held 10 s restores these values.*/
#define FACTORY_WEB_PASS "ntfan-admin"
#define FACTORY_AP_PASS  "ntfan-setup"

#define CFG_NAMESPACE "fanctl"

#include "fanctl-config-fields.h"
#include "fanctl-nvs-write.h"

class ConfigStore {
private:
    Preferences _prefs;

    void _getStr(const char* key, char* dst, size_t dstLen, const char* dflt){
        String v = _prefs.getString(key, dflt);
        strlcpy(dst, v.c_str(), dstLen);
    }

public:
    AppConfig cfg;

    void load(){
        _prefs.begin(CFG_NAMESPACE, true);
        _getStr("wifiSsid",  cfg.wifiSsid,  sizeof(cfg.wifiSsid),  WIFI_SSID);
        _getStr("wifiPass",  cfg.wifiPass,  sizeof(cfg.wifiPass),  WIFI_PASSWORD);
        _getStr("mqttServer",cfg.mqttServer,sizeof(cfg.mqttServer),MQTT_SERVER);
        cfg.mqttPort = _prefs.getUShort("mqttPort", MQTT_PORT);
        _getStr("mqttUser",  cfg.mqttUser,  sizeof(cfg.mqttUser),  MQTT_CLIENT_USER);
        _getStr("mqttPass",  cfg.mqttPass,  sizeof(cfg.mqttPass),  MQTT_CLIENT_PASS);
        _getStr("webPass",   cfg.webPass,   sizeof(cfg.webPass),   FACTORY_WEB_PASS);
        cfg.highTemp = _prefs.getFloat("highTemp", 43.0f);
        cfg.lowTemp  = _prefs.getFloat("lowTemp",  24.0f);
        cfg.tempHysteresis = _prefs.getFloat("tempHyst", 3.0f);
        cfg.tzOffset = _prefs.getFloat("tzOffset", -5.0f);
        _getStr("mqttOper",  cfg.mqttOperator,  sizeof(cfg.mqttOperator),  "claro");
        _getStr("mqttCity",  cfg.mqttCity,      sizeof(cfg.mqttCity),      "guayaquil");
        _getStr("mqttSite",  cfg.mqttSite,      sizeof(cfg.mqttSite),      "RBS-000");
        _getStr("mqttSubsys",cfg.mqttSubsystem, sizeof(cfg.mqttSubsystem), "power");
        cfg.fanAlarmLogic = _prefs.getUChar("fanLogic", 0);
        if (_prefs.getBytes("relayMap", cfg.relayMap, sizeof(cfg.relayMap)) != sizeof(cfg.relayMap)){
            cfg.relayMap[0]=2; cfg.relayMap[1]=3; cfg.relayMap[2]=1; cfg.relayMap[3]=0;   /*door,fan,temp,free*/
        }
        cfg.pwmN = _prefs.getFloat("pwmN", 0.1f);
        cfg.pwmP = _prefs.getFloat("pwmP", 1.0f);
        _getStr("caCert", cfg.caCert, sizeof(cfg.caCert), "");
        cfg.pubSecs = _prefs.getUShort("pubSecs", 1);   /*default = today's 1 s cadence*/
        _getStr("apSsid", cfg.apSsid, sizeof(cfg.apSsid), "");
        _getStr("apPass", cfg.apPass, sizeof(cfg.apPass), FACTORY_AP_PASS);
        _prefs.end();
        /*Sanity: the AP must always be able to start (WPA2 needs 8..63) and
        the portal must always have a usable login.*/
        size_t apl = strlen(cfg.apPass);
        if (apl < 8 || apl > 63) strlcpy(cfg.apPass, FACTORY_AP_PASS, sizeof(cfg.apPass));
        if (strlen(cfg.webPass) < 8) strlcpy(cfg.webPass, FACTORY_WEB_PASS, sizeof(cfg.webPass));
        /*Sanity: a broken saved range must never disable cooling.*/
        if (!(isfinite(cfg.highTemp) && isfinite(cfg.lowTemp) && cfg.highTemp > cfg.lowTemp)) {
            cfg.highTemp = 43.0f; cfg.lowTemp = 24.0f;   /*also rejects a stored "inf"*/
        }
        if (cfg.mqttPort == 0) cfg.mqttPort = MQTT_PORT;
        /*The alarm reset band is limited to 20% of the configured range.*/
        float maxTempHysteresis =
            (float)((int)(((cfg.highTemp - cfg.lowTemp) * 2.0f) + 0.0001f)) / 10.0f;
        if (!(cfg.tempHysteresis >= 0.0f && cfg.tempHysteresis <= maxTempHysteresis))
            cfg.tempHysteresis = maxTempHysteresis < 3.0f ? maxTempHysteresis : 3.0f;
        /*Sanity: keep the UTC offset within the real-world range.*/
        if (!(cfg.tzOffset >= -12.0f && cfg.tzOffset <= 14.0f)) cfg.tzOffset = -5.0f;
        if (cfg.fanAlarmLogic > 3) cfg.fanAlarmLogic = 0;   /*guard the enum range*/
        for (int i = 0; i < 4; i++) if (cfg.relayMap[i] > 3) cfg.relayMap[i] = 0;
        /*Sanity: keep the PWM curve params in their valid ranges.*/
        if (!(cfg.pwmN >= 0.0f && cfg.pwmN <= 1.0f)) cfg.pwmN = 0.1f;
        if (!(cfg.pwmP >= 1.0f && cfg.pwmP <= 10.0f)) cfg.pwmP = 1.0f;
        if (cfg.pubSecs < 1 || cfg.pubSecs > 300) cfg.pubSecs = 1;
    }

    bool save(){
        // A false result is not a rollback; caller must treat flash as possibly
        // partially updated. Legacy live-config mutation is a separate gate.
        return fanctl_nvs::save(cfg,CFG_NAMESPACE)==fanctl_nvs::SaveResult::Ok;
    }
    /*Rescue-AP name: the configured one, or the factory "NT-FAN-XXXX" built
    from the last two bytes of the eFuse MAC (tells nearby boards apart).*/
    static String factoryApSsid() {
        uint8_t m[6]; esp_read_mac(m, ESP_MAC_WIFI_STA);
        char s[16]; snprintf(s, sizeof(s), "NT-FAN-%02X%02X", m[4], m[5]);
        return String(s);
    }
    String apSsidOrDefault() const {
        return cfg.apSsid[0] ? String(cfg.apSsid) : factoryApSsid();
    }
    /*True while the PORTAL password is still a public default (reminder
    banner in the portal). apFactory(): same for the rescue-AP password.*/
    bool factoryCreds() const {
        return !strcmp(cfg.webPass, FACTORY_WEB_PASS) ||
               !strcmp(cfg.webPass, WEB_ADMIN_PASS);
    }
    bool apFactory() const { return !strcmp(cfg.apPass, FACTORY_AP_PASS); }   /*reminder only*/

    void factoryReset(){
        _prefs.begin(CFG_NAMESPACE, false);
        _prefs.clear();
        _prefs.end();
        load();
    }
};

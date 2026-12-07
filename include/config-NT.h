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

struct AppConfig {
    char wifiSsid[33];
    char wifiPass[65];
    char mqttServer[65];
    uint16_t mqttPort;
    char mqttUser[33];
    char mqttPass[65];
    char webPass[64];        /*8..63 chars (was [33]: a valid 40-char password got truncated)*/
    float highTemp;   /*PWM = 100% at/above*/
    float lowTemp;    /*PWM = 0% at/below*/
    float tempHysteresis; /*High-temp alarm reset band in deg C*/
    float tzOffset;   /*UTC offset in hours for SNTP (e.g. -5.0 = Ecuador)*/
    /*MQTT topic: operator/city/site-MAC/subsystem/{telemetry,control}. The
    device MAC is appended to the site at boot, so it is globally unique and
    one firmware serves the whole fleet.*/
    char mqttOperator[24];   /*claro, cnt, tigo*/
    char mqttCity[24];       /*e.g. "quito", "guayaquil"*/
    char mqttSite[24];       /*RBS name; the MAC is appended automatically*/
    char mqttSubsystem[24];  /*power, generador, baterias, seguridad*/
    uint8_t fanAlarmLogic;   /*general fan alarm: 0=OR 1=AND 2=only FAN1 3=only FAN2*/
    uint8_t relayMap[4];     /*OUT1-4 -> signal: 0=free 1=tempAlarm 2=doorOpenAlarm 3=fanAlarm*/
    float pwmN;              /*PWM curve floor (0..1): fan minimum, held at/below lowTemp*/
    float pwmP;              /*PWM curve exponent (1..10): 1=linear, 2=parabolic*/
    char caCert[3072];       /*custom broker CA (PEM); empty = compiled-in factory CA*/
    uint16_t pubSecs;        /*MQTT publish interval in seconds (1..300)*/
    char apSsid[33];         /*rescue AP name; empty = factory "NT-FAN-XXXX" (MAC tail)*/
    char apPass[64];         /*rescue AP WPA2 key, 8..63 chars, must differ from webPass*/
};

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
        if (!_prefs.begin(CFG_NAMESPACE, false)) return false;
        _prefs.putString("wifiSsid",  cfg.wifiSsid);
        _prefs.putString("wifiPass",  cfg.wifiPass);
        _prefs.putString("mqttServer",cfg.mqttServer);
        _prefs.putUShort("mqttPort",  cfg.mqttPort);
        _prefs.putString("mqttUser",  cfg.mqttUser);
        _prefs.putString("mqttPass",  cfg.mqttPass);
        _prefs.putString("webPass",   cfg.webPass);
        _prefs.putFloat("highTemp",   cfg.highTemp);
        _prefs.putFloat("lowTemp",    cfg.lowTemp);
        _prefs.putFloat("tempHyst",   cfg.tempHysteresis);
        _prefs.putFloat("tzOffset",   cfg.tzOffset);
        _prefs.putString("mqttOper",  cfg.mqttOperator);
        _prefs.putString("mqttCity",  cfg.mqttCity);
        _prefs.putString("mqttSite",  cfg.mqttSite);
        _prefs.putString("mqttSubsys",cfg.mqttSubsystem);
        _prefs.putUChar("fanLogic",   cfg.fanAlarmLogic);
        _prefs.putBytes("relayMap",   cfg.relayMap, sizeof(cfg.relayMap));
        _prefs.putFloat("pwmN",       cfg.pwmN);
        _prefs.putFloat("pwmP",       cfg.pwmP);
        _prefs.putString("caCert",    cfg.caCert);
        _prefs.putUShort("pubSecs",   cfg.pubSecs);
        _prefs.putString("apSsid",    cfg.apSsid);
        _prefs.putString("apPass",    cfg.apPass);
        _prefs.end();
        return true;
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

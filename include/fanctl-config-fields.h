#pragma once
#include <stdint.h>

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

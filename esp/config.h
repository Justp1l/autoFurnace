#pragma once
#include <WiFi.h>

#include <PubSubClient.h>

/*---------------------- WiFi ----------------------*/
const char* SSID = "DOMRU_C5C4";
const char* WIFI_PASSWORD = "53063427";

const IPAddress localIp(192, 168, 0, 252);
// const IPAddress gateway(192, 168, 0, 1);
const IPAddress gateway(192, 168, 0, 1);
const IPAddress subnet(255, 255, 255, 0);
const IPAddress primaryDNS(8, 8, 8, 8);
const IPAddress secondaryDNS(8, 8, 4, 4);
/*--------------------------------------------------*/

/*---------------------- MQTT ----------------------*/
const char* MQTT_IP = "192.168.0.253";
const char* MQTT_USER = "ESP";
const char* MQTT_PASS = "onetwo";
/*--------------------------------------------------*/
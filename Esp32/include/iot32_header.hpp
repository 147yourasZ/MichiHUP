#pragma once
// ╔══════════════════════════════════════════════════════════════╗
// ║  iot32_header.hpp                                            ║
// ║  Cabecera central del proyecto modular                       ║
// ╚══════════════════════════════════════════════════════════════╝

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#include "iot32_settings.hpp"

// ──────────────────────────────────────────────
//  ESTRUCTURA DE LECTURA CONSOLIDADA
// ──────────────────────────────────────────────
struct SensorData {
    float ds1_temp;
    float ds2_temp;
    float bme_temp;
    float bme_hum;
    float bme_pres;
    int   luz;
    int   nivel_alto;
    int   nivel_bajo;
    bool  relay1;
    bool  relay2;
    bool  relay3;
    bool  mos1;
    bool  mos2;
    bool  mos3;
    bool  mos4;
};

// ──────────────────────────────────────────────
//  VARIABLES GLOBALES EXTERNAS
// ──────────────────────────────────────────────
extern bool gWifiConnected;
extern bool gMqttConnected;
extern bool gBmeOK;

extern bool gRelay1;
extern bool gRelay2;
extern bool gRelay3;
extern bool gMos1;
extern bool gMos2;
extern bool gMos3;
extern bool gMos4;

extern unsigned int gMqttPubCount;
#pragma once
// ╔══════════════════════════════════════════════════════════════╗
// ║  iot32_wifi.hpp                                              ║
// ║  Conexión y reconexión Wi-Fi                                 ║
// ╚══════════════════════════════════════════════════════════════╝

#include "iot32_header.hpp"

static const uint8_t  _WIFI_MAX_RETRIES   = 20;
static const uint16_t _WIFI_RETRY_DELAY   = 500;    // ms entre intentos
static const uint32_t _WIFI_RECHECK_MS    = 10000;  // ms entre chequeos en loop

static unsigned long _wifiLastCheck = 0;

// ──────────────────────────────────────────────
//  wifiBegin()
//  Conecta al SSID en gCfg. Bloquea hasta
//  conectar o agotar MAX_RETRIES.
// ──────────────────────────────────────────────
inline void wifiBegin() {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname("ESP32-IoT32");

    if (gCfg.wifi_static_ip) {
        IPAddress ip, gw, sn;
        ip.fromString(gCfg.wifi_ip);
        gw.fromString(gCfg.wifi_gw);
        sn.fromString(gCfg.wifi_sn);
        WiFi.config(ip, gw, sn);
        Serial.printf("[WiFi] IP estática: %s\n", gCfg.wifi_ip);
    }

    Serial.printf("[WiFi] Conectando a '%s'", gCfg.wifi_ssid);
    WiFi.begin(gCfg.wifi_ssid, gCfg.wifi_pass);

    uint8_t retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < _WIFI_MAX_RETRIES) {
        delay(_WIFI_RETRY_DELAY);
        Serial.print(".");
        retries++;
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        gWifiConnected = true;
        Serial.printf("[WiFi] Conectado | IP: %s | RSSI: %d dBm\n",
            WiFi.localIP().toString().c_str(), WiFi.RSSI());
    } else {
        gWifiConnected = false;
        Serial.println("[WiFi] FALLO — se reintentará en loop.");
    }
}

// ──────────────────────────────────────────────
//  wifiLoop()
//  Monitorea la conexión y reconecta si se cae.
//  Llamar desde loop() principal.
// ──────────────────────────────────────────────
inline void wifiLoop() {
    unsigned long now = millis();
    if (now - _wifiLastCheck < _WIFI_RECHECK_MS) return;
    _wifiLastCheck = now;

    if (WiFi.status() != WL_CONNECTED) {
        if (gWifiConnected) {
            Serial.println("[WiFi] Desconectado. Reconectando...");
            gWifiConnected = false;
        }
        WiFi.disconnect(true);
        WiFi.begin(gCfg.wifi_ssid, gCfg.wifi_pass);
    } else {
        if (!gWifiConnected) {
            gWifiConnected = true;
            Serial.printf("[WiFi] Reconectado | IP: %s\n",
                WiFi.localIP().toString().c_str());
        }
    }
}
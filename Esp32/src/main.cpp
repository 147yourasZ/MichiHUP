// ╔══════════════════════════════════════════════════════════════╗
// ║  main.cpp                                                    ║
// ║  Orquestador principal del nodo ESP32-S3                     ║
// ╚══════════════════════════════════════════════════════════════╝

#include <Arduino.h>
#include "iot32_header.hpp"
#include "iot32_settings.hpp"
#include "iot32_LedBlink.hpp"
#include "iot32_functions.hpp"
#include "iot32_wifi.hpp"
#include "iot32_mqtt.hpp"

// ── Instancia global de configuración (extern en iot32_settings.hpp) ──
IoT32Config gCfg;
unsigned int gMqttPubCount = 0;

// ── Buffer para comandos Serial ──
static String _serialBuf = "";

// ── Temporización de publicación MQTT ──
static unsigned long _lastPublish = 0;

// ══════════════════════════════════════════════
//  SETUP
// ══════════════════════════════════════════════
void setup() {
    Serial.begin(115200);
    delay(1500);

    Serial.println("\n╔═══════════════════════════════╗");
    Serial.println("║   ESP32-S3  IoT32  Node       ║");
    Serial.println("╚═══════════════════════════════╝");

    // 1 · Cargar configuración (NVS → defaults)
    if (!NVS::load(gCfg)) {
        Serial.println("[CFG] Sin datos en NVS → aplicando defaults.");
        settingsReset(gCfg);
        NVS::save(gCfg);
    } else {
        Serial.println("[CFG] Configuración cargada desde NVS.");
    }
    Serial.printf("[CFG] SSID: %s\n",    gCfg.wifi_ssid);
    Serial.printf("[CFG] Broker: %s:%u\n", gCfg.mqtt_server, gCfg.mqtt_port);
    Serial.printf("[CFG] Device UUID: %s\n", gCfg.mqtt_id);
    Serial.printf("[CFG] Intervalo pub: %lu ms\n", gCfg.mqtt_interval_ms);

    // 2 · LED de estado
    ledBlinkBegin();

    // 3 · Periféricos: pines, sensores, OLED, botones
    functionsBegin();

    // 4 · Wi-Fi
    wifiBegin();

    // 5 · MQTT
    mqttBegin();

    // 6 · Resumen inicial por Serial
    Serial.println("\n[MAIN] Sistema listo. Escribe: help");
    Serial.printf("[MAIN] Publicando en '%s' cada %lu ms\n",
        MQTT_TOPIC_PUB, gCfg.mqtt_interval_ms);
    Serial.println("════════════════════════════════\n");

    serialPrintStatus();
}

// ══════════════════════════════════════════════
//  LOOP
// ══════════════════════════════════════════════
void loop() {
    // ── Conexiones ──────────────────────────
    wifiLoop();
    mqttLoop();

    // ── Periféricos (botones + OLED) ────────
    functionsLoop();

    // ── LED de estado ───────────────────────
    ledBlinkLoop();

    // ── Publicación periódica ───────────────
    unsigned long now = millis();
    if (now - _lastPublish >= gCfg.mqtt_interval_ms) {
        _lastPublish = now;
        if (gWifiConnected && gMqttConnected) {
            mqttPublish();
        } else {
            Serial.printf("[MAIN] Pub omitida (WiFi:%d MQTT:%d)\n",
                gWifiConnected, gMqttConnected);
        }
    }

    // ── Comandos Serial ─────────────────────
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            if (_serialBuf.length() > 0) {
                serialProcessCommand(_serialBuf);
                _serialBuf = "";
            }
        } else {
            _serialBuf += c;
        }
    }

    delay(10);
}
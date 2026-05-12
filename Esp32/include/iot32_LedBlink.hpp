#pragma once
// ╔══════════════════════════════════════════════════════════════╗
// ║  iot32_LedBlink.hpp                                          ║
// ║  Parpadeo no bloqueante del LED integrado                    ║
// ║  para señalizar estado de WiFi y MQTT                        ║
// ╚══════════════════════════════════════════════════════════════╝

#include "iot32_header.hpp"

// LED integrado en el ESP32-S3-DevKitC (GPIO 48 en la mayoría de boards)
// Ajusta si tu board usa un pin diferente
#ifndef LED_BUILTIN
  #define LED_BUILTIN 48
#endif

// Patrones de parpadeo (ms encendido / ms apagado)
// Sin WiFi    → pulso rápido: 100/100
// WiFi OK, sin MQTT → pulso medio: 300/300
// Todo OK     → latido lento: 100/1900 (un destello cada 2 s)
static unsigned long _ledLastToggle = 0;
static bool          _ledState      = false;

inline void ledBlinkBegin() {
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
}

inline void ledBlinkLoop() {
    unsigned long now = millis();
    unsigned long interval;

    if (!gWifiConnected) {
        interval = 100;          // rápido: sin WiFi
    } else if (!gMqttConnected) {
        interval = 300;          // medio: WiFi OK pero sin MQTT
    } else {
        interval = _ledState ? 100 : 1900;  // latido: todo OK
    }

    if (now - _ledLastToggle >= interval) {
        _ledLastToggle = now;
        _ledState = !_ledState;
        digitalWrite(LED_BUILTIN, _ledState ? HIGH : LOW);
    }
}
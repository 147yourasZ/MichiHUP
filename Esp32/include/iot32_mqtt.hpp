#pragma once
// ╔══════════════════════════════════════════════════════════════╗
// ║  iot32_mqtt.hpp                                              ║
// ║  Conexión al broker Mosquitto, publicación de 15 canales     ║
// ║  y recepción de comandos de control via JSON                 ║
// ╚══════════════════════════════════════════════════════════════╝
//
//  Payload publicado en MQTT_TOPIC_PUB ("Plc/Esp32"):
//  {
//    "dispositivo_uuid": "452d7611-...",
//    "ds1_temp":   { "uuid": "...", "value": 23.50 },
//    "ds2_temp":   { "uuid": "...", "value": 22.10 },
//    "bme_temp":   { "uuid": "...", "value": 24.00 },
//    "bme_hum":    { "uuid": "...", "value": 65.00 },
//    "bme_pres":   { "uuid": "...", "value": 1012.50 },
//    "luz":        { "uuid": "...", "state": true  },
//    "nivel_alto": { "uuid": "...", "state": false },
//    "nivel_bajo": { "uuid": "...", "state": false },
//    "relay1":     { "uuid": "...", "state": false },
//    "relay2":     { "uuid": "...", "state": false },
//    "relay3":     { "uuid": "...", "state": false },
//    "mos1":       { "uuid": "...", "state": false },
//    "mos2":       { "uuid": "...", "state": false },
//    "mos3":       { "uuid": "...", "state": false },
//    "mos4":       { "uuid": "...", "state": false }
//  }
//
//  Comandos recibidos en MQTT_TOPIC_CMD ("Plc/Esp32/cmd"):
//    {"relay1":"on"} | {"mos3":"off"} | {"allon":true} | {"alloff":true}
// ──────────────────────────────────────────────────────────────

#include "iot32_header.hpp"
#include "iot32_functions.hpp"   // setRelay, setMosfet, setAll, sensorsReadAll

// ──────────────────────────────────────────────
//  CLIENTE MQTT
// ──────────────────────────────────────────────
static WiFiClient   _wifiCli;
static PubSubClient _mqttCli(_wifiCli);

static const uint32_t _MQTT_RECONNECT_MS = 5000;
static unsigned long  _mqttLastReconn    = 0;

// ──────────────────────────────────────────────
//  CALLBACK — comandos entrantes
// ──────────────────────────────────────────────
static void _mqttOnMessage(const char* topic, byte* payload, unsigned int len) {
    char buf[256] = {0};
    if (len >= sizeof(buf)) return;
    memcpy(buf, payload, len);

    Serial.printf("[MQTT] CMD [%s]: %s\n", topic, buf);

    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, buf) != DeserializationError::Ok) {
        Serial.println("[MQTT] JSON inválido");
        return;
    }

    // Relés
    if (doc.containsKey("relay1")) setRelay(1, String(doc["relay1"].as<const char*>()) == "on");
    if (doc.containsKey("relay2")) setRelay(2, String(doc["relay2"].as<const char*>()) == "on");
    if (doc.containsKey("relay3")) setRelay(3, String(doc["relay3"].as<const char*>()) == "on");

    // MOSFETs
    if (doc.containsKey("mos1"))   setMosfet(1, String(doc["mos1"].as<const char*>()) == "on");
    if (doc.containsKey("mos2"))   setMosfet(2, String(doc["mos2"].as<const char*>()) == "on");
    if (doc.containsKey("mos3"))   setMosfet(3, String(doc["mos3"].as<const char*>()) == "on");
    if (doc.containsKey("mos4"))   setMosfet(4, String(doc["mos4"].as<const char*>()) == "on");

    // Masivos
    if (doc.containsKey("allon")  && doc["allon"].as<bool>())   setAll(true);
    if (doc.containsKey("alloff") && doc["alloff"].as<bool>())  setAll(false);
}

// ──────────────────────────────────────────────
//  RECONEXIÓN AL BROKER
// ──────────────────────────────────────────────
static bool _mqttReconnect() {
    if (WiFi.status() != WL_CONNECTED) return false;

    Serial.printf("[MQTT] Conectando a %s:%u ...\n", gCfg.mqtt_server, gCfg.mqtt_port);

    String cid = "IoT32_" + String((uint32_t)ESP.getEfuseMac(), HEX);
    bool ok = _mqttCli.connect(cid.c_str(), gCfg.mqtt_user, gCfg.mqtt_pass);

    if (ok) {
        gMqttConnected = true;
        _mqttCli.subscribe(MQTT_TOPIC_CMD);
        Serial.printf("[MQTT] Conectado | Suscrito a: %s\n", MQTT_TOPIC_CMD);
    } else {
        gMqttConnected = false;
        Serial.printf("[MQTT] Fallo | estado: %d\n", _mqttCli.state());
    }
    return ok;
}

// ──────────────────────────────────────────────
//  mqttBegin()
// ──────────────────────────────────────────────
inline void mqttBegin() {
    _mqttCli.setServer(gCfg.mqtt_server, gCfg.mqtt_port);
    _mqttCli.setCallback(_mqttOnMessage);
    _mqttCli.setBufferSize(1536);
    _mqttReconnect();
}

// ──────────────────────────────────────────────
//  mqttLoop()
//  Mantiene la conexión y ejecuta el ciclo MQTT.
//  Llamar desde loop() principal.
// ──────────────────────────────────────────────
inline void mqttLoop() {
    if (!_mqttCli.connected()) {
        gMqttConnected = false;
        unsigned long now = millis();
        if (now - _mqttLastReconn > _MQTT_RECONNECT_MS) {
            _mqttLastReconn = now;
            _mqttReconnect();
        }
    } else {
        gMqttConnected = true;
        _mqttCli.loop();
    }
}

// ──────────────────────────────────────────────
//  mqttPublish()
//  Construye el payload JSON de 15 canales y
//  lo publica en MQTT_TOPIC_PUB.
//  Retorna true si la publicación fue exitosa.
// ──────────────────────────────────────────────
inline bool mqttPublish() {
    if (!_mqttCli.connected()) return false;

    SensorData sd = sensorsReadAll();

    // JSON de 15 canales + dispositivo_uuid (~1400 bytes)
    StaticJsonDocument<1536> doc;
    doc["dispositivo_uuid"] = gCfg.mqtt_id;

    // ── Temperatura / Humedad / Presión (value) ──────────────
    auto addVal = [&](const char* key, const char* uuid, float val) {
        JsonObject o = doc.createNestedObject(key);
        o["uuid"]  = uuid;
        o["value"] = round(val * 100.0f) / 100.0f;  // 2 decimales sin String
    };

    addVal("ds1_temp",  UUID_DS1_TEMP,   sd.ds1_temp);
    addVal("ds2_temp",  UUID_DS2_TEMP,   sd.ds2_temp);
    addVal("bme_temp",  UUID_BME_TEMP,   sd.bme_temp);
    addVal("bme_hum",   UUID_BME_HUM,    sd.bme_hum);
    addVal("bme_pres",  UUID_BME_PRES,   sd.bme_pres);

    // ── Entradas / Actuadores (state) ────────────────────────
    auto addState = [&](const char* key, const char* uuid, bool state) {
        JsonObject o = doc.createNestedObject(key);
        o["uuid"]  = uuid;
        o["state"] = state;
    };

    addState("luz",        UUID_LUZ,         sd.luz);
    addState("nivel_alto", UUID_NIVEL_ALTO,   sd.nivel_alto);
    addState("nivel_bajo", UUID_NIVEL_BAJO,   sd.nivel_bajo);
    addState("relay1",     UUID_RELAY1,       sd.relay1);
    addState("relay2",     UUID_RELAY2,       sd.relay2);
    addState("relay3",     UUID_RELAY3,       sd.relay3);
    addState("mos1",       UUID_MOS1,         sd.mos1);
    addState("mos2",       UUID_MOS2,         sd.mos2);
    addState("mos3",       UUID_MOS3,         sd.mos3);
    addState("mos4",       UUID_MOS4,         sd.mos4);

    // ── Serializar y publicar ─────────────────────────────────
    char buf[1536];
    size_t n = serializeJson(doc, buf, sizeof(buf));

    bool ok = _mqttCli.publish(MQTT_TOPIC_PUB, buf, n);
    if (ok) gMqttPubCount++;
    Serial.printf("[MQTT] %s (%u bytes) -> %s\n",
        ok ? "PUB OK" : "PUB FAIL", n, MQTT_TOPIC_PUB);
    return ok;
}
#pragma once
// ╔══════════════════════════════════════════════════════════════╗
// ║  iot32_settings.hpp                                          ║
// ║  Credenciales, UUIDs, pines y persistencia NVS               ║
// ╚══════════════════════════════════════════════════════════════╝

#include <Arduino.h>
#include <Preferences.h>

// ──────────────────────────────────────────────
//  UUID PRINCIPAL DEL DISPOSITIVO
// ──────────────────────────────────────────────
#define DEVICE_UUID   "452d7611-c6b5-44ab-96ee-8db646d875ad"

// ──────────────────────────────────────────────
//  UUIDs DE LOS 15 SENSORES / ACTUADORES
//  ► Reemplaza con los UUIDs reales de MongoDB
//    GET http://192.168.20.20:3000/api/dispositivos
// ──────────────────────────────────────────────
#define UUID_DS1_TEMP     "00000000-0001-0001-0001-000000000001"  // DS18B20 #1 temperatura
#define UUID_DS2_TEMP     "00000000-0002-0002-0002-000000000002"  // DS18B20 #2 temperatura
#define UUID_BME_TEMP     "00000000-0003-0003-0003-000000000003"  // BME280 temperatura
#define UUID_BME_HUM      "00000000-0004-0004-0004-000000000004"  // BME280 humedad
#define UUID_BME_PRES     "00000000-0005-0005-0005-000000000005"  // BME280 presión
#define UUID_LUZ          "00000000-0006-0006-0006-000000000006"  // Sensor de luz
#define UUID_NIVEL_ALTO   "00000000-0007-0007-0007-000000000007"  // Nivel alto
#define UUID_NIVEL_BAJO   "00000000-0008-0008-0008-000000000008"  // Nivel bajo
#define UUID_RELAY1       "00000000-0009-0009-0009-000000000009"  // Relé 1
#define UUID_RELAY2       "00000000-0010-0010-0010-000000000010"  // Relé 2
#define UUID_RELAY3       "00000000-0011-0011-0011-000000000011"  // Relé 3
#define UUID_MOS1         "00000000-0012-0012-0012-000000000012"  // MOSFET 1
#define UUID_MOS2         "00000000-0013-0013-0013-000000000013"  // MOSFET 2
#define UUID_MOS3         "00000000-0014-0014-0014-000000000014"  // MOSFET 3
#define UUID_MOS4         "00000000-0015-0015-0015-000000000015"  // MOSFET 4

// ──────────────────────────────────────────────
//  TÓPICOS MQTT
// ──────────────────────────────────────────────
#define MQTT_TOPIC_PUB  "Plc/Esp32"        // Publica datos de sensores
#define MQTT_TOPIC_CMD  "Plc/Esp32/cmd"    // Recibe comandos de control

// ──────────────────────────────────────────────
//  PINES DE HARDWARE
// ──────────────────────────────────────────────

// Botones
#define BTN_SELECT          11
#define BTN_ENTER           12
#define BTN_BOOT             0

// Relés (HIGH = activado)
#define RELAY1_PIN          18
#define RELAY2_PIN          21
#define RELAY3_PIN          22

// MOSFETs (HIGH = activado)
#define MOS1_PIN             4
#define MOS2_PIN             5
#define MOS3_PIN             6
#define MOS4_PIN             7

// Entradas digitales
#define SENSOR_LUZ          13
#define SENSOR_NIVEL_ALTO   40
#define SENSOR_NIVEL_BAJO   41

// DS18B20
#define DS1_PIN             16
#define DS2_PIN             17

// I2C compartido (OLED + BME280)
#define I2C_SDA              9
#define I2C_SCL              8

// OLED SSD1306
#define SCREEN_WIDTH       128
#define SCREEN_HEIGHT       64
#define OLED_ADDR         0x3C
#define OLED_ROTATION        2

// ──────────────────────────────────────────────
//  ESTRUCTURA DE CONFIGURACIÓN EN TIEMPO DE EJECUCIÓN
// ──────────────────────────────────────────────
struct IoT32Config {
    // Wi-Fi
    char wifi_ssid[64];
    char wifi_pass[64];
    bool wifi_static_ip;
    char wifi_ip[16];
    char wifi_gw[16];
    char wifi_sn[16];

    // MQTT
    char     mqtt_server[64];
    uint16_t mqtt_port;
    char     mqtt_user[32];
    char     mqtt_pass[32];
    char     mqtt_id[64];       // mqtt_cloud_id = UUID principal
    uint32_t mqtt_interval_ms;
};

// Instancia global — definida en main.cpp
extern IoT32Config gCfg;

// ──────────────────────────────────────────────
//  VALORES POR DEFECTO
// ──────────────────────────────────────────────
inline void settingsReset(IoT32Config& c) {
    // Wi-Fi
    strlcpy(c.wifi_ssid, "Nacha",           sizeof(c.wifi_ssid));
    strlcpy(c.wifi_pass, "4919607nacha",    sizeof(c.wifi_pass));
    c.wifi_static_ip = false;
    strlcpy(c.wifi_ip,   "192.168.20.100",  sizeof(c.wifi_ip));
    strlcpy(c.wifi_gw,   "192.168.20.1",    sizeof(c.wifi_gw));
    strlcpy(c.wifi_sn,   "255.255.255.0",   sizeof(c.wifi_sn));

    // MQTT
    strlcpy(c.mqtt_server, "192.168.1.71", sizeof(c.mqtt_server));
    c.mqtt_port = 1883;
    strlcpy(c.mqtt_user,   "gatito",        sizeof(c.mqtt_user));
    strlcpy(c.mqtt_pass,   "gatito2",       sizeof(c.mqtt_pass));
    strlcpy(c.mqtt_id,     DEVICE_UUID,     sizeof(c.mqtt_id));
    c.mqtt_interval_ms = 5000;
}

// ──────────────────────────────────────────────
//  PERSISTENCIA NVS
// ──────────────────────────────────────────────
namespace NVS {
    static const char* NS = "iot32cfg";

    inline void save(const IoT32Config& c) {
        Preferences p;
        p.begin(NS, false);
        p.putString("wifi_ssid",  c.wifi_ssid);
        p.putString("wifi_pass",  c.wifi_pass);
        p.putBool  ("wifi_sta",   c.wifi_static_ip);
        p.putString("wifi_ip",    c.wifi_ip);
        p.putString("wifi_gw",    c.wifi_gw);
        p.putString("wifi_sn",    c.wifi_sn);
        p.putString("mqtt_srv",   c.mqtt_server);
        p.putUShort("mqtt_prt",   c.mqtt_port);
        p.putString("mqtt_usr",   c.mqtt_user);
        p.putString("mqtt_pwd",   c.mqtt_pass);
        p.putString("mqtt_id",    c.mqtt_id);
        p.putULong ("mqtt_intv",  c.mqtt_interval_ms);
        p.end();
    }

    inline bool load(IoT32Config& c) {
        Preferences p;
        if (!p.begin(NS, true)) return false;
        if (!p.isKey("wifi_ssid")) { p.end(); return false; }
        strlcpy(c.wifi_ssid,    p.getString("wifi_ssid", "").c_str(),  sizeof(c.wifi_ssid));
        strlcpy(c.wifi_pass,    p.getString("wifi_pass", "").c_str(),  sizeof(c.wifi_pass));
        c.wifi_static_ip      = p.getBool  ("wifi_sta",  false);
        strlcpy(c.wifi_ip,      p.getString("wifi_ip",   "").c_str(),  sizeof(c.wifi_ip));
        strlcpy(c.wifi_gw,      p.getString("wifi_gw",   "").c_str(),  sizeof(c.wifi_gw));
        strlcpy(c.wifi_sn,      p.getString("wifi_sn",   "").c_str(),  sizeof(c.wifi_sn));
        strlcpy(c.mqtt_server,  p.getString("mqtt_srv",  "").c_str(),  sizeof(c.mqtt_server));
        c.mqtt_port           = p.getUShort("mqtt_prt",  1883);
        strlcpy(c.mqtt_user,    p.getString("mqtt_usr",  "").c_str(),  sizeof(c.mqtt_user));
        strlcpy(c.mqtt_pass,    p.getString("mqtt_pwd",  "").c_str(),  sizeof(c.mqtt_pass));
        strlcpy(c.mqtt_id,      p.getString("mqtt_id",   "").c_str(),  sizeof(c.mqtt_id));
        c.mqtt_interval_ms    = p.getULong ("mqtt_intv", 5000);
        p.end();
        return true;
    }
} // namespace NVS
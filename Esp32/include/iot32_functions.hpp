#pragma once
// ╔══════════════════════════════════════════════════════════════╗
// ║  iot32_functions.hpp                                         ║
// ║  Sensores • Actuadores • OLED • Botones • Serial             ║
// ╚══════════════════════════════════════════════════════════════╝

#include "iot32_header.hpp"

// ──────────────────────────────────────────────
//  OBJETOS DE HARDWARE (módulo privado)
// ──────────────────────────────────────────────
static Adafruit_SSD1306    _oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
static Adafruit_BME280     _bme;
static OneWire             _ow1(DS1_PIN);
static DallasTemperature   _ds1(&_ow1);
static OneWire             _ow2(DS2_PIN);
static DallasTemperature   _ds2(&_ow2);

// ──────────────────────────────────────────────
//  DEFINICIÓN DE VARIABLES GLOBALES EXTERNAS
// ──────────────────────────────────────────────
bool gRelay1 = false, gRelay2 = false, gRelay3 = false;
bool gMos1   = false, gMos2   = false, gMos3   = false, gMos4 = false;
bool gBmeOK  = false;
bool gWifiConnected = false;
bool gMqttConnected = false;

// ──────────────────────────────────────────────
//  MENÚ OLED — estado interno
// ──────────────────────────────────────────────
static int  _menuItem = 0;
static int  _curPage  = 0;  // 0=menu 1=sensores 2=reles 3=mosfets 4=estado
static int  _subItem  = 0;
static unsigned long _lastBtn = 0;
static const unsigned long DEBOUNCE_MS = 200;

// ╔══════════════════════════════════════════════╗
// ║  OLED — funciones de dibujo                  ║
// ╚══════════════════════════════════════════════╝

inline void oledDrawMenu() {
    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setTextColor(SSD1306_WHITE);
    _oled.setCursor(0, 0);
    _oled.println("=== MENU ===");
    const char* items[] = {"1 Sensores", "2 Reles", "3 MOSFETs", "4 Red y MQTT", "5 Estado"};
    for (int i = 0; i < 5; i++) {
        _oled.print(i == _menuItem ? "> " : "  ");
        _oled.println(items[i]);
    }
    _oled.println("ENT:seleccionar");
    _oled.display();
}

inline void oledDrawSensors() {
    _ds1.requestTemperatures();
    _ds2.requestTemperatures();
    float t1 = _ds1.getTempCByIndex(0);
    float t2 = _ds2.getTempCByIndex(0);

    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println("=== SENSORES ===");
    if (t1 != DEVICE_DISCONNECTED_C) _oled.printf("DS1:%.1fC\n", t1);
    else _oled.println("DS1:N/A");
    if (t2 != DEVICE_DISCONNECTED_C) _oled.printf("DS2:%.1fC\n", t2);
    else _oled.println("DS2:N/A");
    if (gBmeOK) {
        _oled.printf("T:%.1fC H:%.0f%%\n", _bme.readTemperature(), _bme.readHumidity());
        _oled.printf("P:%.0fhPa\n", _bme.readPressure() / 100.0f);
    } else {
        _oled.println("BME:N/A");
    }
    _oled.printf("Luz:%d H:%d L:%d\n",
        digitalRead(SENSOR_LUZ),
        digitalRead(SENSOR_NIVEL_ALTO),
        digitalRead(SENSOR_NIVEL_BAJO));
    _oled.println("ENTER:volver");
    _oled.display();
}

inline void oledDrawRelays() {
    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println("=== RELES ===");
    _oled.println("SEL:mover ENT:tog");
    bool st[] = {gRelay1, gRelay2, gRelay3};
    for (int i = 0; i < 3; i++) {
        _oled.print(i == _subItem ? "> " : "  ");
        _oled.printf("R%d:%s\n", i + 1, st[i] ? "ON" : "OF");
    }
    _oled.display();
}

inline void oledDrawMosfets() {
    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println("=== MOSFETS ===");
    _oled.println("SEL:mover ENT:tog");
    bool st[] = {gMos1, gMos2, gMos3, gMos4};
    for (int i = 0; i < 4; i++) {
        _oled.print(i == _subItem ? "> " : "  ");
        _oled.printf("M%d:%s\n", i + 1, st[i] ? "ON" : "OF");
    }
    _oled.display();
}

inline void oledDrawStatus() {
    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println("=== ESTADO ===");
    _oled.printf("R1:%s R2:%s R3:%s\n",
        gRelay1 ? "ON" : "OF", gRelay2 ? "ON" : "OF", gRelay3 ? "ON" : "OF");
    _oled.printf("M1:%s M2:%s\n",   gMos1 ? "ON" : "OF", gMos2 ? "ON" : "OF");
    _oled.printf("M3:%s M4:%s\n",   gMos3 ? "ON" : "OF", gMos4 ? "ON" : "OF");
    _oled.printf("W:%s M:%s\n",
        gWifiConnected ? "OK" : "--",
        gMqttConnected ? "OK" : "--");
    _oled.println("ENTER:volver");
    _oled.display();
}

inline void oledDrawNetwork() {
    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println("=== RED Y MQTT ===");
    
    _oled.print("WiFi: ");
    _oled.println(gWifiConnected ? gCfg.wifi_ssid : "Desconect.");
    
    if (gWifiConnected) {
        _oled.print("IP: ");
        _oled.println(WiFi.localIP().toString());
    } else {
        _oled.println("IP: --");
    }

    _oled.print("MQTT: ");
    _oled.println(gMqttConnected ? "Conectado" : "Error");
    
    _oled.print("Srv: ");
    _oled.println(gCfg.mqtt_server);

    _oled.print("Msjs Env: ");
    _oled.println(gMqttPubCount);

    _oled.println("ENTER:volver");
    _oled.display();
}

inline void oledUpdate() {
    switch (_curPage) {
        case 0: oledDrawMenu();    break;
        case 1: oledDrawSensors(); break;
        case 2: oledDrawRelays();  break;
        case 3: oledDrawMosfets(); break;
        case 4: oledDrawNetwork(); break;
        case 5: oledDrawStatus();  break;
    }
}

// ╔══════════════════════════════════════════════╗
// ║  ACTUADORES                                  ║
// ╚══════════════════════════════════════════════╝

inline void setRelay(int num, bool state) {
    const int pins[] = {0, RELAY1_PIN, RELAY2_PIN, RELAY3_PIN};
    if (num < 1 || num > 3) return;
    switch (num) {
        case 1: gRelay1 = state; break;
        case 2: gRelay2 = state; break;
        case 3: gRelay3 = state; break;
    }
    digitalWrite(pins[num], state ? HIGH : LOW);
    Serial.printf("[ACT] RELAY%d -> %s\n", num, state ? "ON" : "OFF");
    if (_curPage == 2) oledDrawRelays();
    if (_curPage == 4) oledDrawStatus();
}

inline void setMosfet(int num, bool state) {
    const int pins[] = {0, MOS1_PIN, MOS2_PIN, MOS3_PIN, MOS4_PIN};
    if (num < 1 || num > 4) return;
    switch (num) {
        case 1: gMos1 = state; break;
        case 2: gMos2 = state; break;
        case 3: gMos3 = state; break;
        case 4: gMos4 = state; break;
    }
    digitalWrite(pins[num], state ? HIGH : LOW);
    Serial.printf("[ACT] MOS%d -> %s\n", num, state ? "ON" : "OFF");
    if (_curPage == 3) oledDrawMosfets();
    if (_curPage == 4) oledDrawStatus();
}

inline void setAll(bool state) {
    for (int i = 1; i <= 3; i++) setRelay(i, state);
    for (int i = 1; i <= 4; i++) setMosfet(i, state);
    oledUpdate();
    Serial.printf("[ACT] TODO -> %s\n", state ? "ON" : "OFF");
}

// ╔══════════════════════════════════════════════╗
// ║  LECTURA DE SENSORES                         ║
// ╚══════════════════════════════════════════════╝

inline SensorData sensorsReadAll() {
    SensorData sd;

    _ds1.requestTemperatures();
    _ds2.requestTemperatures();
    sd.ds1_temp = _ds1.getTempCByIndex(0);
    sd.ds2_temp = _ds2.getTempCByIndex(0);
    if (sd.ds1_temp == DEVICE_DISCONNECTED_C) sd.ds1_temp = -99.0f;
    if (sd.ds2_temp == DEVICE_DISCONNECTED_C) sd.ds2_temp = -99.0f;

    if (gBmeOK) {
        sd.bme_temp = _bme.readTemperature();
        sd.bme_hum  = _bme.readHumidity();
        sd.bme_pres = _bme.readPressure() / 100.0f;
    } else {
        sd.bme_temp = sd.bme_hum = sd.bme_pres = -99.0f;
    }

    sd.luz        = digitalRead(SENSOR_LUZ);
    sd.nivel_alto = digitalRead(SENSOR_NIVEL_ALTO);
    sd.nivel_bajo = digitalRead(SENSOR_NIVEL_BAJO);

    sd.relay1 = gRelay1; sd.relay2 = gRelay2; sd.relay3 = gRelay3;
    sd.mos1   = gMos1;   sd.mos2   = gMos2;
    sd.mos3   = gMos3;   sd.mos4   = gMos4;

    return sd;
}

// ╔══════════════════════════════════════════════╗
// ║  BOTONES                                     ║
// ╚══════════════════════════════════════════════╝

inline void buttonsCheck() {
    unsigned long now = millis();
    if (now - _lastBtn < DEBOUNCE_MS) return;

    if (digitalRead(BTN_SELECT) == LOW) {
        _lastBtn = now;
        if      (_curPage == 0) { _menuItem = (_menuItem + 1) % 5; oledDrawMenu(); }
        else if (_curPage == 2) { _subItem  = (_subItem  + 1) % 3; oledDrawRelays(); }
        else if (_curPage == 3) { _subItem  = (_subItem  + 1) % 4; oledDrawMosfets(); }
        return;
    }

    if (digitalRead(BTN_ENTER) == LOW) {
        _lastBtn = now;
        if (_curPage == 0) {
            _curPage = _menuItem + 1; _subItem = 0; oledUpdate();
        } else if (_curPage == 2) {
            // Toggle relé seleccionado
            setRelay(_subItem + 1, !(_subItem == 0 ? gRelay1 : _subItem == 1 ? gRelay2 : gRelay3));
        } else if (_curPage == 3) {
            // Toggle MOSFET seleccionado
            bool cur = (_subItem == 0) ? gMos1 : (_subItem == 1) ? gMos2 : (_subItem == 2) ? gMos3 : gMos4;
            setMosfet(_subItem + 1, !cur);
        } else if (_curPage == 1 || _curPage == 4 || _curPage == 5) {
            _curPage = 0; _menuItem = 0; oledDrawMenu();
        }
        return;
    }

    if (digitalRead(BTN_BOOT) == LOW) {
        _lastBtn = now;
        setRelay(3, !gRelay3);
        Serial.printf("[BTN] BOOT -> RELAY3 %s\n", gRelay3 ? "ON" : "OFF");
    }
}

// ╔══════════════════════════════════════════════╗
// ║  SERIAL — DEBUG Y COMANDOS                   ║
// ╚══════════════════════════════════════════════╝

inline void serialPrintStatus() {
    SensorData sd = sensorsReadAll();
    Serial.println("\n======= STATUS =======");
    Serial.printf("DS1: %.2fC | DS2: %.2fC\n", sd.ds1_temp, sd.ds2_temp);
    Serial.printf("BME T:%.2fC H:%.2f%% P:%.2fhPa\n", sd.bme_temp, sd.bme_hum, sd.bme_pres);
    Serial.printf("Luz:%d NivH:%d NivL:%d\n", sd.luz, sd.nivel_alto, sd.nivel_bajo);
    Serial.printf("R1:%d R2:%d R3:%d | M1:%d M2:%d M3:%d M4:%d\n",
        sd.relay1, sd.relay2, sd.relay3,
        sd.mos1, sd.mos2, sd.mos3, sd.mos4);
    Serial.printf("WiFi:%s MQTT:%s\n",
        gWifiConnected ? "OK" : "NO",
        gMqttConnected ? "OK" : "NO");
    Serial.println("======================\n");
}

inline void serialProcessCommand(const String& raw) {
    String cmd = raw;
    cmd.trim();
    cmd.toLowerCase();

    if (cmd == "help") {
        Serial.println("Comandos disponibles:");
        Serial.println("  status | sensors | help");
        Serial.println("  relay1|2|3 on|off");
        Serial.println("  mos1|2|3|4 on|off");
        Serial.println("  allon | alloff");
    }
    else if (cmd == "status")  { serialPrintStatus(); }
    else if (cmd == "sensors") {
        SensorData sd = sensorsReadAll();
        Serial.printf("DS1:%.2f DS2:%.2f BME_T:%.2f BME_H:%.2f BME_P:%.2f Luz:%d NH:%d NL:%d\n",
            sd.ds1_temp, sd.ds2_temp,
            sd.bme_temp, sd.bme_hum, sd.bme_pres,
            sd.luz, sd.nivel_alto, sd.nivel_bajo);
    }
    else if (cmd == "relay1 on")  setRelay(1, true);
    else if (cmd == "relay1 off") setRelay(1, false);
    else if (cmd == "relay2 on")  setRelay(2, true);
    else if (cmd == "relay2 off") setRelay(2, false);
    else if (cmd == "relay3 on")  setRelay(3, true);
    else if (cmd == "relay3 off") setRelay(3, false);
    else if (cmd == "mos1 on")    setMosfet(1, true);
    else if (cmd == "mos1 off")   setMosfet(1, false);
    else if (cmd == "mos2 on")    setMosfet(2, true);
    else if (cmd == "mos2 off")   setMosfet(2, false);
    else if (cmd == "mos3 on")    setMosfet(3, true);
    else if (cmd == "mos3 off")   setMosfet(3, false);
    else if (cmd == "mos4 on")    setMosfet(4, true);
    else if (cmd == "mos4 off")   setMosfet(4, false);
    else if (cmd == "allon")      setAll(true);
    else if (cmd == "alloff")     setAll(false);
    else Serial.println("Comando no reconocido. Escribe: help");
}

// ╔══════════════════════════════════════════════╗
// ║  INICIALIZACIÓN DE PERIFÉRICOS               ║
// ╚══════════════════════════════════════════════╝

inline void functionsBegin() {
    // Entradas
    pinMode(BTN_SELECT,        INPUT_PULLUP);
    pinMode(BTN_ENTER,         INPUT_PULLUP);
    pinMode(BTN_BOOT,          INPUT_PULLUP);
    pinMode(SENSOR_LUZ,        INPUT);
    pinMode(SENSOR_NIVEL_ALTO, INPUT);
    pinMode(SENSOR_NIVEL_BAJO, INPUT);

    // Salidas — todas apagadas al inicio
    const int outPins[] = {RELAY1_PIN, RELAY2_PIN, RELAY3_PIN,
                            MOS1_PIN,   MOS2_PIN,   MOS3_PIN,   MOS4_PIN};
    for (int pin : outPins) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }

    // I2C
    Wire.begin(I2C_SDA, I2C_SCL);

    // OLED
    if (_oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
        _oled.setRotation(OLED_ROTATION);
        _oled.clearDisplay();
        _oled.setTextSize(1);
        _oled.setTextColor(SSD1306_WHITE);
        _oled.setCursor(0, 0);
        _oled.println("ESP32-S3 LISTO");
        _oled.println("SELECT=11 ENTER=12");
        _oled.println("BOOT=RELAY3");
        _oled.display();
        delay(1500);
    } else {
        Serial.println("[OLED] No detectado en 0x3C");
    }

    // BME280
    gBmeOK = _bme.begin(0x76) || _bme.begin(0x77);
    Serial.printf("[BME] %s\n", gBmeOK ? "OK" : "NO detectado");

    // DS18B20
    _ds1.begin();
    _ds2.begin();

    // Mostrar menú principal
    oledDrawMenu();

    Serial.println("[FN] Periféricos listos.");
}

// ╔══════════════════════════════════════════════╗
// ║  LOOP DE PERIFÉRICOS (llamar desde main)     ║
// ╚══════════════════════════════════════════════╝

inline void functionsLoop() {
    buttonsCheck();
    
    // Auto-refresh de pantallas dinámicas cada 2 segundos
    static unsigned long _lastRefresh = 0;
    if (_curPage == 1 || _curPage == 4) {
        if (millis() - _lastRefresh > 2000) {
            _lastRefresh = millis();
            if (_curPage == 1) oledDrawSensors();
            if (_curPage == 4) oledDrawNetwork();
        }
    }
}
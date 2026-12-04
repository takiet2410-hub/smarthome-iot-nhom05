#include "dht22_module.h"
#include <Arduino.h>
#include <DHT.h>
#include "config.h"             // PIN_DHT22, TOPIC_SENSOR_DHT22
#include "core/wifi_mqtt.h"     // mqttPublish()

// ---------- Chu ky doc va gui du lieu (5 giay) ----------
static const unsigned long PUBLISH_INTERVAL_MS = 5000;

static DHT dhtSensor(PIN_DHT22, DHT22);
static unsigned long lastPublish = 0;

static void publishDht22(float temp, float humi) {
    char json[64];
    snprintf(json, sizeof(json), "{\"temp\":%.1f,\"humi\":%.1f}", temp, humi);
    bool ok = mqttPublish(TOPIC_SENSOR_DHT22, json);
    Serial.printf("[DHT22] publish %s -> %s\r\n", json, ok ? "OK" : "bo qua (chua co mang)");
}

void dht22Setup() {
    dhtSensor.begin();
    Serial.printf("[DHT22] Khoi tao cam bien tren GPIO %d (Adafruit DHT)\r\n", PIN_DHT22);
}

void dht22Loop() {
    unsigned long now = millis();
    if (now - lastPublish < PUBLISH_INTERVAL_MS) return;
    lastPublish = now;

    float humi = dhtSensor.readHumidity();
    float temp = dhtSensor.readTemperature();
    if (isnan(temp) || isnan(humi)) {
        Serial.println("[DHT22] Loi doc du lieu cam bien!");
        return;
    }

    Serial.printf("[DHT22] Nhiet do: %.1f C | Do am: %.1f %%\r\n", temp, humi);
    publishDht22(temp, humi);
}

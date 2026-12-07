#include "pir_module.h"
#include <Arduino.h>
#include "config.h"
#include "core/wifi_mqtt.h"

bool isSecurityArmed = false;
int lastPirState = LOW;

void cmdPIR(const String& payload){
    if (payload == "ON") {
    isSecurityArmed = true;
    lastPirState = digitalRead(PIN_PIR); 
    Serial.println("Da BAT che do an ninh");

    if (lastPirState == HIGH) {
        mqttPublish(TOPIC_SENSOR_PIR_STATE, "MOTION_DETECTED", true);
        Serial.println("-> Trang thai ban dau: Co chuyen dong!");
    } else {
        mqttPublish(TOPIC_SENSOR_PIR_STATE, "CLEAR", true);
        Serial.println("-> Trang thai ban dau: Khong con chuyen dong!");
    }
    } 
    else if (payload == "OFF") {
    isSecurityArmed = false;
    Serial.println("Da TAT che do an ninh (Im lang)");
    }
}

void statePIR() {
  if (!isSecurityArmed) return; // Đang tắt chế độ an ninh thì bỏ qua hoàn toàn

  int currentPirState = digitalRead(PIN_PIR);
  if (currentPirState != lastPirState) {
    lastPirState = currentPirState;

    if (currentPirState == HIGH) {
      mqttPublish(TOPIC_SENSOR_PIR_STATE, "MOTION_DETECTED", true);
      Serial.println("Co chuyen dong!");
    } else {
      mqttPublish(TOPIC_SENSOR_PIR_STATE, "CLEAR", true);
      Serial.println("Khong con chuyen dong!");
    }
  }
}

void pirSetup() {
  pinMode(PIN_PIR, INPUT);
  mqttSubscribe(TOPIC_SENSOR_PIR_CMD, cmdPIR);
}

void pirLoop() {
  statePIR();
}
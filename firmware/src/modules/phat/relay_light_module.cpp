#include "relay_light_module.h"
#include <Arduino.h>
#include "config.h"
#include "core/wifi_mqtt.h" 

void cmdRelay(const String& payload){
    if (payload == "ON") {
        digitalWrite(PIN_RELAY, HIGH);
        Serial.println("-> Relay & LED turned ON");
    } else if (payload == "OFF") {
        digitalWrite(PIN_RELAY, LOW);
        Serial.println("-> Relay & LED turned OFF");
    }
}

void relayLightSetup() {
    pinMode(PIN_RELAY, OUTPUT);
    digitalWrite(PIN_RELAY, LOW);
    mqttSubscribe(TOPIC_LIGHT_CMD, cmdRelay);
}

void relayLightLoop() {
}

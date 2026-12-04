#include <Arduino.h>
#include "core/wifi_mqtt.h"
#include "modules/kiet/mq2_module.h"
#include "modules/kiet/rfid_servo_module.h"
#include "modules/phat/pir_module.h"
#include "modules/phat/relay_light_module.h"


void setup() {
  Serial.begin(115200);

  wifiMqttSetup();        // 1) ha tang truoc: bat dau noi WiFi + MQTT (khong cho)

  // mq2Setup();             // 2) roi den tung module (phan cua Kiet)
  // rfidServoSetup();
  pirSetup();
  relayLightSetup();
  mq2Setup();             // 2) roi den tung module (phan cua Kiet)
  rfidServoSetup();
  // dht22Setup();
  // relaySetup();
}

void loop() {
  wifiMqttLoop();         // luon goi dau tien: giu ket noi, nhan tin

  // mq2Loop();
  // rfidServoLoop();
  pirLoop();
  relayLightLoop();
  mq2Loop();
  rfidServoLoop();
  // dht22Loop();
  // relayLoop();
}
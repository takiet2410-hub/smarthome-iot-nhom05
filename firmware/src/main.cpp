#include <Arduino.h>
#include "core/wifi_mqtt.h"

// #ifdef BUILD_KIET
#include "modules/kiet/mq2_module.h"
#include "modules/kiet/rfid_servo_module.h"
// #endif

// #ifdef BUILD_PHAT
#include "modules/phat/pir_module.h"
#include "modules/phat/relay_light_module.h"
// #endif

// #ifdef BUILD_QUY
#include "modules/quy/dht22_module.h"
#include "modules/quy/lcd_module.h"
// #endif


void setup() {
  Serial.begin(115200);

  wifiMqttSetup();        // 1) ha tang truoc: bat dau noi WiFi + MQTT (khong cho)

// #ifdef BUILD_KIET
  mq2Setup();             // 2) roi den tung module (phan cua Kiet)
  rfidServoSetup();
// #endif

// #ifdef BUILD_PHAT
  pirSetup();             // phan cua Phat
  relayLightSetup();
// #endif

// #ifdef BUILD_QUY
  dht22Setup();           // phan cua Quy
  lcdSetup();
// #endif
}

void loop() {
  wifiMqttLoop();         // luon goi dau tien: giu ket noi, nhan tin

// #ifdef BUILD_KIET
  mq2Loop();
  rfidServoLoop();
// #endif

// #ifdef BUILD_PHAT
  pirLoop();
  relayLightLoop();
// #endif

// #ifdef BUILD_QUY
  dht22Loop();
// #endif
}
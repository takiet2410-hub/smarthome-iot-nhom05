#pragma once
#include <Arduino.h>

//Con tro ham xu ly message khi co tin nhan den tu broker
//Ham nay se duoc truyen vao khi subcribe 1 topic
//MessageHandler la 1 con tro ham nhan vao 1 tham so duy nhat la payload (noi dung message) dang String va khong tra ve gi ca (void)
typedef void (*MessageHandler)(const String& payload);
//Them typedef de tao kieu du lieu MessageHandler
//tuong tu typedef long long ll;

void wifiMqttSetup();
void wifiMqttLoop();

bool mqttIsConnected();

//Publish tin len broker. Return false neu chua ket noi
bool mqttPublish(const char* topic,  const char* payload, bool retained = false);

//Subscripe 1 topic, khi co message se goi handler
bool mqttSubscribe(const char* topic, MessageHandler handler);


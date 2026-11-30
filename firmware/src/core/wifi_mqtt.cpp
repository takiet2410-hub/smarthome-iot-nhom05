#include "wifi_mqtt.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include "config.h"
#include "secrets.h" // WIFI_*, MQTT_HOST, MQTT_PORT, MQTT_USER, MQTT_PASS

static WiFiClientSecure secureClient;
static PubSubClient mqtt(secureClient);
//Khai bao static dam bao ton tai duy nhat 1 doi tuong mqtt trong toan bo chuong trinh


//Danh sach cac topic dang subcribe va handler tuong ung
struct Subscription {
  const char* topic;
  MessageHandler handler;
};

static const int MAX_SUBSCRIPTIONS = 12;
static Subscription subs[MAX_SUBSCRIPTIONS];
static int subCount = 0;

static unsigned long lastMqttAttempt = 0;
static const unsigned long MQTT_RETRY_MS = 5000;
static bool wasWifiConnected = false;


//Khi goi mqtt.setCallback(onMessage) thi khi co message den tu broker se goi ham onMessage
static void onMessage(char* topic, byte* payload, unsigned int length) {
    String msg;
    msg.reserve(length); // Dung reserve de tranh viec cap phat bo nho nhieu lan trong mqtt vi de gay fragmentation va lam cham chuong trinh

    for (int i = 0; i < length; ++i) {
        msg += char(payload[i]);
    }
    // Goi handler tuong ung voi topic
    for (int i = 0; i < subCount; ++i) {
        if (strcmp(topic, subs[i].topic) == 0) {
            subs[i].handler(msg);
            break;
        }
        //phai dung strcmp de so sanh chuoi char* thay vi dung == vi == so sanh dia chi con tro
    }
}

static void tryConnectMqtt() {
    String clientID = String(MQTT_CLIENT_PREFIX) + String((uint32_t)esp_random(), HEX); // Tao clientID ngau nhien de tranh trung lap khi ket noi lai
    Serial.print("[MQTT] Dang ket noi den broker ... ");

    //LWT Last Will and Testament: khi esp32 mat ket noi thi broker se gui message "offline" len topic TOPIC_STATUS
    if (mqtt.connect(clientID.c_str(), MQTT_USER, MQTT_PASS, TOPIC_STATUS, 1, true, "offline")) {
        Serial.println("OK!");
        mqtt.publish(TOPIC_STATUS, "online", true);
        for (int i = 0; i < subCount; ++i) {
            mqtt.subscribe(subs[i].topic);
        }
    }
    else {
        Serial.print("That bai, ma loi = ");
        Serial.println(mqtt.state());
        // -2: khong toi duoc broker/TLS loi | 4: sai user-pass | 5: khong co quyen
    }
}

bool mqttIsConnected() {
    return mqtt.connected();
}

bool mqttPublish(const char* topic, const char* payload, bool retained) {
    if (!mqtt.connected()) {
        return false;
    }
    return mqtt.publish(topic, payload, retained);
}

bool mqttSubscribe(const char* topic, MessageHandler handler) {
    if (subCount >= MAX_SUBSCRIPTIONS) {
        Serial.println("[MQTT] Khong the subcribe them topic, da dat gioi han");
        return false;
    }
    //subs[subCount++] = {topic, handler};
    subs[subCount].topic = topic;
    subs[subCount].handler = handler;
    ++subCount;

    if (mqtt.connected()) {
        mqtt.subscribe(topic);
    }
    return true;
}

void wifiMqttSetup() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);


    secureClient.setInsecure(); // Cho phep ket noi TLS ma khong kiem tra chung chi (certificate) cua broker
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(onMessage);
    mqtt.setSocketTimeout(3); // 3 giay timeout khi doc/ghi du lieu tu broker}
}

void wifiMqttLoop() {
  // Bao khi trang thai WiFi thay doi (khong in lap lai)
  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  if (wifiOk != wasWifiConnected) {
    wasWifiConnected = wifiOk;
    if (wifiOk) Serial.println("[WIFI] Da ket noi, IP = " + WiFi.localIP().toString());
    else        Serial.println("[WIFI] Mat ket noi, dang thu lai...");
  }
  if (!wifiOk) return;

  if (!mqtt.connected()) {
    // Thu noi lai moi 5 giay, KHONG dung vong while chan chuong trinh
    if (lastMqttAttempt == 0 || millis() - lastMqttAttempt >= MQTT_RETRY_MS) {
      lastMqttAttempt = millis();
      tryConnectMqtt();
    }
    return;
  }
  mqtt.loop();   // duy tri ket noi + nhan tin nhan
}


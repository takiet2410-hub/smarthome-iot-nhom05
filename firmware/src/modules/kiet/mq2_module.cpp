#include "mq2_module.h"
#include <Arduino.h>
#include "config.h"             // PIN_MQ2_GAS, TOPIC_SENSOR_GAS
#include "core/wifi_mqtt.h"     // mqttPublish()  (module chi biet "buu dien", khong biet WiFi/TLS)

// ---------- Thang hieu chuan (HIEU CHUAN LAI tren Wokwi: keo ppm toi da, doc "raw") ----------
static const int GAS_RAW_MIN = 0;      // gia tri ADC ung voi 0%
static const int GAS_RAW_MAX = 2730;   // gia tri ADC ung voi 100% (UOC LUONG ban dau)

// ---------- Nguong canh bao (proposal: > 70%) ----------
static const int GAS_THRESHOLD_PERCENT = 70;   // vuot qua muc nay -> bat canh bao
static const int GAS_CLEAR_PERCENT     = 65;   // phai tut xuong <= muc nay moi tat canh bao (chong nhap nhay)

// ---------- Chu ky ----------
static const unsigned long SAMPLE_INTERVAL_MS  = 1000;   // doc cam bien moi 1 giay
static const unsigned long PUBLISH_INTERVAL_MS = 5000;   // gui dinh ky len MQTT moi 5 giay
static const int ADC_SAMPLES = 8;                        // lay trung binh 8 mau cho on dinh

// ---------- Trang thai noi bo cua module ----------
static unsigned long lastSample  = 0;
static unsigned long lastPublish = 0;
static bool gasAlarm = false;

// Doc ADC, tra ve phan tram 0-100; rawOut dung de in ra hieu chuan
static int readGasPercent(int &rawOut) {
  long sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) sum += analogRead(PIN_MQ2_GAS);
  rawOut = sum / ADC_SAMPLES;
  int pct = map(rawOut, GAS_RAW_MIN, GAS_RAW_MAX, 0, 100);
  return constrain(pct, 0, 100);
}

static void publishGas(int pct) {
  char json[32];
  snprintf(json, sizeof(json), "{\"gas\":%d}", pct);        // dung "hop dong": {"gas":35}
  bool ok = mqttPublish(TOPIC_SENSOR_GAS, json);
  Serial.printf("[GAS] publish %s -> %s\n", json, ok ? "OK" : "bo qua (chua co mang)");
}

void mq2Setup() {
  analogSetPinAttenuation(PIN_MQ2_GAS, ADC_11db);   // do duoc den ~3.3V
}

void mq2Loop() {
  unsigned long now = millis();
  if (now - lastSample < SAMPLE_INTERVAL_MS) return;   // chua den luc doc -> thoat ngay, KHONG delay
  lastSample = now;

  int raw;
  int pct = readGasPercent(raw);
  Serial.printf("[GAS] raw=%d | %d%%\n", raw, pct);

  // 1) Xu ly CUC BO: phat hien thay doi trang thai canh bao
  bool alarmChanged = false;
  if (!gasAlarm && pct > GAS_THRESHOLD_PERCENT) {
    gasAlarm = true;
    alarmChanged = true;
    Serial.printf("[CANH BAO] Khi gas %d%% vuot nguong %d%%!\n", pct, GAS_THRESHOLD_PERCENT);
  } else if (gasAlarm && pct <= GAS_CLEAR_PERCENT) {
    gasAlarm = false;
    alarmChanged = true;
    Serial.printf("[GAS] Tro ve an toan (%d%%)\n", pct);
  }

  // 2) Gui len broker: dinh ky 5 giay, HOAC ngay lap tuc khi trang thai canh bao doi
  if (alarmChanged || now - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = now;
    publishGas(pct);
  }
}
#include "rfid_servo_module.h"
#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include "config.h"             // PIN_RFID_*, PIN_SERVO, TOPIC_RFID_EVENT
#include "core/wifi_mqtt.h"     // mqttPublish() - chi dung de GHI NHAT KY (tuy chon)

// ---------- Danh sach the hop le (luu trong bo nho, theo proposal) ----------
// Chay lan dau: quet the, xem UID in tren Serial, roi dien vao day (chu HOA, khong dau cach).
static const char* const VALID_UIDS[] = { "01020304", "11223344" };
static const int NUM_VALID_UIDS = sizeof(VALID_UIDS) / sizeof(VALID_UIDS[0]);

// ---------- Thong so servo (theo proposal: mo 90 do, tu khoa lai 0 do sau 3 giay) ----------
static const int SERVO_LOCKED_ANGLE   = 0;
static const int SERVO_UNLOCKED_ANGLE = 90;
static const unsigned long UNLOCK_DURATION_MS = 3000;

// Co gui nhat ky quet the len MQTT hay khong (topic nay la TUY CHON trong mqtt-topics.md)
static const bool PUBLISH_RFID_EVENT = true;

// ---------- Doi tuong va trang thai ----------
static MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);
static Servo lockServo;
static bool doorUnlocked = false;
static unsigned long unlockedAt = 0;

// Doi UID (mang byte) thanh chuoi HEX, vd {0xA1,0xB2} -> "A1B2"
static String uidToString(const MFRC522::Uid &uid) {
  String s = "";
  for (byte i = 0; i < uid.size; i++) {
    if (uid.uidByte[i] < 0x10) s += "0";
    s += String(uid.uidByte[i], HEX);
  }
  s.toUpperCase();
  return s;
}

static bool isValidUid(const String &uid) {
  for (int i = 0; i < NUM_VALID_UIDS; i++) {
    if (uid == VALID_UIDS[i]) return true;
  }
  return false;
}

static void unlockDoor() {
  lockServo.write(SERVO_UNLOCKED_ANGLE);
  doorUnlocked = true;
  unlockedAt = millis();           // bat dau dem 3 giay (neu quet lai the hop le -> dem lai)
}

static void lockDoor() {
  lockServo.write(SERVO_LOCKED_ANGLE);
  doorUnlocked = false;
}

static void publishRfidEvent(const String &uid, bool valid) {
  char json[64];
  snprintf(json, sizeof(json), "{\"uid\":\"%s\",\"valid\":%s}", uid.c_str(), valid ? "true" : "false");
  mqttPublish(TOPIC_RFID_EVENT, json);    // mat mang thi tra ve false va bo qua, KHONG anh huong mo khoa
}

void rfidServoSetup() {
  // Bus SPI cho MFRC522 theo pin-map: SCK=18, MISO=19, MOSI=23, SS=5
  SPI.begin(PIN_RFID_SCK, PIN_RFID_MISO, PIN_RFID_MOSI, PIN_RFID_SS);
  rfid.PCD_Init();

  // Kiem tra giao tiep: 0x00 hoac 0xFF nghia la day noi SPI/RST bi loi
  byte version = rfid.PCD_ReadRegister(rfid.VersionReg);
  Serial.printf("[RFID] Version reg = 0x%02X %s\n", version,
                (version == 0x00 || version == 0xFF) ? "(LOI: kiem tra day SPI/RST!)" : "(OK)");

  ESP32PWM::allocateTimer(0);
  lockServo.setPeriodHertz(50);                 // servo SG90 dung xung 50Hz
  lockServo.attach(PIN_SERVO, 500, 2400);       // do rong xung 0.5ms - 2.4ms
  lockDoor();                                   // khoi dong o trang thai KHOA
}

void rfidServoLoop() {
  // (1) Tu khoa lai sau 3 giay - dung millis(), KHONG delay() de cac module khac van chay
  if (doorUnlocked && millis() - unlockedAt >= UNLOCK_DURATION_MS) {
    lockDoor();
    Serial.println("[RFID] Da khoa lai (servo ve 0 do).");
  }

  // (2) Co the moi dua vao khong? Neu khong thi thoat ngay
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  // (3) Doc UID va doi chieu voi danh sach
  String uid = uidToString(rfid.uid);
  bool valid = isValidUid(uid);
  Serial.println("[RFID] UID = " + uid + (valid ? " -> HOP LE" : " -> KHONG hop le"));

  if (valid) {
    unlockDoor();
    Serial.println("[RFID] Mo khoa (servo 90 do).");
  } else {
    Serial.println("[RFID] Giu nguyen khoa.");       // the sai: servo khong doi
  }

  if (PUBLISH_RFID_EVENT) publishRfidEvent(uid, valid);

  // (4) Ket thuc phien lam viec voi the nay de lan quet sau duoc nhan dang lai
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
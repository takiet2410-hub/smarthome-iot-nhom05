#pragma once
// ============================================================
// Module RFID + Servo (ID 11 - YCNC #1: Input -> ESP -> Output) - Phu trach: Tran Anh Kiet
// Luong XU LY CUC BO tren ESP32: quet the -> doi chieu UID -> quay servo mo khoa.
// Khong phu thuoc mang: mat WiFi/MQTT van mo khoa duoc.
// ============================================================
void rfidServoSetup();   // goi 1 lan trong setup()
void rfidServoLoop();    // goi lien tuc trong loop()
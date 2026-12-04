#include "lcd_module.h"
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"             // PIN_LCD_SDA, PIN_LCD_SCL, TOPIC_LCD_MSG
#include "core/wifi_mqtt.h"     // mqttSubscribe()

static const int LCD_ADDR = 0x27;
static const int LCD_COLS = 20;
static const int LCD_ROWS = 4;

static LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

static void displayLines(const String& text) {
    lcd.clear();
    int len = text.length();
    int idx = 0;

    for (int row = 0; row < LCD_ROWS && idx < len; row++) {
        String line = "";
        while (idx < len && line.length() < LCD_COLS) {
            char c = text[idx++];
            if (c == '\r') continue;
            if (c == '\n') break;
            line += c;
        }
        // Neu vua du 20 ky tu ma ky tu tiep theo la '\n', bo qua de khong tao dong trong
        if (line.length() == LCD_COLS && idx < len && text[idx] == '\n') {
            idx++;
        }
        lcd.setCursor(0, row);
        lcd.print(line);
    }
}

static void onLcdMessage(const String& payload) {
    Serial.printf("[LCD] Nhan loi nhan: %s\r\n", payload.c_str());
    displayLines(payload);
}

void lcdSetup() {
    Wire.begin(PIN_LCD_SDA, PIN_LCD_SCL);
    lcd.init();
    lcd.backlight();

    lcd.setCursor(0, 0);
    lcd.print(" SMART HOME NHOM 05 ");
    lcd.setCursor(0, 1);
    lcd.print("Cho loi nhan Web... ");

    mqttSubscribe(TOPIC_LCD_MSG, onLcdMessage);
    Serial.printf("[LCD] Khoi tao LCD 2004 I2C (SDA=%d, SCL=%d)\r\n", PIN_LCD_SDA, PIN_LCD_SCL);
}

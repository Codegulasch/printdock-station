// Pinbelegung und Grundeinstellungen.
// Touch-Display ES3C40P: docs/wiring.md. ESP32-WROOM DevKit und D1 Mini ESP32 (gleiche GPIOs) und
// D1 Mini ESP8266 (eigene Belegung), jeweils mit OLED: docs/wiring-oled.md.
#pragma once

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif
#ifndef BOARD_NAME
#if defined(TOUCH_UI)
#define BOARD_NAME "ES3C40P"
#elif defined(ARDUINO_D1_MINI32)
#define BOARD_NAME "D1 Mini ESP32"
#elif defined(ARDUINO_ESP32_DEV)
#define BOARD_NAME "ESP32-WROOM DevKit"
#elif defined(ESP8266)
#define BOARD_NAME "D1 Mini ESP8266"
#else
#define BOARD_NAME "ESP32"
#endif
#endif

#if defined(ESP8266)
// ---- Wemos/LOLIN D1 Mini (ESP8266): wenige freie Pins, darum PN532 über I²C (am Modul: I²C-Modus)
// Ein Bus für PN532, OLED und Feuchtesensor: D2 = SDA, D1 = SCL
#define PN532_I2C 1
#define PIN_I2C_SDA 4    // D2
#define PIN_I2C_SCL 5    // D1
#define PIN_HX711_DOUT 14  // D5
#define PIN_HX711_SCK 12   // D6
#define PIN_LED 13         // D7
#define LED_COUNT 1
#define PIN_BUTTON 0       // D3 (Flash-Taste am Board; beim Einschalten NICHT halten – siehe docs/wiring-oled.md)
#define PIN_BUZZER 15      // D8 (optional)
#elif defined(TOUCH_UI)
// ---- Display ES3C40P (4 Zoll, ESP32-S3): Pins laut Hersteller (lcdwiki.com, ES3C40P)
#define PIN_TFT_CS 10
#define PIN_TFT_DC 46
#define PIN_TFT_SCK 12
#define PIN_TFT_MOSI 11
#define PIN_TFT_MISO 13
#define PIN_TFT_BL 45
#define PIN_TOUCH_RST 18
#define PIN_AUDIO_AUS 1  // HIGH = Verstärker aus
#define PIN_LED 42       // sitzt auf der Platine
// I²C-Stecker: NFC-Leser (am Modul: I²C-Modus) und Feuchtesensor, gemeinsam mit dem Touch
#define PN532_I2C 1
#define PIN_I2C_SDA 16
#define PIN_I2C_SCL 15
// IO-Stecker (IO2, IO3, IO14, IO21, kein Strom): Waage, Rest frei
#define PIN_HX711_DOUT 21
#define PIN_HX711_SCK 14
#define PIN_BUZZER 2     // optional, passiver Summer
#define PIN_BUTTON 0     // BOOT-Taste auf der Platine
#else
// PN532 über SPI (am Modul: SPI-Modus einstellen)
#define PIN_PN532_SCK 18
#define PIN_PN532_MISO 19
#define PIN_PN532_MOSI 23
#define PIN_PN532_SS 5

// HX711 (Wägezelle)
#define PIN_HX711_DOUT 32
#define PIN_HX711_SCK 33

// OLED SSD1306 128×64 über I²C
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22

// WS2812-LED (eine LED oder ein kurzer Ring)
#define PIN_LED 4
#define LED_COUNT 1

// Taster gegen GND (kurz: Spule erneut melden, lang: Tara, beim Einschalten 5 s halten: WLAN zurücksetzen)
#define PIN_BUTTON 27

// Passiver Summer (optional)
#define PIN_BUZZER 25
#endif

// Allgemein
#define AP_NAME "PrintDock-Station"
#define DEFAULT_PORT 3080
#define WS_PATH "/api/station/ws"
#define NFC_POLL_MS 150      // so oft nach einem Tag fragen
#define NFC_GONE_MISSES 4    // so viele Fehlversuche, bis der Tag als entfernt gilt
#define NFC_CHECK_MS 3000    // so oft prüfen, ob der Leser noch antwortet (wenn kein Tag liegt)
#define SCALE_SAMPLE_MS 100  // Messabstand der Waage
#define SCALE_WINDOW 8       // gleitender Mittelwert über so viele Messungen
#define SCALE_STABLE_G 1.5f  // Schwankung, unter der das Gewicht als ruhig gilt
#define WEIGHT_HEARTBEAT_MS 5000

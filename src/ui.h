// Anzeige (OLED), LED und Summer.
#pragma once
#include <Arduino.h>

namespace ui {
void begin();
/** Bis zu vier Zeilen; die erste fett. Gewicht und Status zeichnet ui::loop() unten dazu. */
void show(const String lines[], uint8_t n);
void setColor(uint32_t rgb);  // 0 = aus
void beep(const String &kind); // "ok", "warn", "error"
void setStatus(bool wifi, bool linked);
void setWeight(bool on, float grams, bool stable);
void setEnv(bool on, float humidity);
void blink();
void loop();
#if defined(TOUCH_UI)
// Nur Touch-Display (touch/geraet.cpp)
void sicht(const char *json);       // Ansicht von PrintDock, unverändert weitergereicht
void code(const String &c);         // Kopplungscode
void netz(const char *name);        // eigenes WLAN zum Einrichten ist offen
void start(const String &text);     // Startbild mit einer Zeile
void hinweis(const String &titel, const String &text);
void kalibriert(bool ok);
void adresse(const String &a);
bool tat(String &json);             // gedrückter Knopf, false = keiner
#endif
}  // namespace ui

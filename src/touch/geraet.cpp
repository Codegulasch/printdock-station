// Display ES3C40P: ST7796S (SPI) und FT6336U (Touch, I²C). Erfüllt dieselbe Schnittstelle wie das OLED (ui.h).
// Die Oberfläche läuft in einer eigenen Task; die Hauptschleife spricht nur über Warteschlangen mit ihr.
#if defined(TOUCH_UI)
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp32-hal-i2c.h>
#include <lvgl.h>

#include "../config.h"
#include "../nfc.h"
#include "../ui.h"
#include "oberflaeche.h"

#define B 480
#define H 320
#define DUNKEL_NACH_MS 600000UL

static QueueHandle_t zurUi, zurSchleife;  // Zeiger auf Text (malloc), Empfänger gibt frei
static SemaphoreHandle_t sperre;          // schützt `stand`
static Lage stand;
static Preferences merker;
static volatile bool wach = true;
static volatile uint32_t benutzt = 0;
// Lage: gedreht = Bild auf dem Kopf; fx/fy = Touch gespiegelt (vom ersten Tipp gelernt), 255 = noch nicht eingemessen
static bool gedreht = false;
static uint8_t spiegel = 255;
static volatile bool loslassen = false;

// ---------------------------------------------------------------- ST7796S

static const SPISettings TAKT(40000000, MSBFIRST, SPI_MODE0);
static void befehl(uint8_t c, const uint8_t *d = nullptr, size_t n = 0) {
  SPI.beginTransaction(TAKT);
  digitalWrite(PIN_TFT_CS, LOW);
  digitalWrite(PIN_TFT_DC, LOW);
  SPI.write(c);
  digitalWrite(PIN_TFT_DC, HIGH);
  if (n) SPI.writeBytes(d, n);
  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.endTransaction();
}
/** Quer, Farbfolge BGR; am Gerät geprüft: die Lagen des Herstellers (0x68/0xA8) sind spiegelverkehrt */
static void richtung() {
  uint8_t m = gedreht ? 0xE8 : 0x28;
  befehl(0x36, &m, 1);
}
static void anzeigeStart() {
  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);
  pinMode(PIN_TFT_DC, OUTPUT);
  SPI.begin(PIN_TFT_SCK, PIN_TFT_MISO, PIN_TFT_MOSI, -1);
  // Startfolge des Herstellers (ST7796_Init.txt für ES3C40P)
  static const uint8_t init[] = {
      0xF0, 1, 0xC3, 0xF0, 1, 0x96, 0x3A, 1, 0x05, 0xB0, 1, 0x80, 0xB6, 2, 0x00, 0x02, 0xB5, 4, 0x02, 0x03, 0x00, 0x04,
      0xB1, 2, 0x80, 0x10, 0xB4, 1, 0x00, 0xB7, 1, 0xC6, 0xC5, 1, 0x1C, 0xE4, 1, 0x31,
      0xE8, 8, 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33, 0xC2, 0, 0xA7, 0,
      0xE0, 14, 0xF0, 0x09, 0x13, 0x12, 0x12, 0x2B, 0x3C, 0x44, 0x4B, 0x1B, 0x18, 0x17, 0x1D, 0x21,
      0xE1, 14, 0xF0, 0x09, 0x13, 0x0C, 0x0D, 0x27, 0x3B, 0x44, 0x4D, 0x0B, 0x17, 0x17, 0x1D, 0x21,
      0x21, 0, 0xF0, 1, 0x3C, 0xF0, 1, 0x69, 0x13, 0};
  delay(120);  // der Reset hängt am Reset des ESP32
  for (size_t i = 0; i < sizeof init; i += 2 + init[i + 1]) befehl(init[i], init + i + 2, init[i + 1]);
  befehl(0x11);
  delay(120);
  richtung();
  befehl(0x29);
}
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
  uint32_t n = lv_area_get_size(a);
  lv_draw_sw_rgb565_swap(px, n);
  uint8_t x[4] = {uint8_t(a->x1 >> 8), uint8_t(a->x1), uint8_t(a->x2 >> 8), uint8_t(a->x2)};
  uint8_t y[4] = {uint8_t(a->y1 >> 8), uint8_t(a->y1), uint8_t(a->y2 >> 8), uint8_t(a->y2)};
  befehl(0x2A, x, 4);
  befehl(0x2B, y, 4);
  befehl(0x2C, px, n * 2);
  lv_display_flush_ready(d);
}
static void licht(int stufe) {
  static const uint8_t w[4] = {12, 60, 140, 255};
  ledcWrite(0, w[stufe & 3]);
}

// ---------------------------------------------------------------- Touch

static void lesen(lv_indev_t *, lv_indev_data_t *d) {
  static lv_point_t p = {0, 0};
  uint8_t reg = 0x02, b[5] = {0};
  size_t gelesen = 0;
  d->state = LV_INDEV_STATE_RELEASED;
  d->point = p;
  // direkt über den Treiber: eigener Puffer, eigene Sperre – der NFC-Leser hängt am selben Bus
  if (i2cWriteReadNonStop(0, 0x38, &reg, 1, b, 5, 30, &gelesen) != ESP_OK || gelesen != 5) return;
  uint8_t finger = b[0] & 0x0F;
  if (finger == 0 || finger > 2) {
    loslassen = false;
    return;
  }
  benutzt = millis();
  if (!wach) {  // erster Tipp weckt nur
    wach = true;
    licht(stand.hell);
    loslassen = true;
  }
  int tx = (b[1] & 0x0F) << 8 | b[2], ty = (b[3] & 0x0F) << 8 | b[4];  // Hochformat 320 × 480
  if (tx >= H || ty >= B) return;
  if (ob_misst()) {
    if (loslassen) return;
    // Der Punkt sitzt oben links: daraus folgt, welche Achse gespiegelt ist (ohne Drehung gerechnet)
    bool sx = ty > B / 2, sy = tx > H / 2;
    if (gedreht) sx = !sx, sy = !sy;
    spiegel = sx | sy << 1;
    merker.putUChar("spiegel2", spiegel);
    loslassen = true;
    ob_seite("");
    return;
  }
  if (loslassen) return;
  uint8_t s = spiegel == 255 ? 2 : spiegel;
  bool sx = (s & 1) != gedreht, sy = ((s >> 1) & 1) != gedreht;
  p.x = sx ? B - 1 - ty : ty;
  p.y = sy ? H - 1 - tx : tx;
  d->point = p;
  d->state = LV_INDEV_STATE_PRESSED;
}

// ---------------------------------------------------------------- Task der Oberfläche

static void schicke(QueueHandle_t q, const char *s) {
  char *k = strdup(s);
  if (k && xQueueSend(q, &k, 0) != pdTRUE) free(k);
}
/** Knopf gedrückt: was nur das Display betrifft, gleich hier, sonst an die Hauptschleife */
static void tat(const char *json) {
  if (strstr(json, "\"_drehen\"")) {
    gedreht = !gedreht;
    merker.putBool("gedreht", gedreht);
    richtung();
    lv_obj_invalidate(lv_screen_active());
    loslassen = true;
    return;
  }
  if (strstr(json, "\"_finger\"")) {
    loslassen = true;
    return;
  }
  if (strstr(json, "\"_hell\"")) {
    JsonDocument d;
    deserializeJson(d, json);
    int w = constrain(d["w"] | 3, 1, 3);
    merker.putUChar("hell", w);
    xSemaphoreTake(sperre, portMAX_DELAY);
    stand.hell = w;
    xSemaphoreGive(sperre);
    return licht(w);
  }
  schicke(zurSchleife, json);
}
static void nachricht(const char *s) {
  JsonDocument d;
  if (deserializeJson(d, s)) return;
  const char *o = d["_"] | "";
  if (!*o) {
    if (strcmp(d["v"] | "", "idle") != 0) benutzt = millis();
    return ob_sicht(d);
  }
  benutzt = millis();
  if (!strcmp(o, "code")) ob_code(d["a"] | "");
  else if (!strcmp(o, "netz")) ob_netz(d["a"] | "");
  else if (!strcmp(o, "kal")) ob_ergebnis(d["ok"] | false);
  else ob_text(d["a"] | "", d["b"] | "", d["k"] | false);
}
static void aufgabe(void *) {
  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });
  static uint8_t *p1 = (uint8_t *)heap_caps_malloc(B * 32 * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  lv_display_t *d = lv_display_create(B, H);
  lv_display_set_flush_cb(d, flush);
  lv_display_set_buffers(d, p1, nullptr, B * 32 * 2, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_indev_t *i = lv_indev_create();
  lv_indev_set_type(i, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(i, lesen);
  ob_lage(stand);
  ob_start(tat);
  if (spiegel == 255) ob_einmessen();
  lv_refr_now(d);
  licht(stand.hell);
  benutzt = millis();
  uint32_t naechste = 0;
  for (;;) {
    char *s;
    while (xQueueReceive(zurUi, &s, 0) == pdTRUE) {
      nachricht(s);
      free(s);
    }
    if (millis() > naechste) {
      naechste = millis() + 200;
      xSemaphoreTake(sperre, portMAX_DELAY);
      Lage l = stand;
      xSemaphoreGive(sperre);
      ob_lage(l);
      bool soll = millis() - benutzt < DUNKEL_NACH_MS;
      if (soll != wach) {
        wach = soll;
        licht(soll ? l.hell : 0);
      }
    }
    uint32_t w = lv_timer_handler();
    vTaskDelay(pdMS_TO_TICKS(constrain(w, 5U, 20U)));
  }
}

static void eigene(const char *art, const char *a, const char *b = "", bool k = false) {
  JsonDocument d;
  d["_"] = art;
  d["a"] = a;
  d["b"] = b;
  d["k"] = k;
  String o;
  serializeJson(d, o);
  schicke(zurUi, o.c_str());
}

namespace ui {

void begin() {
  pinMode(PIN_AUDIO_AUS, OUTPUT);
  digitalWrite(PIN_AUDIO_AUS, HIGH);  // Verstärker aus
  neopixelWrite(PIN_LED, 0, 0, 0);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(PIN_TFT_BL, 0);
  ledcWrite(0, 0);
  // I²C: Touch, NFC-Leser und Feuchtesensor
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 100000);
  Wire.setTimeOut(200);
  pinMode(PIN_TOUCH_RST, OUTPUT);
  digitalWrite(PIN_TOUCH_RST, LOW);
  delay(10);
  digitalWrite(PIN_TOUCH_RST, HIGH);
  merker.begin("anzeige", false);
  gedreht = merker.getBool("gedreht", false);
  spiegel = merker.getUChar("spiegel2", 255);
  stand.hell = constrain(merker.getUChar("hell", 3), 1, 3);
  strlcpy(stand.fassung, FW_VERSION, sizeof stand.fassung);
#if defined(PIN_BUZZER)
  ledcSetup(2, 2000, 8);
  ledcAttachPin(PIN_BUZZER, 2);
#endif
  anzeigeStart();
  sperre = xSemaphoreCreateMutex();
  zurUi = xQueueCreate(12, sizeof(char *));
  zurSchleife = xQueueCreate(12, sizeof(char *));
  xTaskCreatePinnedToCore(aufgabe, "anzeige", 16384, nullptr, 2, nullptr, 0);
}

void show(const String l[], uint8_t n) {
  String t;
  for (uint8_t i = 1; i < n; i++) t += (i > 1 ? " " : "") + l[i];
  eigene("text", l[0].c_str(), t.c_str(), true);
}
void start(const String &t) { eigene("text", "", t.c_str()); }
void hinweis(const String &titel, const String &t) { eigene("text", titel.c_str(), t.c_str()); }
void code(const String &c) { eigene("code", c.c_str()); }
void netz(const char *name) { eigene("netz", name); }
void kalibriert(bool ok) {
  JsonDocument d;
  d["_"] = "kal";
  d["ok"] = ok;
  String o;
  serializeJson(d, o);
  schicke(zurUi, o.c_str());
}
void sicht(const char *json) { schicke(zurUi, json); }
bool tat(String &json) {
  char *s;
  if (!zurSchleife || xQueueReceive(zurSchleife, &s, 0) != pdTRUE) return false;
  json = s;
  free(s);
  return true;
}
void adresse(const String &a) {
  xSemaphoreTake(sperre, portMAX_DELAY);
  strlcpy(stand.adresse, a.c_str(), sizeof stand.adresse);
  xSemaphoreGive(sperre);
}
void setStatus(bool wifi, bool linked) {
  static uint32_t zuletzt = 0;
  if (millis() - zuletzt < 200) return;
  zuletzt = millis();
  String n = wifi ? WiFi.SSID() : "", ip = wifi ? WiFi.localIP().toString() : "";
  xSemaphoreTake(sperre, portMAX_DELAY);
  stand.wlan = wifi;
  stand.verbunden = linked;
  stand.nfc = nfc::ok();
  strlcpy(stand.netz, n.c_str(), sizeof stand.netz);
  strlcpy(stand.ip, ip.c_str(), sizeof stand.ip);
  xSemaphoreGive(sperre);
}
void setWeight(bool on, float g, bool s) {
  xSemaphoreTake(sperre, portMAX_DELAY);
  stand.waage = on;
  stand.gramm = g;
  stand.ruhig = s;
  xSemaphoreGive(sperre);
}
void setEnv(bool on, float h) {
  xSemaphoreTake(sperre, portMAX_DELAY);
  stand.feuchte = on ? h : -1;
  xSemaphoreGive(sperre);
}
void setColor(uint32_t) {}  // die LED sitzt im Gehäuse, die Farbe zeigt das Display
static uint32_t tonEnde = 0;
void beep(const String &k) {
#if defined(PIN_BUZZER)
  ledcWriteTone(2, k == "error" ? 400 : k == "warn" ? 1200 : 2400);
  tonEnde = millis() + (k == "error" ? 300 : 90);
#endif
}
void blink() {
  benutzt = millis();
  for (int i = 0; i < 3; i++) {
    licht(0);
    delay(150);
    licht(stand.hell);
    delay(150);
  }
}
void loop() {
#if defined(PIN_BUZZER)
  if (tonEnde && millis() > tonEnde) {
    ledcWriteTone(2, 0);
    tonEnde = 0;
  }
#endif
}

}  // namespace ui
#endif

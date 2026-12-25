// Zeichnet alle Seiten des Touch-Displays am Mac oder PC: sim/station-sim <Ordner mit Ansichten *.json> <Zielordner>
#include <dirent.h>
#include <stdio.h>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <lvgl.h>
#include "../src/touch/oberflaeche.h"

static uint16_t bild[480 * 320];
static std::string ziel, letzte;
static uint32_t tick = 1;
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
  const uint16_t *q = (const uint16_t *)px;
  for (int y = a->y1; y <= a->y2; y++) for (int x = a->x1; x <= a->x2; x++) bild[y * 480 + x] = *q++;
  lv_display_flush_ready(d);
}
static bool gedrueckt;
static lv_point_t finger;
static void lesen(lv_indev_t *, lv_indev_data_t *d) { d->point = finger; d->state = gedrueckt ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED; }
static void lauf(int ms) { for (int i = 0; i < ms; i += 10) { tick += 10; lv_timer_handler(); } }
static void tipp(int x, int y) { finger = { x, y }; gedrueckt = true; lauf(60); gedrueckt = false; lauf(60); }
static void foto(const std::string &n) {
  lauf(60);
  lv_refr_now(nullptr);
  FILE *f = fopen((ziel + "/" + n + ".ppm").c_str(), "wb");
  fprintf(f, "P6 480 320 255\n");
  for (uint16_t p : bild) { uint8_t c[3] = { (uint8_t)((p >> 11) * 255 / 31), (uint8_t)((p >> 5 & 63) * 255 / 63), (uint8_t)((p & 31) * 255 / 31) }; fwrite(c, 3, 1, f); }
  fclose(f);
}
static int fehler = 0;
static void soll(const char *was, const std::string &ist, const char *teil) {
  bool ok = ist.find(teil) != std::string::npos;
  printf("%s %s: %s\n", ok ? "ok    " : "FALSCH", was, ist.c_str());
  fehler += !ok;
}
int main(int n, char **a) {
  if (n < 3) return 1;
  ziel = a[2];
  lv_init();
  lv_tick_set_cb([]() { return tick; });
  static uint8_t puffer[480 * 40 * 2];
  lv_display_t *d = lv_display_create(480, 320);
  lv_display_set_flush_cb(d, flush);
  lv_display_set_buffers(d, puffer, nullptr, sizeof puffer, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_indev_t *i = lv_indev_create();
  lv_indev_set_type(i, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(i, lesen);
  Lage l;
  l.wlan = l.waage = l.nfc = l.ruhig = true;
  strcpy(l.adresse, "192.168.1.20:3080");
  strcpy(l.netz, "Heimnetz");
  strcpy(l.ip, "192.168.1.77");
  strcpy(l.fassung, "0.4.0");
  ob_start([](const char *j) { letzte = j; });
  ob_lage(l);
  foto("00-start");
  ob_einmessen();
  foto("01-einmessen");
  ob_netz("PrintDock-Station"); // darf das Einmessen nicht verdrängen
  if (!ob_misst()) { printf("FALSCH Einmessen verdrängt\n"); fehler++; }
  ob_seite("");
  foto("02-einrichten");
  ob_code("482913");
  foto("03-koppeln");
  l.verbunden = true;
  l.gramm = 1248;
  ob_lage(l);
  std::vector<std::string> v;
  DIR *o = opendir(a[1]);
  while (dirent *e = readdir(o)) { std::string s = e->d_name; if (s.size() > 5 && s.substr(s.size() - 5) == ".json" && s != "koppeln.json") v.push_back(s); }
  closedir(o);
  std::sort(v.begin(), v.end());
  auto lade = [&](const std::string &name) {
    std::ifstream f(std::string(a[1]) + "/" + name + ".json");
    std::stringstream b;
    b << f.rdbuf();
    JsonDocument j;
    deserializeJson(j, b.str());
    ob_sicht(j);
  };
  for (auto &s : v) {
    std::string name = s.substr(0, s.size() - 5);
    l.gramm = name.rfind("bereit", 0) == 0 ? 0 : 1248;
    ob_lage(l);
    auto t = std::chrono::steady_clock::now();
    lade(name);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
    foto("p-" + name);
    if (ms > 5) printf("%-16s %.1f ms\n", name.c_str(), ms);
  }
  // Knöpfe
  lade("erkannt"); lauf(60);
  tipp(80, 280); soll("Kopieren", letzte, "copy");
  tipp(400, 280); soll("Einlegen", letzte, "place");
  lade("leer"); lauf(60);
  tipp(80, 200); soll("Vorhandene", letzte, "pick");
  tipp(240, 200); soll("Wie die letzte", letzte, "like");
  tipp(455, 20); soll("Schließen", letzte, "back");
  lade("waehlen"); lauf(60);
  tipp(200, 150); soll("Zweite Spule", letzte, "choose");
  lade("neu"); lauf(60);
  tipp(120, 90); tipp(180, 160); tipp(60, 230); foto("q-neu-gewaehlt");
  tipp(340, 285); soll("Anlegen", letzte, "\"m\":\"PETG\"");
  lade("bereit"); lauf(60);
  tipp(410, 280); foto("q-menue");
  tipp(240, 100); foto("q-kalibrieren");
  tipp(420, 140); tipp(350, 280); soll("Kalibrieren", letzte, "1010");
  ob_ergebnis(false); foto("q-kal-fehler");
  ob_seite("tara"); foto("q-tara"); ob_seite("anzeige"); foto("q-anzeige"); ob_seite("netz"); foto("q-netz"); ob_seite("info"); foto("q-info");
  lade("leer"); foto("q-auflegen-im-menue"); // Spule auflegen verlässt das Menü
  l.verbunden = false; ob_lage(l); foto("q-offline");
  l.wlan = false; l.gramm = 935; ob_lage(l); foto("q-offline-wlan");
  l.verbunden = l.wlan = true; ob_lage(l);
  lade("einlegen"); lauf(20000); foto("q-einlegen-20s"); letzte = ""; lauf(165000); soll("Zeit abgelaufen", letzte, "back");
  lade("bereit"); l.nfc = false; ob_lage(l); foto("q-ohne-nfc"); l.nfc = true; ob_lage(l);
  // andere Akzentfarbe
  { JsonDocument j; std::ifstream f(std::string(a[1]) + "/erkannt.json"); std::stringstream b; b << f.rdbuf(); deserializeJson(j, b.str()); j["accent"] = "#3D5A80"; ob_sicht(j); foto("q-stahlblau"); }
  lv_mem_monitor_t m; (void)m;
  printf("Fehler: %d\n", fehler);
  return fehler ? 1 : 0;
}

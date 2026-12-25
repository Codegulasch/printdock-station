#if defined(TOUCH_UI) || defined(SIM)
#include "oberflaeche.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include <lvgl.h>
extern "C" {
#include "bild.h"
#include "farben.h"
}

LV_FONT_DECLARE(kz_13); LV_FONT_DECLARE(kz_13b); LV_FONT_DECLARE(kz_15b); LV_FONT_DECLARE(kz_16);
LV_FONT_DECLARE(kz_18b); LV_FONT_DECLARE(kz_22b); LV_FONT_DECLARE(kz_26b); LV_FONT_DECLARE(kz_30b);
LV_FONT_DECLARE(kz_72b); LV_FONT_DECLARE(kz_icons_22);

#define I_ZU "\xEF\x80\x8D"
#define I_WARN "\xEF\x81\xB1"
#define I_HAKEN "\xEF\x80\x8C"
#define I_MINUS "\xEF\x81\xA8"
#define I_PLUS "\xEF\x81\xA7"
#define I_WLAN "\xEF\x87\xAB"
#define I_REGLER "\xEF\x87\x9E"
#define I_NEU "\xEF\x80\xA1"
#define I_WERKZEUG "\xEF\x82\xAD"
#define I_INFO "\xEF\x85\x9B"
#define I_PUNKT "\xEF\x86\x92"

#define AKZENT g_akz.akzent
#define DUNKEL g_akz.dunkel

enum Seite { S_START, S_PRINTDOCK, S_OFFLINE, S_CODE, S_NETZ_OFFEN, S_TEXT, S_MENUE, S_TARA, S_KAL, S_ANZEIGE, S_NETZ, S_INFO, S_FINGER };

static tat_cb_t melden;
static lv_obj_t *wurzel;
static Seite seite = S_START, danach = S_START; // danach: Seite nach dem Einmessen
static JsonDocument sicht;          // letzte Ansicht von PrintDock
static Lage lage;
static std::string g_titel, g_text, g_code, g_letzte;
static bool g_knopf = false;
static lv_obj_t *l_kopf, *l_gewicht, *l_rest, *b_rest, *l_status, *b_kal, *l_kalg;
static uint32_t rest_ende;          // „Jetzt einlegen“: Ablauf in lv_tick
static int rest_ganz = 180, kal_g = 1000;
static bool kal_laeuft = false;
// Auswahl auf „Neu anlegen“
static int w_material, w_farbe, w_marke;

static lv_color_t C(uint32_t c) { return lv_color_hex(c); }
static uint32_t hex(const char *s, uint32_t sonst = 0x8A8F98) { return s && *s == '#' ? strtoul(s + 1, nullptr, 16) : sonst; }
static std::string txt(const char *f, ...) {
  char b[220];
  va_list a;
  va_start(a, f);
  vsnprintf(b, sizeof b, f, a);
  va_end(a);
  return b;
}

// ---------------------------------------------------------------- Bausteine

static lv_obj_t *kasten(lv_obj_t *p, int x, int y, int w, int h, uint32_t farbe = 0xFFFFFFFF, int rund = 0) {
  lv_obj_t *o = lv_obj_create(p);
  lv_obj_remove_style_all(o);
  lv_obj_remove_flag(o, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  if (farbe != 0xFFFFFFFF) {
    lv_obj_set_style_bg_color(o, C(farbe), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  }
  lv_obj_set_style_radius(o, rund, 0);
  return o;
}
static lv_obj_t *schrift(lv_obj_t *p, int x, int y, int w, const char *t, const lv_font_t *f, uint32_t farbe = F_TINTE, bool umbruch = false) {
  lv_obj_t *l = lv_label_create(p);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, C(farbe), 0);
  lv_obj_set_pos(l, x, y);
  if (umbruch && f == &kz_16) lv_obj_set_style_text_line_space(l, 3, 0);
  if (w) {
    lv_label_set_long_mode(l, umbruch ? LV_LABEL_LONG_WRAP : LV_LABEL_LONG_DOT);
    lv_obj_set_width(l, w);
    if (!umbruch) lv_obj_set_height(l, lv_font_get_line_height(f));
  }
  lv_label_set_text(l, t ? t : "");
  return l;
}
static int hoehe(lv_obj_t *o) {
  lv_obj_update_layout(o);
  return lv_obj_get_height(o);
}

struct Tat { std::string json; void (*fn)(int); int wert; };
static void tat_cb(lv_event_t *e) {
  Tat *t = (Tat *)lv_event_get_user_data(e);
  if (lv_event_get_code(e) == LV_EVENT_DELETE) { delete t; return; }
  if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
  Tat k = *t; // der Knopf kann beim Seitenwechsel verschwinden
  if (k.fn) k.fn(k.wert);
  if (!k.json.empty() && melden) melden(k.json.c_str());
}
static void tippbar(lv_obj_t *o, const char *json, void (*fn)(int) = nullptr, int wert = 0) {
  lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(o, tat_cb, LV_EVENT_ALL, new Tat{ json ? json : "", fn, wert });
}
static lv_obj_t *knopf(int x, int w, const char *t, bool voll, const char *json, void (*fn)(int) = nullptr, int wert = 0, int y = 258, int h = 50) {
  lv_obj_t *b = kasten(wurzel, x, y, w, h, voll ? AKZENT : F_FLAECHE, 8);
  lv_obj_set_style_bg_color(b, C(voll ? DUNKEL : F_SPUR), LV_STATE_PRESSED);
  lv_obj_set_style_opa(b, LV_OPA_40, LV_STATE_DISABLED);
  lv_obj_center(schrift(b, 0, 0, 0, t, &kz_15b, voll ? 0xFFFFFF : F_TINTE));
  tippbar(b, json, fn, wert);
  return b;
}
static void zurueck(int);
static void kopf(const char *titel, const char *rechts, bool zu = false, void (*fn)(int) = nullptr) {
  lv_obj_t *k = kasten(wurzel, 0, 0, 480, 44, DUNKEL);
  schrift(k, 14, 11, zu ? 200 : 210, titel, &kz_18b, 0xFFFFFF);
  l_kopf = schrift(k, 214, 13, zu ? 206 : 252, rechts, &kz_16, 0xFFFFFF);
  lv_obj_set_style_text_align(l_kopf, LV_TEXT_ALIGN_RIGHT, 0);
  if (zu) {
    lv_obj_t *x = kasten(k, 428, 0, 52, 44);
    lv_obj_center(schrift(x, 0, 0, 0, I_ZU, &kz_icons_22, 0xFFFFFF));
    tippbar(x, fn ? nullptr : "{\"do\":\"back\"}", fn);
  }
}
static lv_obj_t *balken(int x, int y, int w, int h, float anteil) {
  lv_obj_t *s = kasten(wurzel, x, y, w, h, F_SPUR, 4);
  lv_obj_set_style_clip_corner(s, true, 0);
  anteil = anteil < 0 ? 0 : anteil > 1 ? 1 : anteil;
  return kasten(s, 0, 0, (int)(w * anteil), h, AKZENT);
}

// ---------------------------------------------------------------- Bilder

static pkt_t pr(float x, float y, float z, float f, pkt_t o) { return { o.x + .8660254f * (x + z) * f, o.y + (y + .5f * (x - z)) * f }; }
/** Umriss (im Uhrzeigersinn, y nach unten) von z0 nach z1 ausziehen: sichtbar sind oben und rechts liegende Kanten */
static void auszug(bild_t *b, const std::vector<pkt_t> &p, float z0, float z1, float f, pkt_t o, uint32_t farbe) {
  int n = (int)p.size();
  std::vector<int> r;
  for (int i = 0; i < n; i++) r.push_back(i);
  std::vector<float> tiefe(n);
  for (int i = 0; i < n; i++) { const pkt_t &a = p[i], &c = p[(i + 1) % n]; tiefe[i] = (a.x + c.x - a.y - c.y) / 2; }
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && tiefe[r[j]] < tiefe[r[j - 1]]; j--) std::swap(r[j], r[j - 1]);
  for (int i : r) {
    const pkt_t &a = p[i], &c = p[(i + 1) % n];
    float dx = c.x - a.x, dy = c.y - a.y, l = hypotf(dx, dy);
    if (l < 1e-6f) continue;
    float nx = dy / l, ny = -dx / l; // nach außen
    if (nx - ny <= 1e-4f) continue;
    float up = fmaxf(0, -ny), re = fmaxf(0, nx), t = up * up / (up * up + re * re + 1e-9f);
    uint32_t ton = farbe_mix(farbe_mix(farbe, 0, 34), farbe_mix(farbe, 0xFFFFFF, 34), (int)(t * 100));
    pkt_t q[4] = { pr(a.x, a.y, z0, f, o), pr(c.x, c.y, z0, f, o), pr(c.x, c.y, z1, f, o), pr(a.x, a.y, z1, f, o) };
    bild_flaeche(b, q, 4, ton);
    bild_linie(b, q, 4, .7f, ton); // schließt die Fugen
  }
  std::vector<pkt_t> v;
  for (auto &a : p) v.push_back(pr(a.x, a.y, z0, f, o));
  bild_flaeche(b, v.data(), n, farbe);
}
static std::vector<pkt_t> mulde() {
  std::vector<pkt_t> p = { { -86, 104 }, { -86, 52 } };
  for (int a = 142; a > 37; a -= 8) p.push_back({ 88 * cosf(a * .0174533f), 88 * sinf(a * .0174533f) });
  p.push_back({ 86, 52 });
  p.push_back({ 86, 104 });
  return p;
}
static lv_obj_t *feld(int x, int y, int w, int h, bild_t **b) {
  lv_obj_t *k = kasten(wurzel, x, y, w, h, F_FLAECHE, 8);
  return bild_neu(k, w, h, b);
}
static float voll(JsonObject s) { float n = s["net"] | 1000.f; return n > 0 ? (s["g"] | 0.f) / n : 0; }
/** Spule auf der Waage; hoch = noch in der Luft, mit Pfeil */
static void bild_waage(uint32_t farbe, float fuell, bool hoch) {
  bild_t *b;
  feld(14, 56, 190, 190, &b);
  float f = hoch ? .515f : .65f; // Umriss mit Spule: 206 breit, 272 hoch (in der Luft 346)
  pkt_t o = { 95 - 20 * f, 6 + (hoch ? 194 : 120) * f };
  auszug(b, mulde(), -2, 56, f, o, 0x5F6B62);
  float w = 190 * f;
  bild_spule(b, o.x - 73 * f, o.y - (120 + (hoch ? 74 : 0)) * f, w, farbe, fuell, false);
  if (!hoch) return auszug(b, mulde(), -10, -2, f, o, 0x5F6B62);
  auszug(b, mulde(), -10, -2, f, o, 0x5F6B62);
  pkt_t p[2] = { { 146, 84 }, { 146, 104 } };
  bild_pfeil(b, p, 2, 6, AKZENT);
}
static void bild_klein(lv_obj_t *p, int x, int y, int w, uint32_t farbe, float fuell) {
  bild_t *b;
  lv_obj_t *o = bild_neu(p, w, (int)(w * 1.14f) + 1, &b);
  lv_obj_set_pos(o, x, y);
  bild_spule(b, 0, 0, w, farbe, fuell, false);
}
static std::vector<pkt_t> rechteck(float x, float y, float w, float h) { return { { x, y + h }, { x, y }, { x + w, y }, { x + w, y + h } }; }
static void bild_einlegen(uint32_t farbe, float fuell) {
  bild_t *b;
  feld(14, 56, 190, 190, &b);
  bild_spule(b, 38, 10, 80, farbe, fuell, false);
  pkt_t p[2] = { { 128, 42 }, { 142, 58 } };
  bild_pfeil(b, p, 2, 6, AKZENT);
  pkt_t o = { 96, 104 };
  float f = .37f;
  auszug(b, rechteck(0, 0, 150, 150), 0, 60, f, o, 0xC9CDC7);
  auto platte = [&](float x, float y, float w, float h, uint32_t c) { pkt_t q[4] = { pr(x, y, 0, f, o), pr(x + w, y, 0, f, o), pr(x + w, y + h, 0, f, o), pr(x, y + h, 0, f, o) }; bild_flaeche(b, q, 4, c); };
  platte(12, 14, 126, 96, 0x3F4641);
  platte(20, 96, 110, 8, 0xE8792B);
}

// ---------------------------------------------------------------- Ansichten von PrintDock

static std::string name_von(JsonObject s) { return txt("%s %s", s["m"] | "", s["c"] | ""); }
static std::string gewicht() { return lage.waage ? txt("%d g", (int)lroundf(lage.gramm)) : std::string("ohne Waage"); }
static std::string gewicht_kopf() {
  const char *v = sicht["v"] | "";
  if (seite == S_PRINTDOCK && !strcmp(v, "idle")) return "verbunden, " + gewicht();
  return lage.waage ? gewicht() + " auf der Waage" : "";
}
/** Rechts neben dem Bild: Überschrift und Text, senkrecht mittig */
static void rechts(const char *titel, const char *text, const lv_font_t *f = &kz_26b) {
  lv_obj_t *t = schrift(wurzel, 222, 0, 246, titel, f, F_TINTE, true);
  lv_obj_t *u = schrift(wurzel, 222, 0, 244, text, &kz_16, F_TINTE, true);
  int a = hoehe(t), b = hoehe(u), y = 151 - (a + 8 + b) / 2;
  lv_obj_set_y(t, y);
  lv_obj_set_y(u, y + a + 8);
}
static void menue_auf(int) { ob_seite("menue"); }
static void tara_auf(int) { ob_seite("tara"); }

static void v_bereit() {
  std::string n = sicht["name"] | "Station";
  kopf(n.c_str(), gewicht_kopf().c_str());
  bild_waage(0xB9BDB7, .75f, true);
  const char *dr = sicht["printer"] | "";
  std::string t = *dr ? txt("Sie wird danach %s zugeordnet.", dr) : std::string("Mit dem Tag nach hinten und nach unten.");
  if (lage.feuchte >= 0) t += txt("\nLuftfeuchte %d %%", (int)lroundf(lage.feuchte));
  if (lage.nfc) rechts("Spule auflegen", t.c_str(), &kz_30b);
  else rechts("NFC-Leser fehlt", "Prüfe das Kabel und die beiden Schalter am Leser: 1 an, 2 aus. Danach kurz den Strom trennen.");
  JsonObject s = sicht["last"];
  int x = 14;
  if (!s.isNull()) {
    lv_obj_t *k = kasten(wurzel, 14, 258, 204, 50, F_FLAECHE, 8);
    bild_klein(k, 10, 7, 32, hex(s["hex"]), voll(s));
    schrift(k, 52, 8, 146, "Zuletzt", &kz_13, F_MATT);
    schrift(k, 52, 24, 146, txt("%s, %d g", name_von(s).c_str(), (int)(s["g"] | 0)).c_str(), &kz_15b);
    x = 226;
  }
  int w = (466 - x - 8) / 2;
  knopf(x, w, "Tara", false, "{\"do\":\"_tara\"}", tara_auf);
  knopf(x + w + 8, w, "Menü", false, nullptr, menue_auf);
}
static void v_spule() {
  JsonObject s = sicht["s"];
  kopf(txt("Spule %s", s["nr"] | "").c_str(), sicht["status"] | "");
  bild_waage(hex(s["hex"]), voll(s), false);
  schrift(wurzel, 222, 60, 244, name_von(s).c_str(), &kz_18b);
  const char *m = s["brand"] | "", *wo = s["at"] | "";
  schrift(wurzel, 222, 83, 244, (*m && *wo ? txt("%s, %s", m, wo) : std::string(*m ? m : wo)).c_str(), &kz_16, F_MATT);
  lv_obj_t *z = schrift(wurzel, 219, 111, 0, txt("%d", (int)(s["g"] | 0)).c_str(), &kz_72b);
  lv_obj_update_layout(z);
  schrift(wurzel, 219 + lv_obj_get_width(z) + 5, 111 + lv_font_get_line_height(&kz_72b) - kz_72b.base_line - (lv_font_get_line_height(&kz_30b) - kz_30b.base_line), 0, "g", &kz_30b);
  balken(222, 192, 244, 12, voll(s));
  schrift(wurzel, 222, 212, 244, (s["tare"] | 0) > 0 || (int)(s["g"] | 0) == (int)(s["net"] | 0) ? txt("von %d g, etwa %d m", (int)(s["net"] | 0), (int)(s["len"] | 0)).c_str() : "Leergewicht unbekannt, Rest geschätzt", &kz_16);
  knopf(14, 145, "Kopieren", false, "{\"do\":\"copy\"}");
  knopf(167, 146, "Tag schreiben", false, "{\"do\":\"write\"}");
  knopf(321, 145, "Einlegen", true, "{\"do\":\"place\"}");
}
static lv_obj_t *karte(int i, const char *t, const char *s, const char *json) {
  lv_obj_t *k = kasten(wurzel, 14 + i * 153, 100, 146, 208, F_FLAECHE, 8);
  lv_obj_set_style_bg_color(k, C(F_SPUR), LV_STATE_PRESSED);
  schrift(k, 14, 134, 126, t, &kz_18b);
  schrift(k, 14, 160, 124, s, &kz_13, F_MATT, true);
  tippbar(k, json);
  return k;
}
static void v_leer() {
  const char *art = sicht["kind"] | "blank";
  kopf(!strcmp(art, "blank") ? "Leerer Tag" : !strcmp(art, "data") ? "Neue Spule" : "Unbekannter Tag", gewicht_kopf().c_str(), true);
  schrift(wurzel, 14, 58, 452, "Welche Spule ist das?", &kz_26b);
  lv_obj_t *k = karte(0, "Vorhandene", "aus PrintDock wählen", "{\"do\":\"pick\"}");
  bild_klein(k, 14, 30, 68, 0xE8792B, .6f);
  bild_klein(k, 42, 30, 68, 0x4C9A3F, .8f);
  JsonObject d = sicht["data"], l = sicht["last"];
  if (!d.isNull()) {
    k = karte(1, "Wie am Tag", name_von(d).c_str(), "{\"do\":\"fromtag\"}");
    bild_klein(k, 14, 30, 68, hex(d["hex"]), 1);
  } else if (!l.isNull()) {
    k = karte(1, "Wie die letzte", (name_von(l) + ", neu und voll").c_str(), "{\"do\":\"like\"}");
    bild_klein(k, 14, 30, 68, hex(l["hex"]), 1);
  }
  k = karte(d.isNull() && l.isNull() ? 1 : 2, "Neu anlegen", "Material und Farbe wählen", "{\"do\":\"new\"}");
  kasten(k, 43, 34, 11, 66, AKZENT, 5);
  kasten(k, 15, 62, 66, 11, AKZENT, 5);
}
static lv_obj_t *rollfeld(int x, int y, int w, int h, lv_dir_t d) {
  lv_obj_t *o = kasten(wurzel, x, y, w, h);
  lv_obj_add_flag(o, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
  lv_obj_set_scroll_dir(o, d);
  lv_obj_set_scrollbar_mode(o, d == LV_DIR_VER ? LV_SCROLLBAR_MODE_AUTO : LV_SCROLLBAR_MODE_OFF); // quer zeigt der angeschnittene Knopf, dass es weitergeht
  lv_obj_set_style_bg_color(o, C(F_MATT), LV_PART_SCROLLBAR);
  lv_obj_set_style_bg_opa(o, LV_OPA_50, LV_PART_SCROLLBAR);
  lv_obj_set_style_radius(o, 2, LV_PART_SCROLLBAR);
  lv_obj_set_style_width(o, 4, LV_PART_SCROLLBAR);
  return o;
}
static void v_waehlen() {
  JsonArray l = sicht["list"];
  int n = l.size(), alle = sicht["total"] | n;
  kopf("Spule wählen", n ? txt("%d ohne Tag", alle).c_str() : "", true);
  if (!n) {
    schrift(wurzel, 24, 110, 432, "Alle Spulen haben schon einen Tag", &kz_26b, F_TINTE, true);
    schrift(wurzel, 24, 176, 432, "Geh zurück und leg die Spule neu an.", &kz_16, F_TINTE, true);
    return;
  }
  lv_obj_t *f = rollfeld(14, 52, 462, 268, LV_DIR_VER);
  int y = 4;
  for (JsonObject s : l) {
    lv_obj_t *k = kasten(f, 0, y, 452, 56, F_FLAECHE, 8);
    lv_obj_set_style_bg_color(k, C(F_SPUR), LV_STATE_PRESSED);
    bild_klein(k, 12, 6, 38, hex(s["hex"]), voll(s));
    schrift(k, 64, 9, 290, name_von(s).c_str(), &kz_15b);
    const char *m = s["brand"] | "";
    schrift(k, 64, 30, 290, (*m ? txt("%s, %s", s["nr"] | "", m) : std::string(s["nr"] | "")).c_str(), &kz_13, F_MATT);
    lv_obj_t *g = schrift(k, 350, 18, 88, txt("%d g", (int)(s["g"] | 0)).c_str(), &kz_15b);
    lv_obj_set_style_text_align(g, LV_TEXT_ALIGN_RIGHT, 0);
    tippbar(k, txt("{\"do\":\"choose\",\"id\":\"%s\"}", s["id"] | "").c_str());
    y += 62;
  }
  if (alle > n) schrift(f, 2, y + 4, 440, txt("%d weitere findest du in PrintDock.", alle - n).c_str(), &kz_13, F_MATT);
}

static void neu_zeichnen();
static lv_obj_t *neu_text;
static std::vector<lv_obj_t *> neu_k[3];
static int *wahl_von(int r) { return r == 0 ? &w_material : r == 1 ? &w_farbe : &w_marke; }
static std::string neu_name() {
  JsonArray m = sicht["materials"], f = sicht["colors"], b = sicht["brands"];
  std::string t = txt("%s %s", m[w_material] | "PLA", f[w_farbe]["c"] | "");
  if (w_marke >= 0) t += txt(", %s", b[w_marke] | "");
  return t;
}
static void neu_markieren(int r) {
  for (int i = 0; i < (int)neu_k[r].size(); i++) {
    lv_obj_t *o = neu_k[r][i];
    bool an = i == *wahl_von(r);
    if (r == 1) {
      lv_obj_set_style_outline_width(o, an ? 3 : 0, 0);
      lv_obj_set_style_outline_pad(o, 2, 0);
      lv_obj_set_style_outline_color(o, C(AKZENT), 0);
      continue;
    }
    lv_obj_set_style_bg_color(o, C(an ? g_akz.zart : F_FLAECHE), 0);
    lv_obj_set_style_border_width(o, an ? 2 : 0, 0);
    lv_obj_set_style_border_color(o, C(AKZENT), 0);
  }
  if (neu_text) lv_label_set_text(neu_text, neu_name().c_str());
}
static void neu_wahl(int w) {
  int r = w / 1000, i = w % 1000;
  *wahl_von(r) = r == 2 && w_marke == i ? -1 : i; // Hersteller lässt sich wieder abwählen
  neu_markieren(r);
}
static void neu_anlegen(int) {
  JsonDocument d;
  d["do"] = "create";
  d["m"] = sicht["materials"][w_material];
  d["c"] = sicht["colors"][w_farbe]["c"];
  d["hex"] = sicht["colors"][w_farbe]["hex"];
  if (w_marke >= 0) d["brand"] = sicht["brands"][w_marke];
  std::string o;
  serializeJson(d, o);
  melden(o.c_str());
}
static void v_neu() {
  kopf("Neue Spule", gewicht_kopf().c_str(), true);
  static const char *const t[3] = { "Material", "Farbe", "Hersteller" };
  for (int r = 0; r < 3; r++) {
    neu_k[r].clear();
    schrift(wurzel, 14, 50 + r * 68, 300, t[r], &kz_13, F_MATT);
    lv_obj_t *f = rollfeld(8, 66 + r * 68, 472, 50, LV_DIR_HOR);
    int x = 6;
    if (r == 1) {
      for (JsonObject c : sicht["colors"].as<JsonArray>()) {
        lv_obj_t *k = kasten(f, x, 5, 40, 40, hex(c["hex"]), 8);
        tippbar(k, nullptr, neu_wahl, 1000 + (int)neu_k[1].size());
        neu_k[1].push_back(k);
        x += 48;
      }
    } else {
      for (const char *m : sicht[r ? "brands" : "materials"].as<JsonArray>()) {
        lv_obj_t *k = kasten(f, x, 3, 60, 44, F_FLAECHE, 8);
        lv_obj_t *l = schrift(k, 0, 0, 0, m, &kz_15b);
        lv_obj_update_layout(l);
        int w = LV_MAX(60, lv_obj_get_width(l) + 28);
        lv_obj_set_width(k, w);
        lv_obj_center(l);
        tippbar(k, nullptr, neu_wahl, r * 1000 + (int)neu_k[r].size());
        neu_k[r].push_back(k);
        x += w + 6;
      }
    }
    kasten(f, x, 0, 8, 10); // Rand am Ende
  }
  neu_text = nullptr;
  for (int r = 0; r < 3; r++) neu_markieren(r);
  neu_text = schrift(wurzel, 14, 276, 200, neu_name().c_str(), &kz_15b);
  knopf(222, 244, "Anlegen", true, nullptr, neu_anlegen, 0, 262, 48);
}
static void punkt_zeile(int y, const char *t, int stand) { // 0 offen, 1 läuft, 2 fertig
  lv_obj_t *k = kasten(wurzel, 222, y, 22, 22, stand == 2 ? F_GUT : stand ? AKZENT : F_SPUR, 11);
  if (stand == 2) {
    static const lv_point_precise_t p[3] = { { 6, 11 }, { 10, 15 }, { 16, 7 } };
    lv_obj_t *l = lv_line_create(k);
    lv_line_set_points(l, p, 3);
    lv_obj_set_style_line_width(l, 3, 0);
    lv_obj_set_style_line_color(l, C(0xFFFFFF), 0);
  } else if (stand) lv_obj_center(kasten(k, 0, 0, 8, 8, 0xFFFFFF, 4));
  schrift(wurzel, 254, y + 1, 212, t, stand == 1 ? &kz_15b : &kz_16, stand ? F_TINTE : F_MATT);
}
static void v_schreiben() {
  JsonObject s = sicht["s"];
  bool warten = (sicht["step"] | 0) == 0, neu = sicht["isNew"] | false;
  kopf(txt("Spule %s", s["nr"] | "").c_str(), name_von(s).c_str());
  bild_waage(hex(s["hex"]), voll(s), warten);
  if (warten) {
    rechts("Tag auflegen", txt("Leg die Spule %s mit ihrem Tag auf die Station.", name_von(s).c_str()).c_str());
    knopf(14, 452, "Abbrechen", false, "{\"do\":\"back\"}");
    return;
  }
  schrift(wurzel, 222, 74, 244, "Spule liegen lassen", &kz_22b);
  int y = 116;
  if (neu) { punkt_zeile(y, "In PrintDock angelegt", 2); y += 34; }
  punkt_zeile(y, "Tag beschreiben", 1);
  punkt_zeile(y + 34, "Tag gegenlesen", 0);
}
static void v_fertig() {
  JsonObject s = sicht["s"];
  kopf(txt("Spule %s", s["nr"] | "").c_str(), "gespeichert");
  bild_waage(hex(s["hex"]), voll(s), false);
  int t = s["tare"] | 0;
  const char *m = s["brand"] | "";
  std::string z = name_von(s);
  if (*m) z += txt(", %s", m);
  z += txt("\n%d g", (int)(s["g"] | 0));
  if (t) z += txt(", Leerspule %d g", t);
  rechts(sicht["title"] | "Fertig", z.c_str());
  knopf(14, 145, "Fertig", false, "{\"do\":\"back\"}");
  knopf(167, 146, "Noch eine", false, "{\"do\":\"copy\"}");
  knopf(321, 145, "Einlegen", true, "{\"do\":\"place\"}");
}
static void v_kopie() {
  JsonObject s = sicht["s"];
  kopf("Kopieren", gewicht_kopf().c_str());
  bild_waage(hex(s["hex"]), 1, true);
  rechts("Neue Spule auflegen", txt("Sie wird angelegt wie %s: %s, neu und voll.", s["nr"] | "", name_von(s).c_str()).c_str());
  knopf(14, 452, "Abbrechen", false, "{\"do\":\"back\"}");
}
static std::string rest_text(int s) { return txt("noch %d:%02d", s / 60, s % 60); }
static void v_einlegen() {
  JsonObject s = sicht["s"];
  int r = sicht["left"] | 180;
  rest_ende = lv_tick_get() + r * 1000;
  rest_ganz = LV_MAX(180, r);
  kopf(txt("Spule %s", s["nr"] | "").c_str(), rest_text(r).c_str());
  l_rest = l_kopf;
  bild_einlegen(hex(s["hex"]), voll(s));
  schrift(wurzel, 222, 88, 254, "Jetzt in den Drucker", &kz_22b);
  schrift(wurzel, 222, 122, 244, txt("Das nächste Fach, in das du eine Spule steckst, bekommt %s.", name_von(s).c_str()).c_str(), &kz_16, F_TINTE, true);
  b_rest = balken(222, 206, 244, 12, r / (float)rest_ganz);
  knopf(14, 452, "Zurück ins Lager", false, "{\"do\":\"store\"}");
}
static void haken(int x, int y) {
  lv_obj_t *k = kasten(wurzel, x, y, 104, 104, F_GUT, 52);
  static const lv_point_precise_t p[3] = { { 28, 54 }, { 46, 72 }, { 78, 34 } };
  lv_obj_t *l = lv_line_create(k);
  lv_line_set_points(l, p, 3);
  lv_obj_set_style_line_width(l, 11, 0);
  lv_obj_set_style_line_color(l, C(0xFFFFFF), 0);
  lv_obj_set_style_line_rounded(l, true, 0);
}
static void v_eingelegt() {
  JsonObject s = sicht["s"];
  kopf(txt("Spule %s", s["nr"] | "").c_str(), "eingelegt");
  kasten(wurzel, 14, 56, 190, 190, F_FLAECHE, 8);
  haken(57, 99);
  rechts("Eingelegt", txt("%s ist jetzt in %s, %s.", name_von(s).c_str(), sicht["printer"] | "", sicht["slot"] | "").c_str());
  knopf(14, 452, "Fertig", false, "{\"do\":\"back\"}");
}
static void v_fehler(const char *titel, const char *text, const char *json, void (*fn)(int) = nullptr) {
  kopf("Station", lage.verbunden ? "verbunden" : "");
  kasten(wurzel, 14, 56, 190, 190, F_FLAECHE, 8);
  static const lv_point_precise_t d[4] = { { 60, 8 }, { 112, 100 }, { 8, 100 }, { 60, 8 } };
  lv_obj_t *b0;
  bild_t *b;
  b0 = bild_neu(wurzel, 124, 112, &b);
  lv_obj_set_pos(b0, 48, 92);
  pkt_t p[4];
  for (int i = 0; i < 4; i++) p[i] = { (float)d[i].x, (float)d[i].y };
  bild_flaeche(b, p, 3, F_STOERUNG);
  bild_linie(b, p, 4, 12, F_STOERUNG);
  pkt_t a[2] = { { 60, 38 }, { 60, 66 } }, c[2] = { { 60, 84 }, { 60, 84.5f } };
  bild_linie(b, a, 2, 10, 0xFFFFFF);
  bild_linie(b, c, 2, 11, 0xFFFFFF);
  rechts(titel, text);
  if (json || fn) knopf(14, 452, "Verstanden", false, json, fn);
}
static void v_notiz() {
  kopf("Station", "");
  schrift(wurzel, 30, 96, 420, sicht["title"] | "", &kz_30b, F_TINTE, true);
  schrift(wurzel, 30, 146, 420, sicht["text"] | "", &kz_16, F_TINTE, true);
  knopf(14, 452, "Verstanden", false, "{\"do\":\"back\"}");
}

// ---------------------------------------------------------------- Seiten der Station selbst

static void zeichnen();
static void geh(int s) {
  if (s == S_FINGER) danach = seite;
  seite = (Seite)s;
  zeichnen();
}
/** Seite von außen setzen; das Einmessen darf dabei niemand verdrängen */
static void setze(Seite s) {
  if (seite == S_FINGER) { danach = s; return; }
  seite = s;
  zeichnen();
}
/** Dorthin, wo man ohne offene Seite wäre */
static void zurueck(int) { seite = lage.verbunden && !sicht["v"].isNull() ? S_PRINTDOCK : g_letzte.empty() ? S_START : S_OFFLINE; zeichnen(); }

static void s_start() {
  kasten(wurzel, 0, 0, 480, 320, DUNKEL);
  lv_obj_t *t = schrift(wurzel, 0, 118, 480, "PrintDock Station", &kz_30b, 0xFFFFFF);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
  t = schrift(wurzel, 20, 162, 440, g_text.empty() ? "startet" : g_text.c_str(), &kz_16, 0xFFFFFF, true);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
  t = schrift(wurzel, 0, 288, 480, txt("Version %s", lage.fassung).c_str(), &kz_13, g_akz.matt);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
}
static void s_offline() {
  kopf("Station", lage.wlan ? "getrennt" : "kein WLAN");
  lv_obj_t *k = kasten(wurzel, 14, 56, 190, 190, F_FLAECHE, 8);
  schrift(k, 14, 14, 160, "Auf der Waage", &kz_16, F_MATT);
  l_gewicht = schrift(k, 0, 66, 190, lage.waage ? txt("%d", (int)lroundf(lage.gramm)).c_str() : "-", fabsf(lage.gramm) < 1000 ? &kz_72b : &kz_30b);
  lv_obj_set_style_text_align(l_gewicht, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_t *g = schrift(k, 0, 150, 190, "Gramm", &kz_16);
  lv_obj_set_style_text_align(g, LV_TEXT_ALIGN_CENTER, 0);
  if (lage.wlan) rechts("PrintDock ist nicht erreichbar", txt("Die Waage wiegt weiter, bucht aber nichts. Gesucht wird %s.", lage.adresse).c_str(), &kz_22b);
  else rechts("Kein WLAN", "Die Station verbindet sich von selbst, sobald das Netz wieder da ist.", &kz_22b);
  knopf(14, 222, "Tara", false, "{\"do\":\"_tara\"}");
  knopf(244, 222, "Menü", false, nullptr, menue_auf);
}
static void s_code() {
  kopf("Koppeln", "wartet auf dich");
  schrift(wurzel, 24, 62, 440, "Gib diesen Code in PrintDock frei", &kz_22b);
  std::string c = g_code.size() == 6 ? g_code.substr(0, 3) + " " + g_code.substr(3) : g_code;
  lv_obj_t *k = kasten(wurzel, 14, 102, 452, 112, F_FLAECHE, 8);
  lv_obj_center(schrift(k, 0, 0, 0, c.c_str(), &kz_72b));
  schrift(wurzel, 24, 228, 432, "In PrintDock: Einstellungen, PrintDock Station, Koppeln.", &kz_16, F_TINTE, true);
  schrift(wurzel, 24, 280, 280, lage.adresse, &kz_13, F_MATT);
  knopf(306, 160, "Adresse ändern", false, nullptr, geh, S_NETZ);
}
static void s_netz_offen() {
  kopf("Einrichten", "WLAN und PrintDock");
  lv_obj_t *k = kasten(wurzel, 14, 56, 190, 190, F_FLAECHE, 8);
  lv_obj_t *q = lv_qrcode_create(k);
  lv_qrcode_set_size(q, 160);
  lv_qrcode_set_dark_color(q, C(F_TINTE));
  lv_qrcode_set_light_color(q, C(0xFFFFFF));
  std::string w = "WIFI:T:nopass;S:" + g_text + ";;";
  lv_qrcode_update(q, w.c_str(), w.size());
  lv_obj_center(q);
  schrift(wurzel, 222, 58, 246, "Mit dem Handy verbinden", &kz_18b);
  schrift(wurzel, 222, 88, 246, txt("1. Code scannen oder das WLAN %s wählen.\n2. Die Seite öffnet sich, sonst 192.168.4.1 aufrufen.\n3. Dein WLAN und die Adresse von PrintDock eintragen.", g_text.c_str()).c_str(), &kz_16, F_TINTE, true);
  schrift(wurzel, 14, 276, 452, "Danach verbindet sich die Station von selbst.", &kz_16, F_MATT);
}
static void s_text() {
  if (g_knopf) return v_fehler(g_titel.c_str(), g_text.c_str(), nullptr, zurueck);
  kopf("Station", "");
  schrift(wurzel, 30, 110, 420, g_titel.c_str(), &kz_30b, F_TINTE, true);
  schrift(wurzel, 30, 160, 420, g_text.c_str(), &kz_16, F_TINTE, true);
}
static void s_menue() {
  kopf("Menü", "", true, zurueck);
  static const struct { const char *ic, *t, *s; Seite z; const char *json; } m[6] = {
    { I_NEU, "Tara", "Waage auf null", S_TARA, "{\"do\":\"_tara\"}" }, { I_WERKZEUG, "Kalibrieren", "mit bekanntem Gewicht", S_KAL, nullptr },
    { I_REGLER, "Anzeige", "Helligkeit und Drehung", S_ANZEIGE, nullptr }, { I_WLAN, "WLAN", "und Adresse", S_NETZ, nullptr },
    { I_PUNKT, "Berührung", "Display einmessen", S_FINGER, "{\"do\":\"_finger\"}" }, { I_INFO, "Info", "Version und Zustand", S_INFO, nullptr } };
  for (int i = 0; i < 6; i++) {
    lv_obj_t *k = kasten(wurzel, 14 + i % 3 * 153, 58 + i / 3 * 128, 146, 120, F_FLAECHE, 8);
    lv_obj_set_style_bg_color(k, C(F_SPUR), LV_STATE_PRESSED);
    schrift(k, 14, 16, 0, m[i].ic, &kz_icons_22, AKZENT);
    schrift(k, 14, 54, 126, m[i].t, &kz_18b);
    schrift(k, 14, 78, 126, m[i].s, &kz_13, F_MATT, true);
    tippbar(k, m[i].json, geh, m[i].z);
  }
}
static void s_tara() {
  kopf("Tara", "", true, zurueck);
  schrift(wurzel, 14, 70, 452, "Die Mulde muss leer sein.", &kz_26b);
  lv_obj_t *k = kasten(wurzel, 14, 112, 452, 130, F_FLAECHE, 8);
  l_gewicht = schrift(k, 0, 18, 452, gewicht().c_str(), &kz_72b);
  lv_obj_set_style_text_align(l_gewicht, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l_gewicht, lage.waage ? txt("%d", (int)lroundf(lage.gramm)).c_str() : "-");
  lv_obj_t *g = schrift(k, 0, 98, 452, "Gramm", &kz_16, F_MATT);
  lv_obj_set_style_text_align(g, LV_TEXT_ALIGN_CENTER, 0);
  knopf(14, 222, "Noch einmal", false, "{\"do\":\"_tara\"}");
  knopf(244, 222, "Fertig", true, nullptr, zurueck);
}
static void kal_setzen(int g) {
  kal_g = LV_CLAMP(50, g, 5000);
  if (l_kalg) lv_label_set_text(l_kalg, txt("%d g", kal_g).c_str());
}
static void kal_plus(int d) { kal_setzen(kal_g + d); }
static void kal_los(int) {
  kal_laeuft = true;
  std::string j = txt("{\"do\":\"_kal\",\"g\":%d}", kal_g);
  melden(j.c_str());
}
static void s_kal() {
  kopf("Kalibrieren", gewicht_kopf().c_str(), true, zurueck);
  schrift(wurzel, 14, 54, 452, "Leere Mulde auf Tara setzen, dann ein bekanntes Gewicht auflegen und hier einstellen.", &kz_16, F_TINTE, true);
  for (int i = 0; i < 2; i++) {
    lv_obj_t *b = knopf(i ? 388 : 14, 78, "", false, nullptr, kal_plus, i ? 10 : -10, 104, 78);
    lv_obj_t *l = lv_obj_get_child(b, 0);
    lv_obj_set_style_text_font(l, &kz_icons_22, 0);
    lv_label_set_text(l, i ? I_PLUS : I_MINUS);
    lv_obj_add_event_cb(b, [](lv_event_t *e) { kal_plus((int)(intptr_t)lv_event_get_user_data(e)); }, LV_EVENT_LONG_PRESSED_REPEAT, (void *)(intptr_t)(i ? 10 : -10));
  }
  lv_obj_t *k = kasten(wurzel, 100, 104, 280, 78, F_FLAECHE, 8);
  l_kalg = schrift(k, 0, 20, 280, "", &kz_30b);
  lv_obj_set_style_text_align(l_kalg, LV_TEXT_ALIGN_CENTER, 0);
  kal_setzen(kal_g);
  static const int v[4] = { 200, 500, 1000, 2000 };
  for (int i = 0; i < 4; i++) knopf(14 + i * 115, 107, txt("%d g", v[i]).c_str(), false, nullptr, kal_setzen, v[i], 192, 50);
  knopf(14, 222, "Tara", false, "{\"do\":\"_tara\"}");
  knopf(244, 222, "Kalibrieren", true, nullptr, kal_los);
}
static void hell_wahl(int h) {
  lage.hell = h;
  zeichnen();
  melden(txt("{\"do\":\"_hell\",\"w\":%d}", h).c_str());
}
static void s_anzeige() {
  kopf("Anzeige", "", true, zurueck);
  schrift(wurzel, 14, 60, 300, "Helligkeit", &kz_18b);
  static const char *const t[3] = { "Gedimmt", "Mittel", "Hell" };
  for (int i = 0; i < 3; i++) {
    lv_obj_t *k = knopf(14 + i * 153, 146, t[i], false, nullptr, hell_wahl, i + 1, 90, 54);
    if (lage.hell == i + 1) {
      lv_obj_set_style_bg_color(k, C(g_akz.zart), 0);
      lv_obj_set_style_border_width(k, 2, 0);
      lv_obj_set_style_border_color(k, C(AKZENT), 0);
    }
  }
  schrift(wurzel, 14, 168, 300, "Einbau", &kz_18b);
  knopf(14, 452, "Bild auf den Kopf drehen", false, "{\"do\":\"_drehen\"}", nullptr, 0, 198, 54);
  schrift(wurzel, 14, 268, 452, "Nach 10 Minuten ohne Benutzung wird das Display dunkler. Die Akzentfarbe kommt aus PrintDock.", &kz_13, F_MATT, true);
}
static void s_netz() {
  kopf("WLAN", lage.wlan ? "verbunden" : "getrennt", true, zurueck);
  const char *z[3][2] = { { "WLAN", lage.netz }, { "Adresse der Station", lage.ip }, { "PrintDock", lage.adresse } };
  lv_obj_t *k = kasten(wurzel, 14, 58, 452, 126, F_FLAECHE, 8);
  for (int i = 0; i < 3; i++) {
    schrift(k, 14, 12 + i * 38, 160, z[i][0], &kz_16, F_MATT);
    schrift(k, 180, 12 + i * 38, 260, *z[i][1] ? z[i][1] : "-", &kz_15b);
  }
  schrift(wurzel, 14, 196, 452, "Zum Ändern öffnet die Station ein eigenes WLAN. Du trägst dann alles bequem am Handy ein.", &kz_16, F_TINTE, true);
  knopf(14, 222, "Zurück", false, nullptr, zurueck);
  knopf(244, 222, "Neu einrichten", true, "{\"do\":\"_netz\"}");
}
static void s_info() {
  kopf("Info", "", true, zurueck);
  std::string w = lage.waage ? "bereit" : "nicht gefunden", n = lage.nfc ? "bereit" : "nicht gefunden", f = lage.feuchte >= 0 ? txt("%d %% Luftfeuchte", (int)lroundf(lage.feuchte)) : std::string("nicht angeschlossen");
  const char *z[5][2] = { { "Version", lage.fassung }, { "PrintDock", lage.verbunden ? "verbunden" : "getrennt" }, { "Waage", w.c_str() }, { "NFC-Leser", n.c_str() }, { "Feuchtesensor", f.c_str() } };
  lv_obj_t *k = kasten(wurzel, 14, 58, 452, 188, F_FLAECHE, 8);
  for (int i = 0; i < 5; i++) {
    bool schlecht = (i == 1 && !lage.verbunden) || (i == 2 && !lage.waage) || (i == 3 && !lage.nfc);
    schrift(k, 14, 12 + i * 35, 160, z[i][0], &kz_16, F_MATT);
    schrift(k, 180, 12 + i * 35, 260, z[i][1], &kz_15b, schlecht ? F_STOERUNG : F_TINTE);
  }
  knopf(14, 222, "Neu starten", false, "{\"do\":\"_neustart\"}");
  knopf(244, 222, "Zurück", false, nullptr, zurueck);
}
static void s_finger() {
  kasten(wurzel, 0, 0, 480, 320, F_GRUND);
  lv_obj_t *r = kasten(wurzel, 14, 14, 52, 52, AKZENT, 26);
  lv_obj_center(kasten(r, 0, 0, 16, 16, 0xFFFFFF, 8));
  schrift(wurzel, 100, 110, 340, "Tippe auf den Punkt", &kz_30b);
  schrift(wurzel, 100, 156, 330, "Damit weiß das Display, wo du tippst. Steht das Bild auf dem Kopf, kannst du es danach im Menü unter Anzeige drehen.", &kz_16, F_TINTE, true);
}

// ---------------------------------------------------------------- Zeichnen

static void v_printdock() {
  const char *v = sicht["v"] | "";
  if (!strcmp(v, "idle")) v_bereit();
  else if (!strcmp(v, "spool")) v_spule();
  else if (!strcmp(v, "blank")) v_leer();
  else if (!strcmp(v, "pick")) v_waehlen();
  else if (!strcmp(v, "new")) v_neu();
  else if (!strcmp(v, "write")) v_schreiben();
  else if (!strcmp(v, "written")) v_fertig();
  else if (!strcmp(v, "copy")) v_kopie();
  else if (!strcmp(v, "place")) v_einlegen();
  else if (!strcmp(v, "placed")) v_eingelegt();
  else if (!strcmp(v, "error")) v_fehler(sicht["title"] | "", sicht["text"] | "", "{\"do\":\"back\"}");
  else v_notiz();
}
static void zeichnen() {
  l_kopf = l_gewicht = l_rest = b_rest = l_kalg = neu_text = nullptr;
  for (auto &k : neu_k) k.clear();
  lv_obj_clean(wurzel);
  lv_obj_set_style_bg_color(wurzel, C(F_GRUND), 0);
  lv_obj_set_style_bg_opa(wurzel, LV_OPA_COVER, 0);
  switch (seite) {
    case S_START: s_start(); break;
    case S_PRINTDOCK: v_printdock(); break;
    case S_OFFLINE: s_offline(); break;
    case S_CODE: s_code(); break;
    case S_NETZ_OFFEN: s_netz_offen(); break;
    case S_TEXT: s_text(); break;
    case S_MENUE: s_menue(); break;
    case S_TARA: s_tara(); break;
    case S_KAL: s_kal(); break;
    case S_ANZEIGE: s_anzeige(); break;
    case S_NETZ: s_netz(); break;
    case S_INFO: s_info(); break;
    case S_FINGER: s_finger(); break;
  }
}
static bool eigene_seite() { return seite >= S_MENUE; }

static void uhr_cb(lv_timer_t *) {
  if (seite != S_PRINTDOCK || !l_rest) return;
  int r = ((int32_t)(rest_ende - lv_tick_get()) + 999) / 1000;
  if (r <= 0) {
    l_rest = nullptr;
    melden("{\"do\":\"back\"}");
    return;
  }
  lv_label_set_text(l_rest, rest_text(r).c_str());
  lv_obj_set_width(b_rest, 244 * r / rest_ganz);
}

void ob_start(tat_cb_t cb) {
  melden = cb;
  if (g_akz.dunkel == g_akz.akzent) akzent_setzen(F_AKZENT_STANDARD);
  wurzel = lv_screen_active();
  lv_obj_remove_flag(wurzel, LV_OBJ_FLAG_SCROLLABLE);
  lv_timer_create(uhr_cb, 500, nullptr);
  zeichnen();
}
void ob_sicht(JsonDocument &d) {
  uint32_t a = hex(d["accent"] | "", 0);
  static uint32_t alt = 0;
  bool farbe = a && a != alt;
  if (farbe) akzent_setzen(alt = a);
  d.remove("beep");
  std::string j;
  serializeJson(d, j);
  const char *v = d["v"] | "", *vor = sicht["v"] | "";
  bool gleich = j == g_letzte && strcmp(v, "place") != 0, neu = strcmp(v, vor) != 0;
  if (!strcmp(v, "new") && neu) w_material = w_farbe = 0, w_marke = -1;
  sicht = d;
  g_letzte = j;
  if (seite == S_FINGER) { danach = S_PRINTDOCK; return; }
  // Offene Seiten der Station (Menü, Tara …) nur verlassen, wenn wirklich etwas passiert
  if (eigene_seite() && (!strcmp(v, "idle") || !neu) && !farbe) return;
  if (gleich && seite == S_PRINTDOCK && !farbe) return;
  if (!eigene_seite() || strcmp(v, "idle") != 0) seite = S_PRINTDOCK;
  zeichnen();
}
void ob_lage(const Lage &l) {
  bool vorher = lage.verbunden, wlan = lage.wlan, feucht = lroundf(lage.feuchte) != lroundf(l.feuchte), geraet = lage.nfc != l.nfc || lage.waage != l.waage;
  bool gross = fabsf(lage.gramm) >= 1000, jetzt = fabsf(l.gramm) >= 1000;
  lage = l;
  if (vorher && !l.verbunden) {
    g_letzte = "-"; // war schon einmal verbunden
    if (seite == S_FINGER) danach = S_OFFLINE;
    if (!eigene_seite() && seite != S_TEXT && seite != S_NETZ_OFFEN) { seite = S_OFFLINE; return zeichnen(); }
  }
  if (seite == S_FINGER) return;
  if (seite == S_OFFLINE && (wlan != l.wlan || gross != jetzt)) return zeichnen();
  if (seite == S_INFO && (geraet || vorher != l.verbunden || feucht)) return zeichnen();
  if ((feucht || geraet) && seite == S_PRINTDOCK && !strcmp(sicht["v"] | "", "idle")) return zeichnen();
  if (l_gewicht) {
    std::string g = lage.waage ? txt("%d", (int)lroundf(lage.gramm)) : "-";
    if (g != lv_label_get_text(l_gewicht)) lv_label_set_text(l_gewicht, g.c_str());
  }
  const char *v = sicht["v"] | "";
  bool zeigt = seite == S_KAL || (seite == S_PRINTDOCK && (!strcmp(v, "idle") || !strcmp(v, "blank") || !strcmp(v, "new") || !strcmp(v, "copy")));
  if (zeigt && l_kopf) {
    std::string g = gewicht_kopf();
    if (g != lv_label_get_text(l_kopf)) lv_label_set_text(l_kopf, g.c_str());
  }
}
void ob_text(const char *titel, const char *text, bool k) {
  g_titel = titel, g_text = text, g_knopf = k;
  setze(*titel ? S_TEXT : S_START);
}
void ob_code(const char *code) {
  g_code = code;
  setze(S_CODE);
}
void ob_netz(const char *name) {
  g_text = name;
  setze(S_NETZ_OFFEN);
}
void ob_einmessen() { geh(S_FINGER); }
bool ob_misst() { return seite == S_FINGER; }
void ob_seite(const char *n) {
  static const struct { const char *n; Seite s; } t[] = { { "menue", S_MENUE }, { "tara", S_TARA }, { "kal", S_KAL }, { "anzeige", S_ANZEIGE }, { "netz", S_NETZ }, { "info", S_INFO } };
  for (auto &e : t) if (!strcmp(e.n, n)) return geh(e.s);
  geh(seite == S_FINGER ? danach : S_START);
}
void ob_ergebnis(bool ok) {
  if (!kal_laeuft) return;
  kal_laeuft = false;
  if (!ok) { g_titel = "Nicht kalibriert", g_text = "Leere Mulde zuerst auf Tara setzen, dann das Gewicht auflegen und einen Moment warten.", g_knopf = true; return geh(S_TEXT); }
  geh(S_TARA);
}
#endif

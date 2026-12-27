// PrintDock Station – NFC-Leser, Waage und Display für PrintDock.
// Protokoll: docs/protocol.md · Verdrahtung: docs/wiring.md (Touch), docs/wiring-oled.md (OLED)
#include <Arduino.h>
#include <ArduinoJson.h>
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266httpUpdate.h>
#include <ESP8266mDNS.h>
#define httpUpdate ESPhttpUpdate
#else
#include <ESPmDNS.h>
#include <HTTPUpdate.h>
#include <WiFi.h>
#endif
#include <Preferences.h>
#include <WebSocketsClient.h>
#include <WiFiManager.h>

#include "config.h"
#include "env.h"
#include "nfc.h"
#include "scale.h"
#include "ui.h"

static Preferences prefs;
static WebSocketsClient ws;
static TagInfo tag;
static String pdHost, token, deviceId;
static uint16_t pdPort = DEFAULT_PORT;
static bool linked = false;   // gekoppelt und von PrintDock begrüßt
static bool wsUp = false;     // WebSocket offen
static float lastSentG = -1e9;
static bool lastSentStable = false;
static uint32_t lastWeightSent = 0, lastNfcPoll = 0, lastEnv = 0;
static float envH = NAN, envT = NAN;

// ---------------------------------------------------------------- Hilfen

static void send(JsonDocument &doc) {
  if (!wsUp) return;
  String out;
  serializeJson(doc, out);
  ws.sendTXT(out);
}

static void showLines(std::initializer_list<String> l) {
  String a[4];
  uint8_t n = 0;
  for (auto &s : l) if (n < 4) a[n++] = s;
  ui::show(a, n);
}

#if defined(TOUCH_UI)
#define NUR_TEXT if (false)  // das zeigt das Touch-Display auf eigenen Seiten
#else
#define NUR_TEXT
#endif

static uint32_t parseColor(const char *hex) {
  if (!hex || hex[0] != '#' || strlen(hex) < 7) return 0;
  return strtoul(hex + 1, nullptr, 16);
}

/** "http://192.168.1.20:3080/" → Host und Port */
static void parseAddress(String a) {
  a.trim();
  a.replace("http://", "");
  a.replace("https://", "");
  a.replace("ws://", "");
  int slash = a.indexOf('/');
  if (slash >= 0) a = a.substring(0, slash);
  int colon = a.lastIndexOf(':');
  pdPort = DEFAULT_PORT;
  if (colon > 0) {
    pdPort = a.substring(colon + 1).toInt() ?: DEFAULT_PORT;
    a = a.substring(0, colon);
  }
  pdHost = a;
}

/** homeassistant.local per mDNS auflösen – der normale DNS kennt .local nicht */
static String resolveHost(const String &h) {
  if (!h.endsWith(".local")) return h;
#if defined(ESP8266)
  // ESP8266: Dienstsuche liefert die IP des Rechners mit diesem Namen
  String name = h.substring(0, h.length() - 6);
  int n = MDNS.queryService("http", "tcp");
  for (int i = 0; i < n; i++) {
    if (MDNS.hostname(i).equalsIgnoreCase(name) || MDNS.hostname(i).equalsIgnoreCase(h)) return MDNS.IP(i).toString();
  }
  IPAddress ip;
  return WiFi.hostByName(h.c_str(), ip) ? ip.toString() : h;
#else
  IPAddress ip = MDNS.queryHost(h.substring(0, h.length() - 6), 2000);
  return ip == IPAddress() ? h : ip.toString();
#endif
}

// ---------------------------------------------------------------- Meldungen an PrintDock

static void sendHello() {
  JsonDocument d;
  d["t"] = "hello";
  d["id"] = deviceId;
  d["name"] = "PrintDock Station " + deviceId.substring(deviceId.length() - 5);
  d["fw"] = FW_VERSION;
  d["hw"] = BOARD_NAME;
  JsonObject caps = d["caps"].to<JsonObject>();
  caps["nfc"] = nfc::ok();
  caps["scale"] = scale::ok();
  caps["display"] = true;
#if defined(TOUCH_UI)
  caps["touch"] = true;  // PrintDock schickt Ansichten (view) statt Textzeilen (show)
  caps["led"] = false;
#else
  caps["led"] = true;
#endif
  caps["humidity"] = env::ok();
  if (token.length()) d["token"] = token;
  send(d);
}

static void sendTag() {
  JsonDocument d;
  d["t"] = "tag";
  d["uid"] = tag.uidHex;
  d["kind"] = tag.kind;
  String pages;
  if (tag.kind == "ntag" && nfc::readPages(tag, pages)) d["pages"] = pages;
  send(d);
}

static void sendWeight(bool force = false) {
  if (!scale::ok()) return;
  float g = scale::grams();
  bool st = scale::stable();
  bool changed = fabsf(g - lastSentG) >= 1.0f || st != lastSentStable;
  if (!force && !(changed && millis() - lastWeightSent > 300) && millis() - lastWeightSent < WEIGHT_HEARTBEAT_MS) return;
  JsonDocument d;
  d["t"] = "weight";
  d["g"] = roundf(g * 10) / 10;
  d["stable"] = st;
  send(d);
  lastSentG = g;
  lastSentStable = st;
  lastWeightSent = millis();
}

static void sendEnv() {
  if (isnan(envH)) return;
  JsonDocument d;
  d["t"] = "env";
  d["h"] = roundf(envH * 10) / 10;
  if (!isnan(envT)) d["temp"] = roundf(envT * 10) / 10;
  d["sensor"] = env::sensor();
  send(d);
}

static void sendButton(const char *press) {
  JsonDocument d;
  d["t"] = "button";
  d["press"] = press;
  send(d);
}

// ---------------------------------------------------------------- Befehle von PrintDock

static void onMessage(const char *payload, size_t len) {
  JsonDocument m;
  if (deserializeJson(m, payload, len)) return;
  const char *t = m["t"] | "";

  if (!strcmp(t, "pair")) {
    String code = m["code"] | "";
#if defined(TOUCH_UI)
    ui::code(code);
#else
    showLines({"Koppeln", "Code " + code, "in PrintDock", "bestätigen"});
    ui::setColor(0x3B82F6);
#endif
#if defined(TOUCH_UI)
  } else if (!strcmp(t, "view")) {
    ui::sicht(payload);
    const char *b = m["beep"] | "";
    if (*b) ui::beep(b);
#endif
  } else if (!strcmp(t, "welcome")) {
    String tk = m["token"] | "";
    if (tk.length() && tk != token) {
      token = tk;
      prefs.putString("token", token);
    }
    linked = true;
    if (tag.present) sendTag();
    sendWeight(true);
    sendEnv();
  } else if (!strcmp(t, "forget") || !strcmp(t, "pair_rejected")) {
    token = "";
    prefs.remove("token");
    linked = false;
    showLines({"Nicht gekoppelt", "in PrintDock", "neu koppeln"});
  } else if (!strcmp(t, "show")) {
    String a[4];
    uint8_t n = 0;
    for (JsonVariant v : m["lines"].as<JsonArray>()) if (n < 4) a[n++] = v.as<String>();
    ui::show(a, n);
    ui::setColor(parseColor(m["color"] | ""));
    const char *b = m["beep"] | "";
    if (*b) ui::beep(b);
  } else if (!strcmp(t, "write")) {
    JsonDocument r;
    r["t"] = "written";
    r["job"] = m["job"];
    String err;
    String uid = m["uid"] | "";
    if (!tag.present || uid != tag.uidHex) err = "tag removed";
    else nfc::writePages(tag, m["start"] | 4, m["data"] | "", err);
    r["ok"] = err.length() == 0;
    r["uid"] = tag.uidHex;
    if (err.length()) r["error"] = err;
    else {
      String pages;
      if (nfc::readPages(tag, pages)) r["pages"] = pages;  // zur Kontrolle neu lesen
    }
    send(r);
  } else if (!strcmp(t, "tare")) {
    scale::tare();
    NUR_TEXT showLines({"Tara", "Waage auf 0"});
    sendWeight(true);
  } else if (!strcmp(t, "calibrate")) {
    float g = m["grams"] | 0.0f;
    bool ok = scale::calibrate(g);
    JsonDocument r;
    r["t"] = "calibrated";
    r["ok"] = ok;
    r["grams"] = g;
    send(r);
    NUR_TEXT if (!ok) showLines({"Kalibrieren", "fehlgeschlagen", "Gewicht aufgelegt?"});
  } else if (!strcmp(t, "blink")) {
    ui::blink();
  } else if (!strcmp(t, "ota")) {
    // Firmware-Update von einer Adresse (z. B. PrintDock oder GitHub-Release)
    String url = m["url"] | "";
    if (url.startsWith("http://")) {
#if defined(TOUCH_UI)
      ui::hinweis("Update wird geladen", "Bitte nicht ausschalten. Die Station startet danach neu.");
#else
      showLines({"Update", "wird geladen …"});
#endif
      ui::loop();
      WiFiClient c;
      httpUpdate.rebootOnUpdate(true);
      t_httpUpdate_return r = httpUpdate.update(c, url);
      if (r != HTTP_UPDATE_OK) showLines({"Update", "fehlgeschlagen", httpUpdate.getLastErrorString().substring(0, 20)});
    }
  } else if (!strcmp(t, "reboot")) {
    ESP.restart();
  }
}

static void onWs(WStype_t type, uint8_t *payload, size_t len) {
  switch (type) {
    case WStype_CONNECTED:
      wsUp = true;
      sendHello();
      break;
    case WStype_DISCONNECTED:
      NUR_TEXT if (wsUp) showLines({"PrintDock", "nicht erreichbar", pdHost + ":" + String(pdPort)});
      wsUp = false;
      linked = false;
      break;
    case WStype_TEXT:
      onMessage((const char *)payload, len);
      break;
    default:
      break;
  }
}

// ---------------------------------------------------------------- Einrichtung

static void setupWifi(bool forcePortal) {
  WiFiManager wm;
  String saved = prefs.getString("address", "");
  WiFiManagerParameter addr("pd", "PrintDock-Adresse (z. B. 192.168.1.20:3080)", saved.c_str(), 80);
  wm.addParameter(&addr);
  wm.setTitle("PrintDock Station");
  wm.setConfigPortalTimeout(300);
  wm.setSaveParamsCallback([&]() { prefs.putString("address", addr.getValue()); });
#if defined(TOUCH_UI)
  wm.setAPCallback([](WiFiManager *) { ui::netz(AP_NAME); });
#else
  wm.setAPCallback([](WiFiManager *) { showLines({"Einrichten", "WLAN verbinden:", AP_NAME, "192.168.4.1"}); ui::loop(); });
#endif
  bool ok = forcePortal ? wm.startConfigPortal(AP_NAME) : wm.autoConnect(AP_NAME);
  if (strlen(addr.getValue())) prefs.putString("address", addr.getValue());
  if (!ok) ESP.restart();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  ui::begin();
  prefs.begin("pd", false);
  char idBuf[13];
#if defined(ESP8266)
  uint8_t m6[6];
  WiFi.macAddress(m6);  // ab Werk eindeutig
  snprintf(idBuf, sizeof(idBuf), "%02X%02X%02X%02X%02X%02X", m6[0], m6[1], m6[2], m6[3], m6[4], m6[5]);
#else
  uint64_t mac = ESP.getEfuseMac();  // ab Werk eindeutig
  snprintf(idBuf, sizeof(idBuf), "%02X%02X%02X%02X%02X%02X", uint8_t(mac), uint8_t(mac >> 8), uint8_t(mac >> 16), uint8_t(mac >> 24), uint8_t(mac >> 32), uint8_t(mac >> 40));
#endif
  deviceId = idBuf;

  // Taste beim Einschalten 5 s halten → WLAN und Adresse neu einrichten, Kopplung vergessen
  bool reset = false;
#if defined(ESP8266)
  // D3/GPIO0 darf beim Einschalten nicht gedrückt sein (sonst Flash-Modus) – darum hier 3 s Zeit zum Drücken
  showLines({"PrintDock Station", "Zurücksetzen:", "jetzt Taste halten"});
  ui::loop();
  for (uint32_t w = millis(); millis() - w < 3000 && digitalRead(PIN_BUTTON) == HIGH;) delay(20);
#endif
  if (digitalRead(PIN_BUTTON) == LOW) {
    showLines({"Taste halten …", "zum Zurücksetzen"});
    ui::loop();
    uint32_t t0 = millis();
    while (digitalRead(PIN_BUTTON) == LOW && millis() - t0 < 5000) delay(20);
    reset = millis() - t0 >= 5000;
    if (reset) {
      prefs.remove("token");
      WiFiManager().resetSettings();
    }
  }

  env::begin();
  if (!nfc::begin()) {
    if (env::ok()) showLines({"Feuchtesensor", env::sensor(), "(ohne NFC-Leser)"});
#if defined(PN532_I2C)
    else showLines({"NFC-Leser", "nicht gefunden", "I2C-Modus prüfen"});
#else
    else showLines({"NFC-Leser", "nicht gefunden", "SPI-Modus prüfen"});
#endif
  }
  scale::begin();
  ui::loop();
  delay(nfc::ok() ? 300 : 1500);

#if defined(TOUCH_UI)
  if (prefs.getBool("portal", false)) {  // im Menü „WLAN neu einrichten“ gewählt
    prefs.remove("portal");
    reset = true;
  }
  ui::start("verbindet sich mit dem WLAN");
#endif
  setupWifi(reset || prefs.getString("address", "").isEmpty());
#if defined(ESP8266)
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#else
  WiFi.setSleep(false);
#endif
  MDNS.begin(("printdock-station-" + deviceId.substring(6)).c_str());
  parseAddress(prefs.getString("address", ""));
  token = prefs.getString("token", "");
#if defined(TOUCH_UI)
  ui::adresse(pdHost + ":" + String(pdPort));
  ui::start("sucht PrintDock unter " + pdHost + ":" + String(pdPort));
#else
  showLines({"Verbinde …", pdHost + ":" + String(pdPort)});
#endif

  ws.begin(resolveHost(pdHost), pdPort, WS_PATH);
  ws.onEvent(onWs);
  ws.setReconnectInterval(4000);
  ws.enableHeartbeat(15000, 4000, 2);
}

// ---------------------------------------------------------------- Hauptschleife

static void handleButton() {
  static bool down = false, longSent = false;
  static uint32_t since = 0;
  bool pressed = digitalRead(PIN_BUTTON) == LOW;
  if (pressed && !down) {
    down = true;
    longSent = false;
    since = millis();
  } else if (pressed && down && !longSent && millis() - since > 1500) {
    longSent = true;
    scale::tare();  // lang drücken = Tara (auch ohne Verbindung)
    NUR_TEXT showLines({"Tara", "Waage auf 0"});
    ui::beep("ok");
    sendButton("long");
    sendWeight(true);
  } else if (!pressed && down) {
    down = false;
    if (!longSent && millis() - since > 40) sendButton("short");
  }
}

/** Leser ausgefallen, wieder da oder neu eingerichtet: anzeigen und PrintDock Bescheid geben */
static void handleNfcChange() {
  int8_t c = nfc::takeChange();
  if (!c) return;
  if (c == -1) {
    showLines({"NFC-Leser", "antwortet nicht", "Kabel prüfen"});
    ui::beep("warn");
  } else if (!linked) {
    NUR_TEXT showLines({"NFC-Leser", c == 2 ? "neu gestartet" : "bereit"});
  }
  if (!linked) return;
  JsonDocument d;
  d["t"] = "log";
  d["msg"] = c == -1 ? "NFC-Leser antwortet nicht – Kabel prüfen" : c == 2 ? "NFC-Leser hing und wurde neu gestartet" : "NFC-Leser wieder bereit";
  send(d);
  // Wieder da: Fähigkeiten neu melden – PrintDock übernimmt caps.nfc und zeigt wieder die Startanzeige.
  // Bei Ausfall nicht, sonst überschreibt die Startanzeige den Hinweis „Kabel prüfen“.
  if (c == 1) sendHello();
}

#if defined(TOUCH_UI)
/** Knöpfe vom Display: mit „_“ davor macht sie die Station selbst, den Rest entscheidet PrintDock */
static void handleTouch() {
  String j;
  while (ui::tat(j)) {
    JsonDocument d;
    if (deserializeJson(d, j)) continue;
    const char *was = d["do"] | "";
    ui::beep("ok");
    if (!strcmp(was, "_tara")) {
      scale::tare();
      sendWeight(true);
    } else if (!strcmp(was, "_kal")) {
      ui::kalibriert(scale::calibrate(d["g"] | 0.0f));
      sendWeight(true);
    } else if (!strcmp(was, "_netz")) {
      prefs.putBool("portal", true);
      ESP.restart();
    } else if (!strcmp(was, "_neustart")) {
      ESP.restart();
    } else {
      d["t"] = "act";
      send(d);
    }
  }
}
#endif

void loop() {
#if defined(ESP8266)
  MDNS.update();
#endif
  ws.loop();
  handleButton();
#if defined(TOUCH_UI)
  handleTouch();
#endif

  if (millis() - lastNfcPoll > NFC_POLL_MS) {
    lastNfcPoll = millis();
    bool tagChanged = nfc::poll(tag);
    handleNfcChange();
    if (tagChanged) {
      if (tag.present) {
        ui::beep("ok");
        NUR_TEXT showLines({"Tag erkannt", tag.uidHex});
        if (linked) sendTag();
      } else if (linked) {
        JsonDocument d;
        d["t"] = "tag_gone";
        send(d);
      }
    }
  }

  if (scale::update()) {
    ui::setWeight(true, scale::grams(), scale::stable());
    if (linked) sendWeight();
  }

  // Feuchtesensor: alle 30 s messen und melden
  if (env::ok() && (millis() - lastEnv > 30000 || lastEnv == 0)) {
    lastEnv = millis();
    float h, t;
    if (env::read(h, t)) {
      envH = h;
      envT = t;
      ui::setEnv(true, h);
      if (linked) sendEnv();
    }
  }

  ui::setStatus(WiFi.status() == WL_CONNECTED, linked);
  ui::loop();
}

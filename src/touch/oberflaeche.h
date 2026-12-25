// Oberfläche des Touch-Displays (480 × 320, quer). Kennt weder Arduino noch WLAN, läuft darum auch im Simulator (sim/).
#pragma once
#include <ArduinoJson.h>

struct Lage {
  bool wlan = false;        // im Heimnetz
  bool verbunden = false;   // mit PrintDock gekoppelt und verbunden
  bool waage = false, ruhig = false;
  bool nfc = true;
  float gramm = 0;
  float feuchte = -1;       // Prozent, -1 = kein Sensor
  char adresse[72] = "";    // PrintDock
  char netz[36] = "", ip[20] = "", fassung[16] = "";
  int hell = 3;             // Helligkeit 1..3
};

/** Meldet einen Knopf: do = Aktion für PrintDock, mit _ davor = macht die Station selbst (_tara, _kal, _netz, _hell, _drehen, _finger, _neustart) */
typedef void (*tat_cb_t)(const char *json);

void ob_start(tat_cb_t cb);
void ob_sicht(JsonDocument &d);     // Ansicht von PrintDock ({ v: … })
void ob_lage(const Lage &l);        // Verbindung und Gewicht
void ob_text(const char *titel, const char *text, bool knopf); // Meldung der Station selbst
void ob_code(const char *code);     // Kopplungscode
void ob_netz(const char *name);     // eigenes WLAN zum Einrichten ist offen
void ob_einmessen();                // Punkt zum Antippen (40, 40 vom Rand der Fläche)
void ob_seite(const char *name);    // lokale Seite: menue, tara, kal, anzeige, netz, info
void ob_ergebnis(bool ok);          // Kalibrieren fertig
bool ob_misst();                    // Seite zum Einmessen ist offen

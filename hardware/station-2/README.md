# PrintDock Station 2 – Übergabe

Stand 25.12.2026. Gehäuse und Bildschirm-Entwürfe sind fertig, **die Firmware für das neue Display gibt es noch nicht**. Alles liegt auf dem Branch `station-2`, `main` ist unverändert.

![Gehäuse](ansicht.png)

## Worum es geht

Nachfolger der Station 1: Tischgehäuse mit 4"-Touchdisplay, Mulde für stehende 1-kg-Spulen und NFC-Turm. Eigener Entwurf nach dem Grundprinzip der SpoolmanScale, ohne deren Druckdateien (deren Lizenz erlaubt Abwandlungen nur auf MakerWorld). Die alte Station mit OLED soll weiter unterstützt werden.

## Was wo liegt

| Pfad | Inhalt |
|---|---|
| `druck/*.stl` | Die fünf Druckteile, druckfertig ausgerichtet |
| `druck/station-2-plate-*.3mf` | Dieselben Teile auf zwei Platten (256 × 256 mm) |
| `cad/station-2.step` | Ganzes Modell für CAD-Programme |
| `cad/projekt/` | Quelldateien des Modells, dazu Bauanleitung mit Einkaufsliste (`build_it.tab.txt`) und Belastungstest |
| `ui/*.dc.html` | 13 Bildschirme, 480 × 320 (Quelltext, zum Ansehen die Arbeitsfläche unten öffnen) |

Bearbeitbare Originale (privat, nur für den Eigentümer sichtbar):
- Gehäuse: https://claude.ai/artifact/EpTSa3zx8ALEhwgLukqiL5
- Touch-Oberfläche: https://claude.ai/artifact/GciMEP8zRFZC9yCukpybAw

## Hardware

- Display-Board **ES3C40P** (Hosyond/LCDWIKI, ESP32-S3, 4", 320 × 480, ST7796S, kapazitiver Touch FT6336U). Es ersetzt ESP32, OLED, Taster und Summer.
- PN532 (rotes V3-Modul), Schalter auf **SPI**: 1 = OFF, 2 = ON
- HX711 mit Wägezelle 5 kg

| Modul | Signal | Pin am ES3C40P | Buchse |
|---|---|---|---|
| PN532 | SCK / MISO / MOSI / SS | IO14 / IO21 / IO3 / IO2 | IO |
| HX711 | DT / SCK | IO44 (RXD) / IO43 (TXD) | UART |
| beide | VCC, GND | **3.3V**, GND | I2C |

**Den HX711 nicht an die 5 V der UART-Buchse anschließen**, sonst liegen 5 V an einem 3,3-V-Pin des ESP32.

Die Belegung ist geplant, aber an der Hardware **noch nicht getestet**. Beim Programmieren beachten:
- Touch und Audio teilen sich den I²C-Bus (IO16 = SDA, IO15 = SCL). Deshalb läuft der PN532 über SPI.
- IO43 ist TX0. Beim Start gibt der ESP32 dort Text aus, der HX711 bekommt also Impulse auf SCK. Serielle Ausgabe auf USB legen und den HX711 danach neu starten.
- IO3 ist ein Strapping-Pin des ESP32-S3. Prüfen, dass der PN532 den Start nicht stört.
- Pins für LCD, Touch, SD und Audio stehen in den Unterlagen: https://www.lcdwiki.com/res/ES3C40P/ES3C40P_Specification_V1.0.pdf

## Gehäuse

- 131 × 207 mm, Display 27,5° geneigt, etwa 334 g PETG, laut Prüfung ohne Stützen
- Einschmelzgewinde: 11 × M3 × 4 mm, 4 × M2 × 4 mm (Display)
- USB-C kommt hinten heraus, über ein ultraflaches Datenkabel mit Winkelstecker (nach oben/unten abgewinkelt)
- Belastungstest gerechnet, nicht gemessen: 5 kg Dauerlast, Faktor 2,4, 0,96 mm Durchbiegung

**Noch am echten Teil zu prüfen:** Zuerst nur die Front drucken und das Display einlegen. Neben dem linken Displayrand sind etwa 0,7 mm Luft, die Lage des Glases stammt aus Fotos. Die NFC-Reichweite über etwa 12 mm und die Maße des Flachkabels sind ebenfalls offen.

## Oberfläche

Der Ablauf ist seit dem 25.12.2026 vorerst freigegeben.

- **Alltag:** Bereit, Spule erkannt, Jetzt einlegen, Ohne Verbindung
- **Neue Spule:** Leerer Tag, Spule wählen, Neue Spule, Tag schreiben, Tag beschrieben
- **Einrichten:** Koppeln, Menü, Tara, Kalibrieren

Noch nicht gezeichnet: Unterseiten für WLAN, Anzeige und Ton, Update sowie die Adresseingabe. In der Vorschau ersetzt ein Tipp aufs Spulenbild das Auflegen. Alle Werte sind Beispiele.

Farben, Schriften und Aufbau wie [printdock-screen](https://github.com/Codegulasch/printdock-screen), dort sind auch passende LVGL-Schriften.

## Umfang

- **Version 1:** wiegen, Tag lesen und schreiben (OpenSpool), Spule anzeigen, neue Spule anlegen oder kopieren, Tara, Kalibrieren
- **Version 2:** AMS-Ansicht, Lagerort, Trockendatum
- **Nicht geplant:** Etikettendruck per Bluetooth, Akku, andere Filament-Server

## Nächste Schritte

1. **PlatformIO:** neues Build-Ziel für den ESP32-S3. `nfc`, `scale`, WLAN, Kopplung und Update aus `src/` weiterverwenden, die Anzeige (`ui`) je Board trennen.
2. **Hardwaretest auf dem Tisch:** Display, Touch, PN532, HX711, bevor die Oberfläche entsteht.
3. **Protokoll erweitern** (`docs/protocol.md`, in PrintDock `lib/stations.js`). Heute schickt PrintDock nur bis zu vier Textzeilen (`show`). Nötig sind:
   - Spulendaten: Nummer, Material, Farbe, Hersteller, Restmenge, Leergewicht
   - Aktionen vom Touch: anlegen, kopieren, zuordnen, Tag schreiben, Einlegen starten oder abbrechen
   - Liste der Spulen ohne Tag
   - eine Kennung in `hello.caps`, damit alte Stationen weiter `show` bekommen
4. **Oberfläche** umsetzen, danach die fehlenden Unterseiten.
5. `scripts/station-sim.js` in PrintDock mitziehen, damit sich alles ohne Hardware testen lässt.

## Offene Entscheidungen

- Bekommt die öffentliche Version das Kunststoffzeugs-Design oder ein neutrales PrintDock-Design? Bis dahin liegt die Logo-Datei nicht in diesem Ordner. In den Bildschirmen fehlt sie deshalb außerhalb der Arbeitsfläche.
- Passt das Flachbandkabel vom Tablet-Halter?

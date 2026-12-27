# Verdrahtung und Stückliste

Für die PrintDock Station mit **Touch-Display ES3C40P** (4 Zoll, ESP32-S3). Das Modul bringt Rechner, Display, Touch und USB-C mit, dazu kommen nur NFC-Leser und Waage. Gehäuse und Zusammenbau: [hardware/station-2](../hardware/station-2/README.md).

> Du hast eine Station mit kleinem OLED und ESP32 oder D1 Mini? Deren Pläne stehen in [wiring-oled.md](wiring-oled.md).

## Plan

![Verdrahtung: ES3C40P mit PN532 und HX711](img/wiring-touch.svg)

Das Display ist von **hinten** gezeichnet, USB-C links. Lage der Buchsen und Pinfolge folgen [Schaltplan und Datenblatt des Herstellers](https://www.lcdwiki.com/4.0inch_ESP32-S3_Display). Es gilt trotzdem immer der Aufdruck auf deiner Platine, nicht die Kabelfarbe.

## Anschlüsse

| Modul | Pin am Modul | ES3C40P |
|---|---|---|
| **PN532** (I²C) | SDA | I2C-Stecker, IO16 (SDA) |
| | SCL | I2C-Stecker, IO15 (SCL) |
| | VCC / GND | I2C-Stecker, 3.3V / GND |
| **HX711** | DT / DOUT | IO-Stecker, IO21 |
| | SCK | IO-Stecker, IO14 |
| | VCC / GND | 3.3V / GND, vom I2C-Stecker abgezweigt |
| **Feuchtesensor** (optional) | SDA / SCL | parallel zum PN532 |
| | VCC / GND | 3.3V / GND, vom I2C-Stecker abgezweigt |
| **Passiver Summer** (optional) | + / − | IO-Stecker, IO2 / GND vom I2C-Stecker |

> [!WARNING]
> **Nicht den UART-Stecker nehmen.** Er hat dieselbe Buchse wie I2C, führt aber **5 V** dort, wo am I2C-Stecker 3,3 V liegen. Mit 5 V versorgt legt der HX711 auch 5 V auf IO21, das verträgt der ESP32-S3 nicht.

- **I2C- und IO-Stecker** sind 4-polig mit 1,25 mm Raster. Der IO-Stecker sitzt neben I2C und trägt keinen Namen, nur die Pins IO21, IO14, IO3 und IO2. Er führt **keinen Strom**, darum holt sich der HX711 3,3 V und GND vom I2C-Stecker.
- **Lötstellen:** 3,3 V und GND teilen sich je auf PN532 und HX711 auf. Mit Schrumpfschlauch isolieren.
- **Feuchtesensor:** SHT31, SHT40 oder HTU21D. AHT10 und AHT20 gehen hier nicht, sie haben dieselbe Adresse wie der Touch (0x38).
- **Strom** kommt über USB-C.

### PN532 auf I²C stellen

Auf dem roten PN532-Modul (Elechouse V3 und Nachbauten) sitzen zwei kleine Schalter: **1 auf ON, 2 auf OFF**. Angeschlossen wird an der 4er-Stiftleiste (GND, VCC, SDA, SCL), nicht an der 8er-Leiste. Der Leser fragt die Schalter nur beim Einschalten ab, nach dem Umstellen also kurz den Strom trennen.

### Wägezelle an den HX711

| Ader | HX711 |
|---|---|
| rot | E+ |
| schwarz | E− |
| weiß | A− |
| grün | A+ |

B− und B+ bleiben frei. Zeigt die Waage negative Werte, A+ und A− tauschen. Die Wägezelle wird auf der Kabelseite fest verschraubt, das andere Ende mit der Mulde muss frei schweben.

## Stückliste

| Teil | Hinweis | ca. Preis |
|---|---|---|
| Touch-Display ES3C40P | 4 Zoll, ESP32-S3, von LCDWIKI. Die Variante ES3N40P hat keinen Touch und geht nicht | je nach Händler |
| PN532-NFC-Modul (rot, „V3“) | liest/schreibt NTAG213/215/216, liest MIFARE Classic | 4–8 € |
| HX711 + Wägezelle 5 kg | Balken-Wägezelle (Aluminium), 80 × 12,7 × 12,7 mm | 4–7 € |
| 2 Kabel 1,25 mm, 4-polig | für I2C und IO. Eines liegt dem Display laut Hersteller bei | – |
| USB-C-Kabel mit Daten, 5-V-Netzteil ab 1 A | fürs Gehäuse ein flaches Kabel mit Winkelstecker | – |
| Passiver Summer | optional | <1 € |
| Feuchtesensor SHT31, SHT40 oder HTU21D (I²C-Modul) | optional | 2–6 € |
| NTAG215-Sticker (25 mm) | für eigene Spulen; NTAG213 reicht für „Nur Link“ / „Anycubic ACE“ | 0,20–0,40 €/Stk |

Schrauben, Einsätze und Werkzeug fürs Gehäuse stehen in der [Bauanleitung](../hardware/station-2/README.md#einkaufsliste).

## Erster Start

1. **Flashen:** `printdock-station-es3c40p-<version>.factory.bin` in Chrome oder Edge über https://web.esphome.io aufspielen (*Connect* → Port wählen → *Install*). Oder mit esptool: `esptool.py write_flash 0x0 printdock-station-es3c40p-<version>.factory.bin`.
2. **Touch einmessen:** Das Display bittet dich, auf einen Punkt zu tippen. Steht das Bild auf dem Kopf: *Menü* → *Anzeige* → *Bild auf den Kopf drehen*.
3. **WLAN:** Den Code am Display mit dem Handy scannen und WLAN und PrintDock-Adresse eintragen. Ausführlich: [WLAN einrichten](#wlan-einrichten-schritt-für-schritt).
4. **Koppeln:** Das Display zeigt einen sechsstelligen Code. In PrintDock unter *Einstellungen → PrintDock Station* denselben Code bestätigen.
5. **Waage:** Bei leerer Mulde *Menü* → *Tara*. Dann *Menü* → *Kalibrieren*, ein bekanntes Gewicht auflegen und einstellen.

**WLAN oder Adresse ändern:** *Menü* → *WLAN* → *Neu einrichten*. **Kopplung lösen:** die Station in PrintDock entfernen, sie zeigt dann einen neuen Code. Die BOOT-Taste beim Einschalten zu halten setzt hier nichts zurück, damit startet das Modul im Flash-Modus.

## WLAN einrichten (Schritt für Schritt)

Beim ersten Start – oder wenn die Station ihr Heim-WLAN nicht findet – öffnet sie ein eigenes WLAN. Das Touch-Display zeigt dann einen Code: mit der Handykamera scannen, und das Handy verbindet sich. Schritt 1 entfällt damit. Die Varianten mit OLED zeigen *WLAN verbinden: PrintDock-Station · 192.168.4.1*.

1. Mit Handy oder Laptop das WLAN **PrintDock-Station** wählen (offen, kein Passwort).
2. Meist öffnet sich die Einrichtungsseite von selbst („Im Netzwerk anmelden“). Falls nicht: im Browser **http://192.168.4.1** aufrufen. Am Handy dafür mobile Daten kurz ausschalten, sonst sucht der Browser im Internet.
3. Auf der Seite **„Configure WiFi“** tippen.
4. Heim-WLAN aus der Liste wählen (nur 2,4 GHz – 5-GHz-Netze sieht die Station nicht) und das **WLAN-Passwort** eintragen.
5. Darunter ins Feld **„PrintDock-Adresse“** die Adresse von PrintDock eintragen, z. B. `192.168.1.20:3080`. Beim Home-Assistant-Add-on ist das die IP von Home Assistant mit Port 3080. Die passende Adresse zum Kopieren steht in PrintDock unter *Einstellungen → PrintDock Station → Station einrichten*.
6. **„Save“** tippen. Die Station verbindet sich mit dem Heim-WLAN, das Einrichtungs-WLAN verschwindet, und das Display zeigt danach den Kopplungscode.

Klappt es nicht:
- **Das WLAN „PrintDock-Station“ taucht wieder auf:** WLAN-Passwort falsch oder 5-GHz-Netz gewählt – Schritte wiederholen.
- **Display zeigt „PrintDock ist nicht erreichbar“:** Adresse oder Port falsch. Im Menü unter *WLAN* → *Neu einrichten* die Adresse neu eintragen (mit OLED: [zurücksetzen](wiring-oled.md#taster)).
- Die Einrichtungsseite schließt sich nach 5 Minuten ohne Eingabe; die Station startet dann neu und öffnet das WLAN wieder.

## Flashen klappt nicht?

- **Kein Port sichtbar (ES3C40P):** BOOT gedrückt halten, kurz RESET tippen, BOOT loslassen. Das Modul meldet sich direkt über USB, ein Treiber ist ab Windows 10 nicht nötig. Danach RESET tippen, damit die Station startet.
- **Kein Port bei ESP32 und D1 Mini:** Treiber für den USB-Chip installieren: CH340 (Vendor 0x1A86) bzw. CP210x.
- **Falsches Board:** Meldet das Werkzeug einen anderen Chip, etwa „Chip is ESP8266“, passt die Datei nicht. `es3c40p` ist für das Touch-Display, `d1_mini` für den ESP8266.
- **„Flash ID: 0“ / „Failed to communicate with the flash chip“**: Der Flash-Speicher antwortet nicht. Dann wird nichts geschrieben, auch wenn der Fortschritt bis 100 % läuft. Meist liegt es am USB-Kabel (nur Ladekabel), zu wenig Strom (USB-Hub) oder an angeschlossenen Modulen – alles abstecken, direkt am Rechner mit einem anderen Kabel probieren. Bleibt es bei 0, ist das Board defekt.

## NFC-Leser reagiert nicht?

- **Kein „Tag erkannt“ beim Auflegen:** Der Leser sieht den Tag nicht. Karte direkt flach auf das Modul legen (Reichweite nur 2–4 cm).
- **„NFC-Leser fehlt“ oder „nicht gefunden“:** Schalter am PN532 prüfen (1 ON, 2 OFF), danach die Station **ganz stromlos** machen. Dann die Verdrahtung prüfen: SDA an IO16, SCL an IO15, nicht vertauscht.
- **Der Touch reagiert auch nicht:** Touch und PN532 teilen sich den I²C-Bus. Zum Test den I2C-Stecker abziehen. Geht der Touch dann, liegt es am Leser oder an seinen Kabeln.
- **Geht nur ab und zu:** fast immer ein Wackelkontakt oder zu lange Kabel (über 15–20 cm). Die Station prüft alle 3 Sekunden, ob der Leser antwortet, richtet ihn bei einem Hänger selbst neu ein und meldet „NFC-Leser antwortet nicht“, wenn er ganz weg ist.

Station mit OLED: andere Schalterstellung am ESP32, siehe [wiring-oled.md](wiring-oled.md#nfc-leser-reagiert-nicht).

## Nur als Feuchtemesser

Ohne PN532 und HX711 wird die Station zum **PrintDock Sensor**, einem Funk-Feuchtemesser, etwa für eine Trockenbox ohne eigene Anzeige oder ein AMS/ACE ohne Messung. Dafür reicht ein ESP32 oder D1 Mini mit Feuchtesensor (SHT31, SHT40, AHT20 oder HTU21D), ein OLED ist optional:

| Feuchtesensor | ESP32 / D1 Mini ESP32 | D1 Mini ESP8266 |
|---|---|---|
| SDA | 21 | D2 |
| SCL | 22 | D1 |
| VCC / GND | 3V3 / GND | 3V3 / GND |

In PrintDock erscheint er unter *Einstellungen → Drucker & Filament → Feuchte & Trocknen* zum Koppeln und wird dort einer Messstelle zugeordnet. Der Sensor sollte in der Box sitzen, das Board kann außen bleiben (vier Adern, bis etwa 1 m).

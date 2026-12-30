*[English](README.md) · Deutsch*

**[So arbeiten PrintDock, Screen und Station zusammen, mit Demo zum Durchtippen](https://codegulasch.github.io/printdock/)**

# PrintDock Station

Ein **4-Zoll-Touch-Display** mit **NFC-Leser** und **Waage** für [PrintDock](https://github.com/Codegulasch/printdock). Spule auflegen – PrintDock erkennt sie, bucht die Restmenge nach Gewicht und ordnet sie auf Knopfdruck dem Fach zu, in das du sie danach einlegst. Bei Bambu-AMS trägt PrintDock Material und Farbe gleich am Fach ein.

![PrintDock Station in Bewegung](docs/img/live.gif)

<sub>Die Touch-Oberfläche (ES3C40P), aufgenommen im Simulator. Die älteren Varianten mit kleinem OLED werden weiter unterstützt und zeigen dieselben Schritte als Text.</sub>

> [!IMPORTANT]
> **Öffentliche Beta.** Die Firmware läuft, die Station ist aber noch in der öffentlichen Beta. Für das Touch-Display gibt es jetzt ein [Gehäuse mit Waagen-Aufbau zum Drucken](hardware/station-2/README.md), bisher ist aber **nur die Front gedruckt**. Verdrahtung mit Plan: [docs/wiring.md](docs/wiring.md).
>
> Rückmeldungen, Fehler und Ideen sind sehr willkommen:
> - zur Station: https://github.com/Codegulasch/printdock-station/issues
> - zu PrintDock selbst: https://github.com/Codegulasch/printdock/issues

## Zusammen am besten

PrintDock, PrintDock Screen und PrintDock Station sind **aufeinander abgestimmt**: gleiche Oberfläche, gleiche Farben, ein gemeinsamer Spulenbestand. Jedes läuft für sich (Screen und Station in Teilen), am besten arbeiten alle drei zusammen.

<table><tr>
<td width="33%" valign="top" align="center"><a href="https://github.com/Codegulasch/printdock"><img src="https://raw.githubusercontent.com/Codegulasch/printdock/main/docs/screenshots/board.png" alt="" width="100%"></a><br><b><a href="https://github.com/Codegulasch/printdock">PrintDock</a></b></td>
<td width="33%" valign="top" align="center"><a href="https://github.com/Codegulasch/printdock-screen"><img src="https://raw.githubusercontent.com/Codegulasch/printdock-screen/main/docs/bilder/b1-start-druck.png" alt="" width="100%"></a><br><b><a href="https://github.com/Codegulasch/printdock-screen">PrintDock Screen</a></b></td>
<td width="33%" valign="top" align="center"><a href="https://github.com/Codegulasch/printdock-station"><img src="docs/img/erkannt.png" alt="" width="100%"></a><br><b><a href="https://github.com/Codegulasch/printdock-station">PrintDock Station</a></b> <sub>(du bist hier)</sub></td>
</tr></table>

- [PrintDock](https://github.com/Codegulasch/printdock) – **Die Zentrale.** Alle Drucker, Aufträge, Warteschlange und Spulen.
- [PrintDock Screen](https://github.com/Codegulasch/printdock-screen) – **Am Drucker.** Touch-Oberfläche für den Snapmaker U1: Aufträge, Spulen und Wartung aus PrintDock.
- [PrintDock Station](https://github.com/Codegulasch/printdock-station) – **An der Werkbank.** Spule auflegen: erkennen, wiegen, einlegen.

**So greifen sie ineinander:** Die Station erkennt und wiegt die Spule, PrintDock führt den Bestand und plant den Druck, der Screen zeigt den Auftrag am Drucker und startet ihn. Die Akzentfarbe aus PrintDock übernimmt die Station; am Screen wählst du sie direkt am Display.

## Bilder (Touch-Display)

| Bereit | Spule erkannt |
|---|---|
| ![Bereit](docs/img/ruhe.png) | ![Spule erkannt](docs/img/erkannt.png) |
| **Leerer Tag** | **Neue Spule** |
| ![Leerer Tag](docs/img/leerer-tag.png) | ![Neue Spule](docs/img/neue-spule.png) |
| **Einlegen** | **Menü** |
| ![Einlegen](docs/img/einlegen.png) | ![Menü](docs/img/menue.png) |

## Was sie kann

Ein Ablauf für Spulen, RFID und QR-Code:

| Schritt | Was passiert |
|---|---|
| **Neue Spule** | Auf die Station legen. Leerer Tag → PrintDock fragt „welche Spule?“ oder legt sie an und beschreibt den Tag. Anycubic-Tags und OpenSpool-Tags bringen Material und Farbe schon mit. |
| **Etikett** | In PrintDock *Etiketten* drucken – der QR-Code öffnet die Spule auf jedem Handy. |
| **Wiegen** | Volle, neue Spule auflegen → PrintDock lernt das Leergewicht (brutto − netto). Danach ergibt jedes Auflegen die Restmenge. |
| **Einlegen** | *Einlegen* tippen (mit OLED: Taster kurz drücken), Spule von der Station nehmen und in einen Drucker legen. Innerhalb von 3 Minuten ordnet PrintDock sie dem Fach zu, in dem jetzt eine Spule steckt. Steht die Station an einem Drucker, entfällt der Knopfdruck. Bei Bambu (X2D, A1, …) werden Material und Farbe ans AMS übertragen. |
| **Drucken** | PrintDock bucht den Verbrauch je Druck ab (wie bisher). Mit Spoolman geht alles auch dorthin. |
| **Zurück ins Lager** | Auf die Station legen → aktuelle Restmenge. Das Fach gibt PrintDock frei, sobald der Drucker es leer meldet. |

Die Station selbst ist bewusst „dumm“: Sie liest und schreibt rohe Tag-Seiten, wiegt und zeigt an. Welches Tag-Format, welche Spule und wohin sie gehört, entscheidet allein PrintDock. So bleibt die Firmware klein, und neue Formate kommen mit einem PrintDock-Update.

**PrintDock Sensor:** Nur mit Feuchtesensor (ohne NFC-Leser und Waage) wird aus derselben Firmware der **PrintDock Sensor**, ein Funk-Feuchtemesser für Trockenbox, AMS oder ACE ohne eigene Messung. Er meldet sich in PrintDock unter *Einstellungen → Drucker & Filament → Feuchte & Trocknen*.

**Voraussetzung: PrintDock 0.21 oder neuer, für das Touch-Display 0.38.0 oder neuer.**

## Was du brauchst

- Touch-Display **ES3C40P** (4 Zoll, ESP32-S3): Display und Rechner in einem
- PN532-NFC-Leser (rot, „V3“), im I²C-Modus
- HX711 mit 5-kg-Wägezelle
- zwei 4-polige Kabel mit 1,25-mm-Stecker
- optional: passiver Summer, Feuchtesensor (SHT31/SHT40/HTU21D)
- NTAG215-Sticker für eigene Spulen (NTAG213 reicht für „Nur Link“ / „Anycubic ACE“)
- USB-C-Kabel mit Daten und 5-V-Netzteil

Komplette Stückliste: [docs/wiring.md](docs/wiring.md#stückliste).

**Ältere Variante mit OLED:** ESP32 (WROOM-DevKit oder D1 Mini ESP32) oder D1 Mini ESP8266 mit 0,96″-OLED, optional WS2812-LED und Taster. Teile und Pläne: [docs/wiring-oled.md](docs/wiring-oled.md).

## Verdrahtung

![Verdrahtung: ES3C40P mit PN532 und HX711](docs/img/wiring-touch.svg)

Pin-Tabelle, Schalterstellung und Hinweise: **[docs/wiring.md](docs/wiring.md)**. Druckteile, Einkaufsliste und Zusammenbau: [hardware/station-2](hardware/station-2/README.md) (bisher nur die Front gedruckt). Pläne für ESP32 und D1 Mini mit OLED: [docs/wiring-oled.md](docs/wiring-oled.md).

## Firmware flashen

1. Auf der **[Releases-Seite](https://github.com/Codegulasch/printdock-station/releases)** die Datei für dein Board herunterladen: `printdock-station-<board>-<version>.factory.bin`

   | `<board>` | Board |
   |---|---|
   | `es3c40p` | 4-Zoll-Touch-Display ES3C40P (ESP32-S3), braucht PrintDock 0.38.0 |
   | `esp32dev` | ESP32 DevKit (30/38 Pin) mit OLED |
   | `d1_mini32` | D1 Mini ESP32 mit OLED |
   | `d1_mini` | D1 Mini ESP8266 mit OLED |

2. Board per USB anschließen und **https://web.esphome.io** in Chrome oder Edge öffnen.
3. *Connect* → Port wählen → *Install* → die heruntergeladene `.factory.bin` wählen → *Install*.

Taucht das Touch-Display nicht als Port auf: BOOT gedrückt halten, kurz RESET tippen, BOOT loslassen. ESP32 und D1 Mini brauchen den Treiber für ihren USB-Chip (**CP210x** oder **CH340**). Sonst ein anderes Kabel probieren, manche können nur laden.

Alternativ mit esptool – die factory.bin gehört an Adresse **0x0**:

```sh
esptool.py write_flash 0x0 printdock-station-es3c40p-<version>.factory.bin
```

## Einrichten

1. **WLAN:** Station einschalten. Das Touch-Display bittet dich zuerst, auf einen Punkt zu tippen, und zeigt dann einen Code: mit dem Handy scannen, schon ist es im WLAN der Station. Ohne Code das WLAN **PrintDock-Station** von Hand wählen (ohne Passwort). Die Einrichtungsseite öffnet sich meist selbst – sonst im Browser **http://192.168.4.1** aufrufen (am Handy mobile Daten kurz aus).
2. *Configure WiFi* tippen, Heim-WLAN wählen (nur 2,4 GHz) und das Passwort eingeben.
3. Ins Feld *PrintDock-Adresse* die Adresse von PrintDock **mit Port 3080** eintragen, z. B. `192.168.1.20:3080` (beim Home-Assistant-Add-on: die IP von Home Assistant mit Port 3080) → *Save*. Schritt für Schritt mit Fehlerhilfe: [docs/wiring.md](docs/wiring.md#wlan-einrichten-schritt-für-schritt).
4. **Koppeln:** Das Display zeigt einen sechsstelligen Code. Bestätige ihn in PrintDock unter *Einstellungen → PrintDock Station*.
5. *Menü* → *Tara* mit leerer Waage, dann *Menü* → *Kalibrieren* mit einem bekannten Gewicht. Beides geht auch in PrintDock.
6. Optional bei der Station einstellen, dass sie **an einem Drucker** steht – mit festem Fach legt PrintDock gescannte Spulen sofort dort hinein.

## Im Alltag

- **Spule auflegen:** PrintDock erkennt sie am Tag und bucht die Restmenge nach Gewicht. Danach in einen Drucker einlegen oder im Lager lassen.
- **Am Touch-Display** gehen Einlegen, Tag schreiben, Kopieren, Tara und Kalibrieren direkt. WLAN und Adresse änderst du unter *Menü* → *WLAN* → *Neu einrichten*.
- **Taster (Varianten mit OLED):**
  - kurz = neu wiegen und aufs Einlegen warten
  - lang = Tara
  - beim Einschalten 5 s halten = alles zurücksetzen (WLAN, Adresse, Kopplung). Beim D1 Mini ESP8266: erst einschalten, dann halten, sobald das Display dazu auffordert.

## Fehlersuche

Alles in [docs/wiring.md](docs/wiring.md):

- **Flashen klappt nicht** („Chip is ESP8266“, „Flash ID: 0“, kein Port): [Flashen klappt nicht?](docs/wiring.md#flashen-klappt-nicht)
- **WLAN „PrintDock-Station“ taucht wieder auf / „PrintDock ist nicht erreichbar“:** WLAN-Passwort falsch, 5-GHz-Netz oder Adresse/Port falsch – [WLAN einrichten](docs/wiring.md#wlan-einrichten-schritt-für-schritt)
- **„NFC-Leser nicht gefunden“ / Tags werden nicht gelesen:** Schalter am PN532 prüfen (Touch-Display und D1 Mini ESP8266: I²C, ESP32 mit OLED: SPI), danach ganz stromlos machen – [NFC-Leser reagiert nicht?](docs/wiring.md#nfc-leser-reagiert-nicht)
- **Waage zeigt negative Werte:** A+ und A− am HX711 tauschen.

## Tag-Formate

| Format | Inhalt | Tag | Erkannt von |
|---|---|---|---|
| PrintDock + OpenSpool | Link zur Spule und OpenSpool-JSON | NTAG215/216 | Handy (öffnet die Spule), Snapmaker U1 mit Community-Firmware, OpenSpool-Leser |
| OpenSpool | OpenSpool-JSON | NTAG215/216 | wie oben, ohne Link |
| Nur Link | `http://…/#spool=S-012` | NTAG213+ | Handy |
| Anycubic ACE | Anycubic-Format (Seiten 4–31) | NTAG213/215 | ACE Pro / Kobra S1 |
| Bambu, Snapmaker-Original | (verschlüsselt/signiert) | – | nur an der Kennung (UID) |

## Für Entwickler

Selbst bauen mit [PlatformIO](https://platformio.org):

```sh
pio run                          # alle Boards
pio run -e es3c40p -t upload     # bzw. -e esp32dev, -e d1_mini32, -e d1_mini (ESP8266)
pio device monitor
```

Die Factory-Images landen in `.pio/build/<env>/printdock-station-<env>.factory.bin`.

Die Station spricht mit PrintDock per WebSocket mit JSON-Nachrichten, beschrieben in **[docs/protocol.md](docs/protocol.md)**. Zum Ausprobieren ohne Hardware liegt im [PrintDock-Repo](https://github.com/Codegulasch/printdock) `scripts/station-sim.js`.

## Lizenz

MIT. Das Anycubic-Tag-Layout stammt aus [DnG-Crafts/ACE-RFID](https://github.com/DnG-Crafts/ACE-RFID), OpenSpool aus [OpenSpool](https://github.com/RobThree/OpenSpool).

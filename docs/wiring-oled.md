# Verdrahtung der Varianten mit OLED

Ältere Bauform mit 0,96″-OLED und einzelnem ESP32 oder D1 Mini. Sie wird weiter unterstützt. **Wenn du neu baust, nimm das Touch-Display ES3C40P: [wiring.md](wiring.md).** Ein Gehäuse gibt es nur dafür, diese Varianten baust du auf einem Steckbrett oder einer Lochrasterplatine auf.

Gleiche GPIOs für **ESP32-WROOM-32 DevKit** (30/38 Pin) und **D1 Mini ESP32** (Wemos/LOLIN, 2 × 20 Pins). Der klassische **D1 Mini mit ESP8266** hat eine eigene Belegung und den PN532 im I²C-Modus, siehe [unten](#d1-mini-esp8266). Alle Module laufen mit 3,3 V, nur die WS2812-LED braucht 5 V.

Flashen, WLAN einrichten, Koppeln und Wägezelle anschließen stehen in [wiring.md](wiring.md).

## Stückliste

| Teil | Hinweis | ca. Preis |
|---|---|---|
| ESP32-WROOM DevKit **oder** D1 Mini ESP32 | jeder ESP32 mit 4 MB Flash | 4–8 € |
| *oder* D1 Mini ESP8266 | der „normale“ Wemos D1 Mini (4 MB Flash) | 3–5 € |
| PN532-NFC-Modul (rot, „V3“) | liest/schreibt NTAG213/215/216, liest MIFARE Classic | 4–8 € |
| HX711 + Wägezelle 5 kg | Balken-Wägezelle (Aluminium) | 4–7 € |
| OLED 0,96″ 128 × 64, SSD1306, I²C | 4 Pins (GND, VCC, SCL, SDA) | 3–5 € |
| WS2812B-LED (einzeln oder Mini-Ring) | optional – zeigt die Spulenfarbe | 1–3 € |
| Taster | optional – kurz: erneut melden, lang: Tara | <1 € |
| Passiver Summer | optional | <1 € |
| Feuchtesensor SHT31, SHT40, AHT20 oder HTU21D (I²C-Modul) | optional – misst Feuchte und Temperatur, z. B. in der Trockenbox | 2–6 € |
| NTAG215-Sticker (25 mm) | für eigene Spulen; NTAG213 reicht für „Nur Link“ / „Anycubic ACE“ | 0,20–0,40 €/Stk |

## Anschlüsse ESP32

| Modul | Pin am Modul | ESP32-GPIO |
|---|---|---|
| **PN532** (SPI) | SCK | 18 |
| | MISO | 19 |
| | MOSI | 23 |
| | SS / NSS | 5 |
| | VCC / GND | 3V3 / GND |
| **HX711** | DT / DOUT | 32 |
| | SCK | 33 |
| | VCC / GND | 3V3 / GND |
| **OLED** | SDA | 21 |
| | SCL | 22 |
| | VCC / GND | 3V3 / GND |
| **WS2812** | DIN | 4 |
| | 5V / GND | 5V (VIN) / GND |
| **Taster** | – | 27 ↔ GND |
| **Summer** | + | 25 (− an GND) |
| **Feuchtesensor** | SDA / SCL | 21 / 22 (parallel zum OLED) |
| | VCC / GND | 3V3 / GND |

## Plan ESP32

Schaltplan (direkt verdrahtet) und Aufbau auf dem Steckbrett, beschriftet für das ESP32-DevKit mit 38 Pins. Alle vier Pläne mit Lochtabellen auf einer Seite: [wiring-oled.html](wiring-oled.html) (herunterladen und im Browser öffnen).

![ESP32 Schaltplan](img/wiring-esp32-schaltplan.svg)

![ESP32 neben dem Steckbrett](img/wiring-esp32-steckbrett.svg)

Das Steckbrett ist um 90° gedreht: Spalte 1 oben, Reihen a–j von links nach rechts. Das ESP-Kabel steckt in a, das Modul-Kabel in e derselben Spalte (jede Spalte verbindet nur a–e). Kabel vom ESP32 zum Brett: Buchse–Stecker.

## PN532 auf SPI stellen

Auf dem roten PN532-Modul (Elechouse V3 und Nachbauten) sitzen zwei kleine Schalter:

| Modus | Schalter 1 | Schalter 2 |
|---|---|---|
| **SPI** (verwendet) | OFF | ON |
| I²C | ON | OFF |
| HSU (UART) | OFF | OFF |

Findet die Station den Leser nicht, zeigt das Display „NFC-Leser nicht gefunden – SPI-Modus prüfen“.

## D1 Mini ESP8266

Der ESP8266 hat zu wenige freie Pins für SPI, darum hängen PN532, OLED und Feuchtesensor gemeinsam am I²C-Bus. **PN532 auf I²C stellen** (Schalter 1 ON, Schalter 2 OFF).

| Modul | Pin am Modul | D1 Mini |
|---|---|---|
| **PN532** (I²C) | SDA | D2 |
| | SCL | D1 |
| | VCC / GND | 3V3 / GND |
| **OLED** | SDA / SCL | D2 / D1 |
| | VCC / GND | 3V3 / GND |
| **Feuchtesensor** | SDA / SCL | D2 / D1 |
| **HX711** | DT / DOUT | D5 |
| | SCK | D6 |
| | VCC / GND | 3V3 / GND |
| **WS2812** | DIN | D7 |
| | 5V / GND | 5V / GND |
| **Taster** | – | D3 ↔ GND |
| **Summer** | + | D8 (− an GND) |

![D1 Mini Schaltplan](img/wiring-d1-schaltplan.svg)

![D1 Mini auf dem Steckbrett](img/wiring-d1-steckbrett.svg)

PN532 und OLED teilen sich SDA und SCL – die Abzweige als Lötstelle oder mit einer kleinen Klemme verbinden. Netzteil und USB nicht gleichzeitig anstecken. Die LED (WS2812) braucht 5 V: ihr 5V-Kabel zusammen mit D1 5V an das +5V des Netzteils.

**Taster an D3:** D3 ist zugleich der Flash-Pin. Beim Einstecken darf er nicht gedrückt sein, sonst startet der D1 Mini im Flash-Modus. Zum Zurücksetzen darum erst einschalten und dann, wenn „Zurücksetzen: jetzt Taste halten“ erscheint, die Taste 5 s halten.

Firmware: `printdock-station-d1_mini-<version>.factory.bin`.

## NFC-Leser reagiert nicht?

Allgemeines steht in [wiring.md](wiring.md#nfc-leser-reagiert-nicht). Nur für diese Varianten gilt:

- **Schalter am PN532:** ESP32: SPI = 1 OFF, 2 ON. D1 Mini ESP8266: I²C = 1 ON, 2 OFF. Danach die Station ganz stromlos machen.
- **ESP32:** MISO und MOSI nicht vertauschen.
- **ESP32-DevKit mit 38 Pins:** MOSI gehört an **G23** (rechts, zweiter Pin von oben, direkt unter GND). Der Aufdruck sieht dort leicht wie „G33“ aus – G33 ist aber links und gehört zur Waage.
- **D1 Mini ESP8266: Display und NFC bleiben beide dunkel:** PN532 und Display teilen sich den I²C-Bus – ein falsch eingestellter oder hängender PN532 legt den ganzen Bus lahm. Zum Test den PN532 abziehen: Läuft dann das Display, Schalter (I²C) und SDA/SCL am PN532 prüfen (SDA an D2, SCL an D1, nicht vertauscht).

## Taster

- kurz: Spule erneut wiegen und aufs Einlegen warten
- lang: Tara
- beim Einschalten 5 Sekunden halten: WLAN, Adresse und Kopplung löschen. D1 Mini ESP8266: erst einschalten, dann halten, sobald „Zurücksetzen: jetzt Taste halten“ erscheint.

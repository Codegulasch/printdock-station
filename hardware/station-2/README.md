# Gehäuse für die Touch-Station (ES3C40P)

![Gehäuse von vier Seiten](ansicht.png)

Tischgehäuse für das 4-Zoll-Touch-Display ES3C40P, mit Mulde für stehende 1-kg-Spulen und NFC-Turm. 131 × 207 mm, Display 27,5° geneigt.

> [!IMPORTANT]
> **Bisher ist nur die Front gedruckt.** Alle Maße stammen aus dem Modell und aus Messungen und Fotos der Bauteile. **Setze das Display probeweise in die Front ein,** bevor du die übrigen Teile druckst. Links neben dem Glas sind nur etwa 0,7 mm Luft. Ebenfalls offen sind die NFC-Reichweite durch etwa 12 mm und die Maße des flachen USB-C-Kabels. Die Belastbarkeit ist nur gerechnet (5 kg Dauerlast, Faktor 2,4, 0,96 mm Durchbiegung), nicht gemessen. Lass den Aufbau vor dem Gebrauch von jemandem prüfen, der sich damit auskennt.

## Druckteile

PETG (oder PLA/ABS), Schichthöhe 0,2 mm, ohne Stützen. Zusammen etwa 117 g weiß und 215 g petrol.

| Datei | Teil | Farbe | Wände | Füllung |
|---|---|---|---|---|
| [druck/front.stl](druck/front.stl) | Frontgehäuse | weiß | 3 | 20 % |
| [druck/rueckteil.stl](druck/rueckteil.stl) | Rückteil mit NFC-Turm | weiß | 3 | 20 % |
| [druck/boden.stl](druck/boden.stl) | Bodenplatte | petrol | 4 | 30 % |
| [druck/mulde.stl](druck/mulde.stl) | Spulenmulde | petrol | 4 | 25 % |
| [druck/rueckwand.stl](druck/rueckwand.stl) | Rückwand | petrol | 3 | 20 % |

Dieselben Teile liegen auf zwei Platten (256 × 256 mm) in [station-2-plate-1.3mf](druck/station-2-plate-1.3mf) und [station-2-plate-2.3mf](druck/station-2-plate-2.3mf). Prüfe die Einstellungen im Slicer. Das ganze Modell für CAD-Programme: [cad/station-2.step](cad/station-2.step), die Quelldateien in [cad/projekt/](cad/projekt/).

## Verdrahtung

![Verdrahtung: ES3C40P mit PN532 und HX711](../../docs/img/wiring-touch.svg)

PN532 auf **I²C** (Schalter 1 ON, 2 OFF). Alles mit 3,3 V.

| Modul | Pin am Modul | ES3C40P |
|---|---|---|
| PN532 | SDA / SCL | I2C-Stecker, IO16 / IO15 |
| PN532 | VCC / GND | I2C-Stecker, 3V3 / GND |
| HX711 | DT / SCK | IO-Stecker, IO21 / IO14 |
| HX711 | VCC / GND | vom I2C-Stecker abzweigen |
| Wägezelle | rot / schwarz / weiß / grün | HX711 E+ / E− / A− / A+ |

Den HX711 nie mit 5 V versorgen. **Nicht den UART-Stecker nehmen:** Er hat dieselbe Buchse wie I2C, führt aber 5 V. Mehr dazu in [docs/wiring.md](../../docs/wiring.md#anschlüsse).

## Einkaufsliste

### Hauptteile

| Anzahl | Teil |
|---|---|
| 1 | Display-Board ES3C40P (ESP32-S3, 4 Zoll) |
| 1 | PN532-NFC-Modul V3 (rot) |
| 1 | HX711-Modul, 33,8 × 20,8 mm |
| 1 | Wägezelle 5 kg, 80 × 12,7 × 12,7 mm |
| 1 | USB-C-Flachbandkabel mit Daten, Winkelstecker 90° nach oben oder unten |

### Schrauben und Einsätze

| Anzahl | Teil |
|---|---|
| 9 | Einschmelzgewinde M3 × 4 mm, außen 4,6 mm (z. B. ruthex RX-M3Sx4) |
| 4 | Einschmelzgewinde M2 × 4 mm, außen 3,6 mm (z. B. ruthex RX-M2x4) |
| 9 | Schraube M3 × 6, Linsenkopf (ISO 7380) |
| 4 | Schraube M2 × 6 (ISO 4762) |
| 4 | Unterlegscheibe M2 |
| 2 | Schraube M4 × 12 (ISO 4762) |
| 2 | Schraube M5 × 12 (ISO 4762) |
| 4 | Gummifüße für die Vertiefungen unten (12 mm) |

### Kleinteile

- 3 × **Kabel mit 1,25-mm-Stecker (JST 1.25 / MX1.25), 4-polig, offenes Ende** – Zwei für die Stecker IO und I2C am Display, eins Reserve. Eines liegt dem Display laut Hersteller schon bei. Etwa 150 mm lang. Der UART-Stecker bleibt frei. Vorher an den Buchsen probieren.
- 10 × **Dupont-Kabel, Buchse auf Buchse, 200 mm** – Acht werden gebraucht, zwei Reserve. Ein Ende abschneiden und anlöten.
- **Schrumpfschlauch, 2 bis 3 mm** – Etwa 0,5 m. Isoliert jede Lötstelle.
- 1 × **Doppelseitiges Schaumklebeband, 1 mm dick** – Kleine Rolle oder Pad, etwa 15 x 15 mm. Hält die HX711-Platine.
- 10 × **Kabelbinder, 2,5 mm breit, 100 mm lang** – Einer hält das USB-C-Band an der Brücke, die anderen bündeln Kabel.
- 10 × **NTAG215-Aufkleber, rund, 25 mm** – Einer je Spule ohne eigenen Tag.
- 1 × **5-V-Netzteil mit USB** – Mindestens 1 A, mit der Buchse, die zum anderen Ende des Flachkabels passt.
- **Reserve für Schrauben und Einsätze** – Zu den Stückzahlen je 2 bis 3 mehr nehmen: M3-Einsätze, M2-Einsätze, M3 x 6, M2 x 6, M2-Scheiben. Sie werden meist in Packungen verkauft.
- **Hinweis zum USB-C-Kabel** – Band höchstens 10 mm breit und 1,2 mm dick. Der Winkelstecker darf neben der Buchse höchstens 3 mm auftragen und 18 mm breit sein. Der andere Stecker muss durch 15 x 11 mm passen. Reine Ladekabel gehen nicht.

## Werkzeug

- Lötkolben mit Temperaturregelung
- Einschmelzspitzen M2 und M3, an den ersten 35 mm höchstens 8 mm dick
- Lötzinn
- Innensechskant 1,5 mm als Schraubendreher, Schaft mindestens 50 mm lang
- Innensechskant 2 mm, 3 mm und 4 mm
- Seitenschneider und Abisolierzange
- Multimeter
- Feile oder Entgrater
- Feuerzeug oder Heißluft für Schrumpfschlauch
- Küchenwaage oder bekanntes Gewicht zum Kalibrieren

## Zusammenbau

### Vorher

**Front zuerst drucken.** Setz das Display probeweise ein, bevor du die übrigen Teile druckst. So siehst du, ob das Bild mittig im Fenster sitzt.

**Elektronik lose testen.** Spiel die Firmware auf und prüf Display, NFC-Leser und Waage auf dem Tisch, bevor du etwas einbaust. Du brauchst printdock-station-es3c40p ab Version 0.4.0 (factory.bin, über web.esphome.io) und PrintDock ab 0.38.0. Diese Verdrahtung ist am fertigen Gehäuse noch nicht erprobt.

### 1. Kanten und Bohrungen säubern

Fäden und Grate entfernen. Die Bohrungen für die Einsätze nicht aufbohren.

### 2. M3-Einsätze in die Front einschmelzen

Vier Stück von unten in die Säulen, zwei vorn und zwei hinten.  
Etwa 240 °C für PETG, an einem Probestück testen.  
Einsatz mit dem schmalen Ende aufsetzen, langsam und gerade hineinsinken lassen, bis er bündig ist oder knapp darunter liegt.  
Vorsicht, Einsatz und Spitze sind heiß. Gut lüften.

### 3. M2-Einsätze fürs Display einschmelzen

Vier Stück von innen in die Auflagen hinter dem Fenster.  
Die zwei oberen erreichst du schräg durch die zwei hohen Löcher in der Rückwand der Front.  
Nur bis bündig: Darunter liegt die Sichtseite. Etwas kühler arbeiten und nicht drücken.

### 4. M3-Einsätze ins Rückteil einschmelzen

Zwei von unten, einer von hinten oben in die Säule, zwei in die Stützen im Turm.  
Im Turm nur bis bündig, dahinter ist die Wand dünn.

### 5. Einsätze abkühlen lassen und prüfen

Ein paar Minuten warten. Dann in jeden Einsatz einmal eine Schraube von Hand eindrehen und wieder herausnehmen.  
Überstehenden Kunststoff abschneiden, sonst liegen Display und Leser nicht plan auf.

### 6. Alle Kabel ins Display stecken

Je ein 4-poliges Kabel in die Stecker IO und I2C auf der Rückseite. IO ist die Buchse ohne Namen neben I2C. UART bleibt frei: gleiche Buchse, aber 5 V.  
Dann den flachen USB-C-Stecker einstecken. Das Band zeigt nach hinten, weg vom Glas.  
Jetzt geht das leicht, im Gehäuse ist dafür kaum Platz.  
Das Kabel muss auch Daten übertragen, sonst kannst du später nicht darüber flashen.  
Die offenen Enden beschriften: Der Aufdruck an der Buchse zählt, nicht die Farbe.

### 7. Display ins Frontgehäuse schrauben

Front mit der Schräge nach unten auf ein weiches Tuch legen.  
Display mit eingesteckten Kabeln einlegen, USB-C-Stecker in die Tasche der Seitenwand.  
Vier M2 x 6 mit je einer Unterlegscheibe eindrehen. An die zwei oberen kommst du durch die zwei hohen Löcher in der Rückwand. Scheibe dafür auf die Schraube stecken und mit etwas Klebeband halten.  
Bild im Fenster mittig ausrichten, dann nur leicht anziehen, sonst kann das Glas brechen.

### 8. NFC-Leser auf I²C stellen und Stifte einlöten

Am roten Modul die zwei kleinen Schalter stellen: 1 auf ON, 2 auf OFF.  
Die 4er-Stiftleiste (GND, VCC, SDA, SCL) einlöten, falls sie noch fehlt. Die langen Stifte zeigen zur Bauteilseite.  
Eine schon eingelötete 8er-Leiste darf bleiben.  
Im Turm kommst du danach nur noch schwer heran.

### 9. NFC-Leser in den Turm schrauben

Glatte Seite nach vorn, Bauteile und Stifte zu dir. Die 4er-Stiftleiste liegt unten.  
Zwei M3 x 6 handfest anziehen.

### 10. Wägezelle auf die Bodenplatte schrauben

Die Kabelseite mit den größeren M5-Löchern kommt auf den großen Sockel.  
Zwei M5 x 12 von unten fest anziehen.  
Das andere Ende muss frei schweben: Unter ihm bleiben 0,8 mm Luft.

### 11. HX711 in die Halter setzen

Ein Stück Schaumklebeband auf die Unterseite, dann auf der rechten Seite zwischen die vier Halter drücken.  
Die Seite mit E+, E−, A− und A+ zeigt zur Gehäusemitte.

### 12. Wägezelle an den HX711 anschließen

Rot an E+, Schwarz an E−, Weiß an A−, Grün an A+.  
Aufstecken, wenn die Zelle Buchsen hat, sonst anlöten.  
B− und B+ bleiben frei.  
Zeigt die Waage später negative Werte, Weiß und Grün tauschen.

### 13. Kabel am I2C-Stecker verlängern

An SDA (IO16) und SCL (IO15) je ein Dupont-Kabel für den NFC-Leser löten.  
An 3V3 zwei Dupont-Kabel löten, an GND auch: je eins für den NFC-Leser und den HX711.  
Nach dem Aufdruck auf der Platine gehen, nicht nach der Kabelfarbe. Jede Lötstelle mit Schrumpfschlauch isolieren.

### 14. NFC-Leser am Display anschließen

Vom I2C-Stecker: SDA (IO16) an SDA, SCL (IO15) an SCL, 3V3 an VCC, GND an GND der 4er-Leiste.  
Am Leser nach dem Aufdruck gehen, die Reihenfolge kann je nach Modul abweichen.  
Die Stecker passen gerade auf die Stifte, hinter ihnen bleibt Platz für den Kabelbogen.

### 15. HX711 am Display anschließen

VCC und GND kommen vom I2C-Stecker (3V3 und GND).  
Am IO-Stecker je ein Dupont-Kabel löten: IO21 an DT, IO14 an SCK.  
IO3 und IO2 abschneiden und einzeln isolieren. Der IO-Stecker führt keinen Strom.  
Den HX711 nur mit 3,3 V versorgen, nie mit 5 V.

### 16. Verdrahtung prüfen, dann erst Strom

Mit dem Multimeter messen: Zwischen 3V3 und GND darf kein Kurzschluss sein.  
Erst dann das Flachkabel mit dem Netzteil verbinden. Beim ersten Start auf den Punkt tippen, damit der Touch eingemessen wird.  
Dann WLAN und PrintDock-Adresse eintragen, die Station in PrintDock koppeln und NFC-Leser und Waage prüfen.  
Danach wieder vom Netzteil trennen.

### 17. Rückteil und Front festschrauben

Kabel flach an den Rand legen und mit Kabelbindern bündeln. Sie dürfen Wägezelle und Mulde nicht berühren.  
Vor dem Aufsetzen das USB-C-Band durch das hohe Loch rechts (von vorn gesehen) in der Rückwand der Front und durch das Rückteil führen.  
Nichts einklemmen, dann sechs M3 x 6 Linsenkopf von unten eindrehen.

### 18. USB-C-Band nach hinten legen

Das Band am hinteren Ende sanft nach hinten ziehen, bis es glatt liegt.  
Das Band rechts am HX711 vorbei flach auf den Boden legen, Bögen weit lassen und nicht scharf knicken.  
Etwas Reserve vorn lassen. An der Brücke mit einem Kabelbinder nur leicht festziehen: Der Zug soll dort enden, nicht an der Buchse.  
Das Band darf die Mulde nicht berühren.

### 19. Rückwand einsetzen

Das USB-C-Band liegt unten, von hinten gesehen links.  
Die Wand oben etwas nach hinten kippen und unten ansetzen: Die zwei Haken gehen über die Leisten im Rückteil.  
Dann oben zuklappen, bis sie bündig im Falz sitzt. Nicht drücken, wenn sie klemmt, sondern das Band prüfen.  
Oben eine M3 x 6 Linsenkopf eindrehen.  
Zum Öffnen: Schraube lösen und an der Griffmulde herausklappen.

### 20. Gummifüße aufkleben

Die vier Vertiefungen unten entfetten, dann die Füße hineindrücken.

### 21. Spulenmulde auf die Wägezelle schrauben

Der höhere Anschlag zeigt zum NFC-Turm.  
Zwei M4 x 12 von oben eindrehen, dabei die Mulde gegenhalten und nicht darauf drücken.  
Rundum muss ein Spalt bleiben, sonst wiegt sie falsch.

### 22. Tara, kalibrieren und Tag aufkleben

Leere Mulde: im Menü Tara. Dann ein bekanntes Gewicht auflegen und kalibrieren.  
Den NTAG so auf den Flansch kleben, dass er bei aufgelegter Spule vor dem Ring am Turm liegt.

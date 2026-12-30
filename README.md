*English · [Deutsch](README.de.md)*

**[See how PrintDock, Screen and Station work together, with a clickable demo](https://codegulasch.github.io/printdock/en.html)**

# PrintDock Station

A **4″ touch display** with an **NFC reader** and a **scale** for [PrintDock](https://github.com/Codegulasch/printdock). Put a spool on it and PrintDock recognises it, books the remaining amount by weight, and, at the tap of a button, assigns it to the slot you load it into next. On a Bambu AMS, PrintDock also sets material and colour on that slot.

![PrintDock Station in motion](docs/img/live.gif)

<sub>The touch interface (ES3C40P), recorded in the simulator, German interface shown. The older small-OLED builds are still supported and show the same steps as text.</sub>

> [!IMPORTANT]
> **Public beta.** The firmware works, but the station is still in public beta. The touch display now has a [printable case with scale build](hardware/station-2/README.md), but so far **only the front has been printed** (guide in German). Wiring with diagram: [docs/wiring.md](docs/wiring.md).
>
> Feedback, bugs and ideas are very welcome:
> - for the station: https://github.com/Codegulasch/printdock-station/issues
> - for PrintDock itself: https://github.com/Codegulasch/printdock/issues

## Better together

PrintDock, PrintDock Screen and PrintDock Station are **built to work together**: one look, one set of colours, one shared spool inventory. Each is useful on its own (Screen and Station in part), but they are at their best as a set.

<table><tr>
<td width="33%" valign="top" align="center"><a href="https://github.com/Codegulasch/printdock"><img src="https://raw.githubusercontent.com/Codegulasch/printdock/main/docs/screenshots/board.png" alt="" width="100%"></a><br><b><a href="https://github.com/Codegulasch/printdock">PrintDock</a></b></td>
<td width="33%" valign="top" align="center"><a href="https://github.com/Codegulasch/printdock-screen"><img src="https://raw.githubusercontent.com/Codegulasch/printdock-screen/main/docs/bilder/b1-start-druck.png" alt="" width="100%"></a><br><b><a href="https://github.com/Codegulasch/printdock-screen">PrintDock Screen</a></b></td>
<td width="33%" valign="top" align="center"><a href="https://github.com/Codegulasch/printdock-station"><img src="docs/img/erkannt.png" alt="" width="100%"></a><br><b><a href="https://github.com/Codegulasch/printdock-station">PrintDock Station</a></b> <sub>(you are here)</sub></td>
</tr></table>

- [PrintDock](https://github.com/Codegulasch/printdock) – **The hub.** All printers, orders, queue and spools.
- [PrintDock Screen](https://github.com/Codegulasch/printdock-screen) – **At the printer.** Touch UI for the Snapmaker U1: jobs, spools and maintenance from PrintDock.
- [PrintDock Station](https://github.com/Codegulasch/printdock-station) – **At the workbench.** Put a spool on it: identify, weigh, load.

**How they connect:** the Station identifies and weighs the spool, PrintDock keeps the inventory and schedules the print, the Screen shows the job at the printer and starts it. The Station takes its accent colour from PrintDock; on the Screen you pick it on the display.

## Screenshots (touch display)

| Ready | Spool recognised |
|---|---|
| ![Ready](docs/img/ruhe.png) | ![Spool recognised](docs/img/erkannt.png) |
| **Blank tag** | **New spool** |
| ![Blank tag](docs/img/leerer-tag.png) | ![New spool](docs/img/neue-spule.png) |
| **Load** | **Menu** |
| ![Load](docs/img/einlegen.png) | ![Menu](docs/img/menue.png) |

## What it does

One workflow for spools, RFID tags and QR codes:

| Step | What happens |
|---|---|
| **New spool** | Put it on the station. A blank tag makes PrintDock ask which spool it is, or create the spool and write the tag. Anycubic and OpenSpool tags already carry material and colour. |
| **Label** | Print labels in PrintDock. The QR code opens the spool on any phone. |
| **Weigh** | A new, full spool teaches PrintDock its empty weight (gross − net). After that, every weighing gives the remaining amount. |
| **Load** | Tap *Einlegen* (load; on OLED builds press the button briefly), take the spool off and put it into a printer. Within 3 minutes PrintDock assigns it to the slot that now reports a spool. A station set to stand at a printer needs no tap. On Bambu printers (X2D, A1, …) material and colour are sent to the AMS. |
| **Print** | Usage is booked per print, as before, and synced to Spoolman if you use it. |
| **Back to storage** | Put it on the station: current remaining amount. PrintDock frees the slot as soon as the printer reports it empty. |

The station is deliberately thin: it reads and writes raw tag pages, weighs and displays. Tag formats, spool lookup and slot assignment all live in PrintDock, so the firmware stays small and new formats arrive with a PrintDock update.

**PrintDock Sensor:** with only a humidity sensor (no NFC reader, no scale) the same firmware becomes the **PrintDock Sensor**, a wireless humidity meter for a dry box, AMS or ACE without its own measurement. It shows up in PrintDock under *Settings → Printers & filament → Humidity & drying*.

**Requires PrintDock 0.21 or newer, the touch display needs 0.38.0 or newer.**

## What you need

- the **ES3C40P** touch display (4″, ESP32-S3), display and board in one
- a PN532 NFC reader (red, “V3”), in I²C mode
- an HX711 with a 5 kg load cell
- two 4-pin cables with 1.25 mm connectors
- optional: a passive buzzer, a humidity sensor (SHT31/SHT40/HTU21D)
- NTAG215 stickers for your own spools (NTAG213 is enough for “Link only” / “Anycubic ACE”)
- a USB-C data cable and a 5 V power supply

Full parts list: [docs/wiring.md](docs/wiring.md#stückliste) (German).

**Older OLED variant:** an ESP32 (WROOM devkit or D1 Mini ESP32) or D1 Mini ESP8266 with a 0.96″ OLED, optionally a WS2812 LED and a push button. Parts and diagrams: [docs/wiring-oled.md](docs/wiring-oled.md) (German).

## Wiring

![Wiring: ES3C40P with PN532 and HX711](docs/img/wiring-touch.svg)

| Module | Module pin | ES3C40P |
|---|---|---|
| **PN532** (I²C: switch 1 ON, 2 OFF) | SDA / SCL | I2C connector, IO16 / IO15 |
| | VCC / GND | I2C connector, 3.3V / GND |
| **HX711** | DT / SCK | unlabelled connector next to I2C, IO21 / IO14 |
| | VCC / GND | 3.3V / GND, branched off the I2C connector |

> [!WARNING]
> **Do not use the UART connector.** It takes the same plug as I2C but carries **5 V** where I2C has 3.3 V.

The diagram shows the back of the display, with the plug marked “Nicht verwenden” being the UART connector. Details: **[docs/wiring.md](docs/wiring.md)**. Printed parts, parts list and assembly: [hardware/station-2](hardware/station-2/README.md) (only the front printed so far). Diagrams for ESP32 and D1 Mini with OLED: [docs/wiring-oled.md](docs/wiring-oled.md). These three guides are in German.

## Flash the firmware

1. Download the file for your board from the **[Releases page](https://github.com/Codegulasch/printdock-station/releases)**: `printdock-station-<board>-<version>.factory.bin`

   | `<board>` | Board |
   |---|---|
   | `es3c40p` | 4″ touch display ES3C40P (ESP32-S3), needs PrintDock 0.38.0 |
   | `esp32dev` | ESP32 DevKit (30/38 pin) with OLED |
   | `d1_mini32` | D1 Mini ESP32 with OLED |
   | `d1_mini` | D1 Mini ESP8266 with OLED |

2. Connect the board via USB and open **https://web.esphome.io** in Chrome or Edge.
3. *Connect* → choose the port → *Install* → choose the downloaded `.factory.bin` → *Install*.

If the touch display does not show up as a port: hold BOOT, tap RESET, release BOOT. ESP32 and D1 Mini boards need the driver for their USB chip (**CP210x** or **CH340**). Otherwise try a different cable, some are charge-only.

Alternatively with esptool – the factory.bin goes to offset **0x0**:

```sh
esptool.py write_flash 0x0 printdock-station-es3c40p-<version>.factory.bin
```

## Set up

1. **Wi-Fi:** power up the station. The touch display first asks you to tap a dot, then shows a code: scan it with your phone to join the station’s Wi-Fi. Without the code, join **PrintDock-Station** by hand (no password). The setup page usually opens by itself; otherwise open **http://192.168.4.1** in the browser (on a phone, turn mobile data off briefly).
2. Tap *Configure WiFi*, choose your home Wi-Fi (2.4 GHz only) and enter its password.
3. Put the PrintDock address **with port 3080** into *PrintDock-Adresse*, e.g. `192.168.1.20:3080` (with the Home Assistant add-on: the Home Assistant IP with port 3080), and tap *Save*. Step by step with troubleshooting: [docs/wiring.md](docs/wiring.md#wlan-einrichten-schritt-für-schritt).
4. **Pair:** the display shows a six-digit code. Confirm it in PrintDock under *Settings → PrintDock Station*.
5. **Tare** the scale with nothing on it (*Menü* → *Tara*), then **calibrate** it with a known weight (*Menü* → *Kalibrieren*). Both also work from PrintDock.
6. Optional: set the station to stand **at a printer** – with a fixed slot, PrintDock puts scanned spools straight into it.

## Daily use

- **Place a spool** on the station: PrintDock recognises it by its tag and books the remaining amount by weight. Then load it into a printer, or leave it in storage.
- **On the touch display** you load, write tags, copy, tare and calibrate directly. Change Wi-Fi and address under *Menü* → *WLAN* → *Neu einrichten*.
- **Button (OLED variants):**
  - short press = weigh again and wait for loading
  - long press = tare
  - hold for 5 s at power-on = reset everything (Wi-Fi, address, pairing). On the D1 Mini ESP8266: power up first, then hold as soon as the display asks you to.

## Troubleshooting

All in [docs/wiring.md](docs/wiring.md) (German):

- **Flashing fails** (“Chip is ESP8266”, “Flash ID: 0”, no port): [Flashen klappt nicht?](docs/wiring.md#flashen-klappt-nicht)
- **The “PrintDock-Station” Wi-Fi keeps coming back / “PrintDock ist nicht erreichbar”:** wrong Wi-Fi password, 5 GHz network or wrong address/port – [WLAN einrichten](docs/wiring.md#wlan-einrichten-schritt-für-schritt)
- **“NFC-Leser nicht gefunden” / tags are not read:** check the PN532 switches (I²C on the touch display and D1 Mini ESP8266, SPI on ESP32 with OLED), then power off completely – [NFC-Leser reagiert nicht?](docs/wiring.md#nfc-leser-reagiert-nicht)
- **The scale shows negative values:** swap A+ and A− on the HX711.

## Tag formats

| Format | Content | Tag | Read by |
|---|---|---|---|
| PrintDock + OpenSpool | link to the spool + OpenSpool JSON | NTAG215/216 | phones (opens the spool), Snapmaker U1 with community firmware, OpenSpool readers |
| OpenSpool | OpenSpool JSON | NTAG215/216 | as above, without the link |
| Link only | `http://…/#spool=S-012` | NTAG213+ | phones |
| Anycubic ACE | Anycubic layout (pages 4–31) | NTAG213/215 | ACE Pro / Kobra S1 |
| Bambu, Snapmaker stock | encrypted / signed | – | recognised by UID only |

## For developers

Build it yourself with [PlatformIO](https://platformio.org):

```sh
pio run                          # all boards
pio run -e es3c40p -t upload     # or -e esp32dev, -e d1_mini32, -e d1_mini (ESP8266)
pio device monitor
```

The factory images end up in `.pio/build/<env>/printdock-station-<env>.factory.bin`.

The station talks to PrintDock over a WebSocket with JSON messages, described in **[docs/protocol.md](docs/protocol.md)**. To try it without hardware, run `scripts/station-sim.js` from the [PrintDock repo](https://github.com/Codegulasch/printdock).

## License

MIT. The Anycubic tag layout follows [DnG-Crafts/ACE-RFID](https://github.com/DnG-Crafts/ACE-RFID), and OpenSpool follows [OpenSpool](https://github.com/RobThree/OpenSpool).

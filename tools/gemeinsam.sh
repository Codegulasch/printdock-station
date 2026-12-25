#!/bin/sh
# Holt Farben, Zeichner und Schriften aus dem Screen (im gemeinsamen Repo daneben), damit beide Geräte gleich aussehen
set -e
cd "$(dirname "$0")/.."
Q=../screen/src
cp $Q/farben.c $Q/farben.h $Q/farben_werte.h $Q/bild.c $Q/bild.h src/touch/
for f in 13 13b 15b 18b 22b 30b 72b icons_22; do cp $Q/fonts/kz_$f.c src/touch/fonts/; done
# Eigene Größen: brauchen lv_font_conv (npx) und die Schriftdateien des Screens
if [ ! -f src/touch/fonts/kz_26b.c ]; then
  R="0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x201C,0x201E,0x2026,0x2212,0x2022"
  for g in "450 16 kz_16" "650 26 kz_26b"; do
    set -- $g
    npx --yes lv_font_conv@1.5.2 --no-compress --no-prefilter --bpp 4 --size "$2" --font "../screen/fonts-src/Archivo-$1.ttf" -r "$R" --format lvgl --lv-include lvgl.h -o "src/touch/fonts/$3.c"
  done
  python3 ../screen/scripts/fix-fonts.py src/touch/fonts/kz_16.c src/touch/fonts/kz_26b.c
fi
sed -E -e 's/^( *#define LV_TXT_BREAK_CHARS) .*/\1 " -"/' -e 's/^(#define LV_COLOR_DEPTH) 32/\1 16/' -e 's/^( *#define LV_USE_QRCODE) 0/\1 1/' -e 's/^( *#define LV_USE_(EVDEV|LINUX_FBDEV|LINUX_DRM)) +1/\1 0/' $Q/lv_conf.h > src/touch/lv_conf.h

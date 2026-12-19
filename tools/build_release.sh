#!/usr/bin/env bash
# Genere les fichiers a distribuer aux utilisateurs dans release/<version>/
#   ESP8266 : firmware.bin + littlefs.bin              ( mise a jour OTA ou USB )
#   ESP32   : firmware.bin + littlefs.bin              ( mise a jour OTA )
#             factory.bin ( tout en un , adresse 0x0 ) ( premiere installation USB )
# Usage : tools/build_release.sh   ( depuis la racine du projet )
set -euo pipefail
cd "$(dirname "$0")/.."

PIO="${PIO:-$HOME/.platformio/penv/bin/pio}"
PY="${PY:-$HOME/.platformio/penv/bin/python}"
ESPTOOL="$HOME/.platformio/packages/tool-esptoolpy/esptool.py"
BOOT_APP0="$HOME/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"

VER=$(sed -n 's/^#define _VERSION "\(.*\)"/\1/p' src/NotifheureXL.ino)
OUT="release/$VER"
rm -rf "$OUT" && mkdir -p "$OUT"
echo "== NotifheureXL $VER"

# l'interface web : data/index.html.gz est la version compressee de web/index.html
gzip -9 -n -c web/index.html > data/index.html.gz

for ENV in d1_mini esp32dev; do
  "$PIO" run -e "$ENV" >/dev/null
  "$PIO" run -e "$ENV" -t buildfs >/dev/null
done

B8=.pio/build/d1_mini
cp "$B8/firmware.bin" "$OUT/notifheureXL-$VER-esp8266-firmware.bin"
cp "$B8/littlefs.bin" "$OUT/notifheureXL-$VER-esp8266-littlefs.bin"

B32=.pio/build/esp32dev
cp "$B32/firmware.bin" "$OUT/notifheureXL-$VER-esp32-firmware.bin"
cp "$B32/littlefs.bin" "$OUT/notifheureXL-$VER-esp32-littlefs.bin"
# adresses : voir partitions_esp32.csv
"$PY" "$ESPTOOL" --chip esp32 merge_bin -o "$OUT/notifheureXL-$VER-esp32-factory.bin" \
  --flash_mode dio --flash_freq 40m --flash_size 4MB \
  0x1000 "$B32/bootloader.bin" 0x8000 "$B32/partitions.bin" 0xe000 "$BOOT_APP0" \
  0x10000 "$B32/firmware.bin" 0x330000 "$B32/littlefs.bin" >/dev/null

(cd "$OUT" && shasum -a 256 *.bin > SHA256SUMS.txt)
ls -l "$OUT"

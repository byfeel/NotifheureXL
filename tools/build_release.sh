#!/usr/bin/env bash
# Genere les fichiers a distribuer aux utilisateurs dans release/<version>/
#   ESP8266 : firmware.bin + littlefs.bin              ( mise a jour OTA ou USB )
#   ESP32   : firmware.bin + littlefs.bin              ( mise a jour OTA )
#             factory.bin ( tout en un , adresse 0x0 ) ( premiere installation USB )
# Usage : tools/build_release.sh   ( depuis la racine du projet )
set -euo pipefail
cd "$(dirname "$0")/.."

# Mac / PC : PlatformIO de VS Code ( ~/.platformio/penv ) - GitHub Actions : platformio installé par pip
PIO="${PIO:-$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")}"
if [ -z "${PY:-}" ]; then
  if [ -x "$HOME/.platformio/penv/bin/python" ]; then PY="$HOME/.platformio/penv/bin/python"; else PY=python3; fi
fi
ESPTOOL="$HOME/.platformio/packages/tool-esptoolpy/esptool.py"
BOOT_APP0="$HOME/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"

VER=$(sed -n 's/^#define _VERSION "\(.*\)"/\1/p' src/NotifheureXL.ino)
OUT="release/$VER"
mkdir -p "$OUT"
rm -f "$OUT"/*.bin "$OUT"/*.html* "$OUT/SHA256SUMS.txt"
echo "== NotifheureXL $VER"

# l'interface web : web/ + web/langues/ -> data/
python3 tools/build_web.py

# compilation : journal dans release/<version>/build.log , sa fin est affichée en cas d'erreur
LOG="$OUT/build.log"
: > "$LOG"
for ENV in d1_mini esp32dev; do
  for CIBLE in "" buildfs; do
    if ! "$PIO" run -e "$ENV" ${CIBLE:+-t $CIBLE} >>"$LOG" 2>&1; then
      echo "ERREUR de compilation ( $ENV ${CIBLE:-firmware} ) - fin du journal :"
      tail -n 40 "$LOG"
      exit 1
    fi
  done
done
rm -f "$LOG"

B8=.pio/build/d1_mini
cp "$B8/firmware.bin" "$OUT/notifheureXL-$VER-esp8266-firmware.bin"
cp "$B8/littlefs.bin" "$OUT/notifheureXL-$VER-esp8266-littlefs.bin"

B32=.pio/build/esp32dev
cp "$B32/firmware.bin" "$OUT/notifheureXL-$VER-esp32-firmware.bin"
cp "$B32/littlefs.bin" "$OUT/notifheureXL-$VER-esp32-littlefs.bin"
# adresses : voir partitions_esp32.csv
# esptool : paquet python s'il est installé , sinon celui de PlatformIO
if "$PY" -c "import esptool" 2>/dev/null; then ESPCMD=("$PY" -m esptool); else ESPCMD=("$PY" "$ESPTOOL"); fi
"${ESPCMD[@]}" --chip esp32 merge_bin -o "$OUT/notifheureXL-$VER-esp32-factory.bin" \
  --flash_mode dio --flash_freq 40m --flash_size 4MB \
  0x1000 "$B32/bootloader.bin" 0x8000 "$B32/partitions.bin" 0xe000 "$BOOT_APP0" \
  0x10000 "$B32/firmware.bin" 0x330000 "$B32/littlefs.bin" >/dev/null

# interface seule , a envoyer par la page Téléchargement ou /Upload
cp data/index.html.gz data/upload.html "$OUT/"

(cd "$OUT" && shasum -a 256 *.bin *.html* > SHA256SUMS.txt)
ls -l "$OUT"

#!/usr/bin/env bash
# Maakt de fabrieksgegevens voor één dongle: een eigen koppelcode (QR + cijfercode),
# de naam die apps tonen en een serienummer. Optioneel meteen flashen.
#
# Gebruik (na `. ~/esp/esp-idf/export.sh`, vanuit firmware/):
#   tools/nieuw-apparaat.sh OA-0001                      # alleen maken
#   tools/nieuw-apparaat.sh OA-0001 -p /dev/cu.usbmodem101   # maken en flashen
#   tools/nieuw-apparaat.sh OA-0002 -n "Airco (test)"    # andere productnaam
#
# Uitvoer in apparaten/<serienummer>/ (staat in .gitignore: koppelcodes zijn geheim):
#   fctry.bin     de fabriekspartitie, hoort op 0x3E0000
#   qr.png        QR-code voor de sticker
#   sticker.html  printbare sticker (QR, cijfercode, serienummer)
# En één regel erbij in apparaten/register.csv. Bewaar dat bestand goed (back-up):
# kwijtgeraakte stickers zijn alleen daarmee terug te vinden.
#
# Eenmalig nodig: python -m pip install esp-matter-mfg-tool (in de ESP-IDF-omgeving).
set -euo pipefail

VID=0xFFF1           # test-VID; zie AGENTS.md (geen certificering)
PID=0x8000           # moet passen bij het test-DAC in de firmware
FCTRY_OFFSET=0x3E0000
VENDOR="open-airco"
PRODUCT="Airco MHI"
HW_VER=14
HW_VER_STR="UAC v1.4"
PORT=""

usage() { sed -n '2,20p' "$0"; exit 1; }

[[ $# -ge 1 ]] || usage
SERIAL="$1"; shift
while [[ $# -gt 0 ]]; do
    case "$1" in
        -p) PORT="$2"; shift 2 ;;
        -n) PRODUCT="$2"; shift 2 ;;
        *) usage ;;
    esac
done

if [[ ! "$SERIAL" =~ ^[A-Za-z0-9-]{1,32}$ ]]; then
    echo "Serienummer mag alleen letters, cijfers en - bevatten (max 32)." >&2
    exit 1
fi
if [[ ! "$PRODUCT" =~ ^[A-Za-z0-9\ ().-]{1,32}$ ]]; then
    echo "Productnaam mag alleen letters, cijfers, spaties en ().- bevatten (max 32)." >&2
    exit 1
fi
command -v esp-matter-mfg-tool >/dev/null || {
    echo "esp-matter-mfg-tool ontbreekt: . ~/esp/esp-idf/export.sh en daarna" >&2
    echo "python -m pip install esp-matter-mfg-tool" >&2
    exit 1
}

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/apparaten/$SERIAL"
REGISTER="$ROOT/apparaten/register.csv"
if [[ -e "$OUT" ]]; then
    echo "$OUT bestaat al. Elk serienummer krijgt één koppelcode; kies een nieuw nummer," >&2
    echo "of flash de bestaande: python -m esptool --chip esp32s3 -p <poort> write-flash $FCTRY_OFFSET $OUT/fctry.bin" >&2
    exit 1
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

esp-matter-mfg-tool --target esp32s3 --log-level error \
    -v "$VID" -p "$PID" --vendor-name "$VENDOR" --product-name "$PRODUCT" \
    --hw-ver "$HW_VER" --hw-ver-str "$HW_VER_STR" --serial-num "$SERIAL" \
    --mfg-date "$(date +%Y-%m-%d)" \
    --no-secure-cert-bin -dm 2 --outdir "$TMP" >/dev/null

DEV_DIR="$(find "$TMP" -name '*-partition.bin' -exec dirname {} \; | head -1)"
SUMMARY="$(find "$TMP" -name 'summary-*.csv' | head -1)"
[[ -n "$DEV_DIR" && -n "$SUMMARY" ]] || { echo "mfg-tool gaf geen uitvoer" >&2; exit 1; }

# Kolommen uit de samenvatting op naam ophalen (volgorde kan per versie verschillen).
col() {
    python3 -c 'import csv,sys; r=list(csv.DictReader(open(sys.argv[1]))); print(r[0][sys.argv[2]])' "$SUMMARY" "$1"
}
QR="$(col qrcode)"
MANUAL="$(col manualcode)"
DISC="$(col discriminator)"

mkdir -p "$OUT"
cp "$DEV_DIR"/*-partition.bin "$OUT/fctry.bin"
cp "$DEV_DIR"/*-qrcode.png "$OUT/qr.png"

# Manuele code leesbaar in groepen: 1234-567-8901
cat > "$OUT/sticker.html" <<HTML
<!DOCTYPE html>
<html lang="nl"><head><meta charset="utf-8"><title>Sticker $SERIAL</title>
<style>
  @page { size: 50mm 30mm; margin: 0; }
  body { margin: 0; font-family: -apple-system, Helvetica, Arial, sans-serif; }
  .sticker { width: 50mm; height: 30mm; box-sizing: border-box; padding: 2mm;
             display: flex; gap: 2mm; align-items: center; }
  img { width: 26mm; height: 26mm; image-rendering: pixelated; }
  .code { font-size: 9pt; font-weight: 600; letter-spacing: .3pt; }
  .small { font-size: 6.5pt; color: #333; }
</style></head>
<body><div class="sticker">
  <img src="qr.png" alt="Koppelcode QR">
  <div>
    <div class="small">$VENDOR · $PRODUCT</div>
    <div class="code">$MANUAL</div>
    <div class="small">Serienr. $SERIAL</div>
  </div>
</div></body></html>
HTML

if [[ ! -f "$REGISTER" ]]; then
    echo "datum,serienummer,productnaam,discriminator,cijfercode,qrcode" > "$REGISTER"
fi
echo "$(date +%Y-%m-%d),$SERIAL,$PRODUCT,$DISC,$MANUAL,$QR" >> "$REGISTER"

echo "Gemaakt: $OUT"
echo "  Cijfercode: $MANUAL"
echo "  Sticker:    $OUT/sticker.html (print op 50 x 30 mm)"

if [[ -n "$PORT" ]]; then
    python -m esptool --chip esp32s3 -p "$PORT" write-flash "$FCTRY_OFFSET" "$OUT/fctry.bin"
    echo "Geflasht op $PORT."
else
    echo "Flashen: python -m esptool --chip esp32s3 -p <poort> write-flash $FCTRY_OFFSET $OUT/fctry.bin"
fi

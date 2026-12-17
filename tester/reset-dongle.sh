#!/usr/bin/env bash
# Zet een dongle terug naar fabrieksstaat: alles wissen (wifi, HA-sleutel, instellingen)
# en de fabrieksfirmware opnieuw flashen. Gebruik vóór de eerste test én vóór verzending.
#
#   tester/reset-dongle.sh [poort] [firmware.factory.bin]
#
# Zonder poort zoekt het script zelf; er mag dan maar één bordje aan de USB hangen.
# Zonder firmware gebruikt het de laatste build van atmico.factory.yaml.
# esptool komt uit $ESPTOOL, anders `esptool` uit het PATH (bijv. een ESPHome-venv).
set -euo pipefail

cd "$(dirname "$0")/.."
FIRMWARE="${2:-.esphome/build/atmico/build/firmware.factory.bin}"
ESPTOOL="${ESPTOOL:-esptool}"

if ! command -v "$ESPTOOL" >/dev/null; then
  echo "esptool niet gevonden. Zet ESPTOOL=/pad/naar/esptool of activeer je ESPHome-venv." >&2
  exit 1
fi
if [[ ! -f "$FIRMWARE" ]]; then
  echo "Firmware niet gevonden: $FIRMWARE" >&2
  echo "Bouw hem eerst: esphome compile atmico.factory.yaml" >&2
  exit 1
fi

PORT="${1:-}"
if [[ -z "$PORT" ]]; then
  shopt -s nullglob
  ports=(/dev/cu.usbmodem* /dev/ttyACM*)
  if (( ${#ports[@]} != 1 )); then
    echo "Gevonden poorten: ${ports[*]:-geen}. Sluit precies één bordje aan of geef de poort op." >&2
    exit 1
  fi
  PORT="${ports[0]}"
fi

echo "Poort:    $PORT"
echo "Firmware: $FIRMWARE ($(date -r "$FIRMWARE" '+%Y-%m-%d %H:%M'))"

mac=$("$ESPTOOL" --chip esp32s3 -p "$PORT" --after no-reset read-mac | awk '/^MAC:/ && !n++ {print $2}')
echo "MAC:      $mac"

echo "Wissen..."
"$ESPTOOL" --chip esp32s3 -p "$PORT" --after no-reset erase-flash >/dev/null
echo "Flashen..."
"$ESPTOOL" --chip esp32s3 -p "$PORT" write-flash 0x0 "$FIRMWARE" | grep -E 'Hash of data verified' >/dev/null \
  || { echo "Flashen mislukt of niet geverifieerd." >&2; exit 1; }

suffix=$(echo "$mac" | tr -d ':' | tail -c 7)
echo
echo "Klaar: fabrieksstaat, geen wifi, geen HA-sleutel."
echo "In Home Assistant verschijnt hij straks als: Atmico $suffix"
echo "Heb je hem in je eigen HA gehad? Verwijder het apparaat daar ook."

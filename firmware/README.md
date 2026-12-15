# Firmware (Matter)

ESP-IDF-project voor de TinyTronics Universal Air Conditioning Controller (ESP32-S3,
4 MB flash). De airco verschijnt in Matter als *Room Air Conditioner* (aan/uit,
modus, setpoint, kamertemperatuur, ventilatorstand).

- `main/` — de Matter-kant (esp-matter). Kent alleen `ac_driver.h`.
- `components/ac_driver/` — `ac_driver.h`, de grens tussen Matter en een merk.
- `components/ac_sim/` — nep-airco voor testen zonder airco (zie onder).
- `components/mhi_ac/` — MHI-driver: de core van
  [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32) (MIT,
  ongewijzigd) plus `ac_driver_mhi.cpp`. Een ander merk wordt een eigen component achter
  dezelfde `ac_driver.h`.

## Bouwen

Eenmalig ESP-IDF v6.0.2 en esp-matter installeren in `~/esp`, zoals in de
[esp-matter-handleiding](https://docs.espressif.com/projects/esp-matter/en/latest/esp32s3/developing.html).
Op een Mac met Python van python.org: `SSL_CERT_FILE=/etc/ssl/cert.pem` meegeven bij
`install.sh`, anders mislukken de downloads op het certificaat.

```bash
. ~/esp/esp-idf/export.sh && . ~/esp/esp-matter/export.sh
cd firmware
idf.py set-target esp32s3
idf.py build
idf.py size
```

Flashen en logs via USB: `idf.py -p /dev/cu.usbmodem101 flash monitor`.

Loopt het bordje vast in een herstartlus, dan lukt verbinden niet: BOOT vasthouden, EN
kort indrukken, BOOT loslaten (downloadmodus), en flashen. Blijft het bordje daarna in
downloadmodus hangen (`boot:0x0 (DOWNLOAD...)` in de log), start het dan met
`python -m esptool --chip esp32s3 -p <poort> --before no-reset --after watchdog-reset read-mac`.

## Een dongle klaarmaken (koppelcode en sticker)

Elke dongle krijgt een eigen koppelcode, naam en serienummer in de fabriekspartitie.
Zonder die partitie start de firmware wel, maar is hij niet te koppelen (lampje: drie
flitsen). Eenmalig: `python -m pip install esp-matter-mfg-tool` (in de ESP-IDF-omgeving).

```bash
tools/nieuw-apparaat.sh OA-0001 -p /dev/cu.usbmodem101
```

Uitvoer in `apparaten/OA-0001/`: `fctry.bin`, `qr.png` en `sticker.html` (print op
50 x 30 mm). Elke dongle komt in `apparaten/register.csv`. Die map staat in .gitignore:
koppelcodes zijn geheim. Maak er wel een back-up van; een verloren sticker vind je
alleen daar terug. `idf.py erase-flash` wist ook de fabriekspartitie; flash die daarna
opnieuw met de regel die het script toont. Een nep-airco krijgt een eigen nummer en
naam, bijvoorbeeld `tools/nieuw-apparaat.sh TEST-0001 -n "Airco (test)"`.

Fabrieksreset (koppelingen en wifi wissen, koppelcode blijft): BOOT-knop 10 s indrukken.

## Testen zonder airco (nep-airco)

Een testbuild met `components/ac_sim` in plaats van de MHI-driver. Commando's worden na
~1 s "bevestigd", de kamertemperatuur kruipt naar het setpoint, en zonder koppeling
(actieve modus uit) worden commando's genegeerd, net als bij de echte airco.
Alleen USB-voeding nodig; niets aansluiten op de padrijen.

```bash
idf.py -B build-sim -DAC_DRIVER=sim build
idf.py -B build-sim -p /dev/cu.usbmodem101 flash monitor
```

De log begint met `NEP-AIRCO actief (netjes)`. Koppelen gaat met de sticker van
`tools/nieuw-apparaat.sh` (zie hierboven); de log toont dezelfde code bij het opstarten.

Storingsmodus, zoals het echt gaat: vertraging 0,3-10 s, 1 op de 10 commando's komt nooit
aan, af en toe een frame-fout, en elke 2-5 min een "afstandsbediening" die iets verandert.
Alles wat misgaat staat in de log (`STORING`, `AFSTANDSBEDIENING`).

```bash
idf.py -B build-sim-storing -DAC_DRIVER=sim -DAC_SIM_CHAOS=ON build
```

Wat geslaagd is, staat in [TESTPLAN.md](../TESTPLAN.md).

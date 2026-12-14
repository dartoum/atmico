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

## Testen zonder airco (nep-airco)

Een testbuild met `components/ac_sim` in plaats van de MHI-driver. Commando's worden na
~1 s "bevestigd", de kamertemperatuur kruipt naar het setpoint, en zonder koppeling
(actieve modus uit) worden commando's genegeerd, net als bij de echte airco.
Alleen USB-voeding nodig; niets aansluiten op de padrijen.

```bash
idf.py -B build-sim -DAC_DRIVER=sim build
idf.py -B build-sim -p /dev/cu.usbmodem101 flash monitor
```

De log begint met `NEP-AIRCO actief (netjes)`. De koppelcode (QR en handmatige code)
staat in dezelfde log bij het opstarten; dit zijn de testcodes van esp-matter.

Storingsmodus, zoals het echt gaat: vertraging 0,3-10 s, 1 op de 10 commando's komt nooit
aan, af en toe een frame-fout, en elke 2-5 min een "afstandsbediening" die iets verandert.
Alles wat misgaat staat in de log (`STORING`, `AFSTANDSBEDIENING`).

```bash
idf.py -B build-sim-storing -DAC_DRIVER=sim -DAC_SIM_CHAOS=ON build
```

Wat geslaagd is, staat in [TESTPLAN.md](../TESTPLAN.md).

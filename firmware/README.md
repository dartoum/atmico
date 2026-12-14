# Firmware (Matter)

ESP-IDF-project voor de TinyTronics Universal Air Conditioning Controller (ESP32-S3,
4 MB flash). De airco verschijnt in Matter als *Room Air Conditioner* (aan/uit,
modus, setpoint, kamertemperatuur, ventilatorstand).

- `main/` — de Matter-kant (esp-matter). Kent alleen `ac_driver.h`.
- `components/mhi_ac/` — MHI-driver: de core van
  [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32) (MIT,
  ongewijzigd) plus `ac_driver_mhi.cpp`. Een ander merk wordt een eigen component met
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

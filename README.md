# open-airco

Open firmware die een bestaande airco lokaal bedienbaar maakt in Apple Home, Google Home
en Alexa, via Matter. Werkt op de TinyTronics Universal Air Conditioning Controller
(ESP32-S3) aan de wifi-poort van de airco.

**Status:** vroege ontwikkeling. Eerste merk is MHI (Mitsubishi Heavy Industries, CNS-poort).
De firmware bouwt, maar is nog niet op hardware getest. Niet gecertificeerd.

- `firmware/` — ESP-IDF + esp-matter. Bouwinstructies in [firmware/README.md](firmware/README.md).
- `static/` — installatiepagina (nog uit de ESPHome-versie, wordt omgebouwd).

Het MHI-protocol komt van [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32) (MIT).

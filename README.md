<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="static/atmico-logo-dark.svg">
    <img alt="Atmico" src="static/atmico-logo.svg" height="40">
  </picture>
</p>

<p align="center">
  <a href="#nederlands">Nederlands</a> · <a href="#english">English</a>
</p>

<p align="center">
  <img src="static/images/atmico-airco.png" alt="Airco aan de wand in een woonkamer" height="220">&nbsp;&nbsp;
  <img src="static/images/atmico-dongle.png" alt="Atmico-dongle met 5-polige CNS-kabel" height="220">
</p>

## Nederlands

Atmico is een kant-en-klare wifi-dongle die je rechtstreeks op de 5-polige
CNS-poort van je **Mitsubishi Heavy Industries (MHI)**-airco aansluit. 100% lokaal — geen cloud
en geen dure MHI WF-RAC-adapter nodig. Je stelt wifi draadloos in via de eigen hotspot van de
dongle vanaf je telefoon (geen laptop of USB-kabel nodig).

**[Open de handleiding →](https://dartoum.github.io/atmico/)**

### Koppelen met je smarthome

Atmico werkt volledig lokaal met **Home Assistant** en **Homey** (Pro en Self-Hosted Server).

- **Home Assistant:** automatische ontdekking via ESPHome en firmware-updates rechtstreeks
  vanuit Home Assistant.
- **Homey:** eigen **Atmico**-app (lokaal op je thuisnetwerk, zonder Home Assistant) met
  volledige bediening, Flows en zelftest. Installeer hem uit de
  [Homey App Store](https://homey.app/a/nl.dartoum.atmico/).

### Wat kun je bedienen?

- Aan en uit zetten
- Gewenste temperatuur instellen
- Modus (koelen, verwarmen, drogen, ventileren, auto)
- Ventilatorsnelheid
- Lamellen op-neer én links-rechts
- Stille buitenunit
- Automatiseringen, tijdschema's en Flows via Home Assistant of Homey (bijv. op basis van zonne-overschot, aanwezigheid of een open raam)

De gewone afstandsbediening blijft werken, behalve de timer.

### Ondersteunde MHI-modellen

Vereist een **vrije 5-polige CNS-poort** (niet te combineren met een WF-RAC-module of bekabelde
wandbediening).

- **Getest met Atmico:** `SRK35ZS-W`, `SRK50ZS-W`.
- **Getest door de maker van de firmware-component** (bron:
  [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32)): `SRK25ZS-W`,
  `SRK50ZS-W`.
- **Gemeld werkend door andere gebruikers** (bron:
  [absalom-muc/MHI-AC-Ctrl](https://github.com/absalom-muc/MHI-AC-Ctrl)): reeksen `SRK-ZS-W`,
  `SRK-ZS-S`, `SRK-ZS-WF`, `SRK-ZR-WF`, `SRF-ZS-W` en `SRC-ZS-S`.
- **Gemeld als niet-werkend** (bron:
  [absalom-muc/MHI-AC-Ctrl](https://github.com/absalom-muc/MHI-AC-Ctrl)): `SRK71ZEA-S1`,
  `SRK35ZC-S` en `SRK-ZSPR-S` (behalve `SRK63ZSPR-S`).

Staat jouw model er niet bij? Dan is het nog niet getest.

### Privacy en fouten melden

De bediening werkt volledig lokaal (geen cloud); de dongle controleert alleen periodiek op
firmware-updates. Er is geen helpdesk; fouten kun je melden via
[GitHub Issues](https://github.com/dartoum/atmico/issues).

---

## English

Atmico is a ready-to-use Wi-Fi dongle that plugs straight into the 5-pin CNS port
of your **Mitsubishi Heavy Industries (MHI)** air conditioner. 100% local — no cloud and no
expensive MHI WF-RAC adapter required. Set up Wi-Fi wirelessly through the dongle's own hotspot
from your phone (no laptop or USB cable needed).

**[Open the setup guide →](https://dartoum.github.io/atmico/)**

### Smart home platforms

Atmico works fully locally with **Home Assistant** and **Homey** (Pro and Self-Hosted Server).

- **Home Assistant:** automatic discovery via ESPHome and firmware updates directly from Home
  Assistant.
- **Homey:** dedicated **Atmico** app (local on your home network, no Home Assistant required)
  with full control, Flows, and self-test. Install it from the
  [Homey App Store](https://homey.app/a/nl.dartoum.atmico/).

### What can you control?

- Power on and off
- Target temperature
- Mode (cool, heat, dry, fan, auto)
- Fan speed
- Vertical and horizontal vanes
- Silent outdoor unit
- Automations, schedules and Flows via Home Assistant or Homey (e.g. based on solar surplus, presence, or an open window)

Your regular remote control keeps working, except for its timer.

### Supported MHI models

Requires a **free 5-pin CNS port** (cannot be combined with a WF-RAC adapter or a wired wall
controller).

- **Tested with Atmico:** `SRK35ZS-W`, `SRK50ZS-W`.
- **Tested by the firmware component's author** (source:
  [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32)): `SRK25ZS-W`,
  `SRK50ZS-W`.
- **Reported working by other users** (source:
  [absalom-muc/MHI-AC-Ctrl](https://github.com/absalom-muc/MHI-AC-Ctrl)): series `SRK-ZS-W`,
  `SRK-ZS-S`, `SRK-ZS-WF`, `SRK-ZR-WF`, `SRF-ZS-W`, and `SRC-ZS-S`.
- **Reported not working** (source:
  [absalom-muc/MHI-AC-Ctrl](https://github.com/absalom-muc/MHI-AC-Ctrl)): `SRK71ZEA-S1`,
  `SRK35ZC-S`, and `SRK-ZSPR-S` (except `SRK63ZSPR-S`).

Model not listed? Then it has not been tested yet.

### Privacy and reporting issues

Control is 100% local (no cloud); the dongle only checks periodically for firmware updates.
There is no helpdesk; report bugs via
[GitHub Issues](https://github.com/dartoum/atmico/issues).

---

<sub>
<strong>License &amp; credits:</strong> this repository (setup guide, text, illustrations, and the
Atmico name and logo) is All Rights Reserved, see <a href="LICENSE">LICENSE</a>. The firmware is
built on <a href="https://esphome.io">ESPHome</a> (MIT / GPLv3) and
<a href="https://github.com/hberntsen/mhi-ac-ctrl-esp32">hberntsen/mhi-ac-ctrl-esp32</a> (MIT); see
<a href="THIRD-PARTY-NOTICES.md">THIRD-PARTY-NOTICES.md</a>, including how to request the source code
of the open-source parts. Not affiliated with or endorsed by Mitsubishi Heavy Industries.
</sub>

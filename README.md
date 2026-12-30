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
  <img src="static/images/atmico-airco.png" alt="Airco aan de wand in een woonkamer" width="40%">
  <img src="static/images/atmico-dongle.png" alt="Atmico-dongle met 5-polige CNS-kabel" width="28%">
  <img src="static/images/atmico-dashboards.webp" alt="Bediening op de telefoon: links Atmico in Homey, rechts een zelfgemaakt dashboard in Home Assistant" width="24%">
</p>

## Nederlands

Atmico is een kant-en-klare wifi-dongle die je rechtstreeks op de 5-polige
CNS-poort van je **Mitsubishi Heavy Industries (MHI)**-airco aansluit. 100% lokaal — geen cloud
en geen dure MHI WF-RAC-adapter nodig. Je stelt wifi draadloos in via de eigen hotspot van de
dongle vanaf je telefoon (geen laptop of USB-kabel nodig).

**Atmico kost € 69 en is te koop via [Marktplaats](https://link.marktplaats.nl/m2482449207).**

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

Atmico gebruikt de **5-polige CNS-poort** in de binnenunit. Daar past één apparaat op: een
WF-RAC-wifimodule moet je eerst loskoppelen, en met een bekabelde wandbediening gaat het niet samen.

- **Geschikt:** `SRK20ZS-W`, `SRK25ZS-W`, `SRK35ZS-W` en `SRK50ZS-W`. De 35 en 50 zijn met
  Atmico getest. De 20 en 25 werken volgens andere gebruikers van dezelfde firmware-component
  (bron: [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32)).
- **Waarschijnlijk geschikt:** `SRK-ZS-WF` en `SRK-ZR-WF`. Gemeld werkend door andere gebruikers
  (bron: [absalom-muc/MHI-AC-Ctrl](https://github.com/absalom-muc/MHI-AC-Ctrl)), maar nog niet met Atmico
  getest. Bij deze modellen zit de WF-RAC-module er standaard in.
- **Nu niet ondersteund:** `SRK-ZS-S`, `SRF-ZS-W`, `SRK-ZSPR-S`, `SRK71ZEA-S1` en `SRK35ZC-S`.

Heb je een ander model? Vraag het vóór je koopt via [GitHub Issues](https://github.com/dartoum/atmico/issues),
met het type van je binnenunit. Dat staat op het typeplaatje.

### Veelgestelde vragen

**Hoe koppel ik mijn Mitsubishi Heavy Industries-airco aan Homey of Home Assistant?**

Sluit Atmico aan op de CNS-poort van de binnenunit en verbind hem met je wifi. Daarna voeg je hem
toe in Homey of Home Assistant. Dat duurt ongeveer een half uur.

**Heb ik de WF-RAC-module of de Smart M-Air-app nodig?**

Nee. Atmico komt op de plek van de WF-RAC-module en werkt zonder die app en zonder cloud.

**Werkt Atmico met Mitsubishi Electric (MELCloud)?**

Nee. Mitsubishi Electric is een ander merk. Atmico is alleen voor Mitsubishi Heavy Industries.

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

**Atmico costs €69 and is sold through [Marktplaats](https://link.marktplaats.nl/m2482449207)** (Dutch marketplace).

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

Atmico uses the **5-pin CNS port** in the indoor unit. It takes one device: unplug a WF-RAC Wi-Fi
adapter first, and it cannot be combined with a wired wall controller.

- **Suitable:** `SRK20ZS-W`, `SRK25ZS-W`, `SRK35ZS-W`, and `SRK50ZS-W`. The 35 and 50 have been
  tested with Atmico. The 20 and 25 work according to other users of the same firmware component
  (source: [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32)).
- **Probably suitable:** `SRK-ZS-WF` and `SRK-ZR-WF`. Reported working by other users
  (source: [absalom-muc/MHI-AC-Ctrl](https://github.com/absalom-muc/MHI-AC-Ctrl)), but not yet tested with
  Atmico. These models come with the WF-RAC adapter fitted.
- **Not supported at the moment:** `SRK-ZS-S`, `SRF-ZS-W`, `SRK-ZSPR-S`, `SRK71ZEA-S1`, and `SRK35ZC-S`.

Have a different model? Ask before you buy via [GitHub Issues](https://github.com/dartoum/atmico/issues),
and include the model of your indoor unit. You can find it on the rating plate.

### Frequently asked questions

**How do I connect my Mitsubishi Heavy Industries air conditioner to Homey or Home Assistant?**

Plug Atmico into the CNS port of the indoor unit and connect it to your Wi-Fi. Then add it in Homey
or Home Assistant. This takes about half an hour.

**Do I need the WF-RAC adapter or the Smart M-Air app?**

No. Atmico takes the place of the WF-RAC adapter and works without that app and without a cloud.

**Does Atmico work with Mitsubishi Electric (MELCloud)?**

No. Mitsubishi Electric is a different brand. Atmico is only for Mitsubishi Heavy Industries.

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

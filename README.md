# Atmico

Control a Mitsubishi Heavy Industries (MHI) air conditioner from Home Assistant, locally,
through the unit's CNS connector. No cloud, no MHI Wi-Fi adapter.

**Got a module? Start the setup wizard: <https://dartoum.github.io/atmico/>**
(Dutch and English; needs Chrome, Edge or Firefox on a laptop, because it uses Web Serial.)

## What it is

A small ESPHome module that plugs into the CNS connector on the indoor unit's circuit
board. Home Assistant discovers it on your network and shows a climate entity (mode and
setpoint), vane position selects, and sensors such as outdoor temperature and power.

- **Hardware:** an ESP32-S3 module with 3.3 V/5 V level shifting on the CNS lines, with a
  5-pin JST-XH cable to the CNS connector.
- **Firmware:** [ESPHome](https://esphome.io) with the
  [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32) component,
  pinned to a fixed commit.
- **Setup:** the module ships pre-flashed and tested. The wizard sets up Wi-Fi over USB
  ([Improv Serial](https://www.improv-wifi.com/serial/)), then you add the module in Home
  Assistant. Firmware updates appear in Home Assistant as an update entity.

The remote control keeps working. If Home Assistant is gone for more than 15 minutes, the
module stops sending commands and the unit runs on its own again.

## Does it work with my unit?

- **Tested:** SRK35ZS-W (by the maker of this project); SRK25ZS-W and SRK50ZS-W (by the
  author of mhi-ac-ctrl-esp32).
- **Reported working by other users:** the series SRK-ZS-W, SRK-ZS-S, SRK-ZS-WF, SRK-ZR-WF,
  SRF-ZS-W and SRC-ZS-S. Source: the list in
  [absalom-muc/MHI-AC-Ctrl](https://github.com/absalom-muc/MHI-AC-Ctrl).
- **Does not work:** SRK71ZEA-S1, SRK35ZC-S and the SRK-ZSPR-S series (except SRK63ZSPR-S),
  according to the same source.

Model not listed? Then it has not been tested.

## Repository layout

| Path | What |
|---|---|
| `atmico.yaml` | Core ESPHome config. This is what ESPHome Device Builder adopts. |
| `atmico.factory.yaml` | Factory firmware: the core plus Improv Serial, project info and HTTP updates. |
| `static/` | The setup wizard (plain HTML/CSS/JS, published with GitHub Pages). |
| `.github/workflows/` | Build the firmware, draft releases, publish the wizard and the update manifest. |
| `AGENTS.md` | Design decisions and their reasons (in Dutch). |

## Building it yourself

The config expects an ESP32-S3 with 5 V level shifting on the CNS lines: clock on GPIO21,
MOSI on GPIO48, MISO on GPIO34 (see `atmico.yaml`), and a 5-pin JST-XH cable in the order
`VIN`, clock, MOSI, MISO, `GND`. The CNS connector supplies 12 V on pin 1: check which wire
carries it before you plug anything in.

```bash
pip install esphome
esphome run atmico.factory.yaml --device /dev/ttyACM0
```

Opening the unit and connecting anything to it is at your own risk, and may affect the
manufacturer's warranty. Switch off the unit's circuit breaker first.

## Privacy

The module only talks to your own Home Assistant, and asks this project's GitHub Pages
site whether a firmware update is available. The wizard runs in your browser; your Wi-Fi
password goes to the module over the USB cable and nowhere else.

## License and credits

This repository uses a split license (see [LICENSE](LICENSE)):

- **Firmware config, workflows and test tools** (`atmico.yaml`, `atmico.factory.yaml`,
  `.github/`, `tester/`): Apache License 2.0 ([LICENSE-APACHE](LICENSE-APACHE)).
  Compiled firmware builds on [ESPHome](https://esphome.io) (MIT / GPLv3 C++ runtime),
  [hberntsen/mhi-ac-ctrl-esp32](https://github.com/hberntsen/mhi-ac-ctrl-esp32) (MIT) and
  the protocol work of [absalom-muc](https://github.com/absalom-muc/MHI-AC-Ctrl). Started
  from the [ESPHome project template](https://github.com/esphome/esphome-project-template).
- **Setup wizard, copy, illustrations and branding** (`static/`, excluding
  `static/lib/improv-serial/`): All Rights Reserved ([static/LICENSE](static/LICENSE)).
  The **Atmico** name and logo are not licensed for reuse.

Not affiliated with or endorsed by Mitsubishi Heavy Industries.

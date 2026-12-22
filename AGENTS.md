# Atmico — openbare site-repo

Deze repo is **OPENBAAR** en bevat alleen wat klanten mogen zien: de handleiding (`static/`,
geserveerd op https://dartoum.github.io/atmico/), de README, licenties en GitHub-issues.
Releases van deze repo bevatten alleen de firmware-bestanden (`*.factory.bin`, `*.ota.bin`,
`*.manifest.json`), nooit `.elf` of broncode.

## Besluit maker 2026-12-21: broncode dicht
Doel: niemand kan Atmico één-op-één namaken (firmware-config, eigen captive portal, zelftest,
tester, Homey-app). Daarom gesplitst:
- **`dartoum/atmico-firmware` (privé):** ESPHome-config, `components/`, `tester/`, build- en
  release-workflows, de uitgebreide AGENTS.md met alle besluiten en onderzoek. Bron van waarheid
  voor de firmware. Tot 2026-12-21 heette die repo `dartoum/atmico` en was hij openbaar.
- **`dartoum/atmico` (deze, openbaar):** dezelfde naam als vroeger, zodat
  `dartoum.github.io/atmico`, de update-URL in de firmware
  (`/firmware/atmico.manifest.json`) en issue-links blijven werken. Repo niet hernoemen.
- **`dartoum/atmico-homey` (privé):** Homey-app.

## Regels voor agents in deze repo
- Geen broncode, YAML, interne notities, onderzoek, testresultaten, IP-adressen, namen van
  het bordje of van HA-diensten hier zetten. Twijfel: hoort in `atmico-firmware`.
- Firmware komt hier alleen via `tools/publish-release.sh` in `atmico-firmware` (download uit
  de privé-release, zonder `.elf`, `release_url` herschreven naar deze repo). Een release maken
  is publiceren: alleen met akkoord van de maker.
- GPL: de firmware bevat ESPHome's GPLv3-runtime. `THIRD-PARTY-NOTICES.md` bevat het aanbod
  "broncode van de GPL-delen op verzoek via issues". Niet weghalen. Juridisch nog te toetsen
  (KvK-adviseur), **onbevestigd** of dit volstaat.
- Licentie: alles hier is All Rights Reserved (`LICENSE`, `static/LICENSE`).

## Handleiding (static/)
- `nl/index.html` en `en/index.html` delen `wizard.css`, `theme.js`, `lang.js` en hebben
  identieke sectie-id's (`#prepare`, `#install`, `#wifi`, `#pair`, `#test`, `#reset`, `#terms`).
  Elke tekstwijziging in beide bestanden doen. Entiteitnamen in HA blijven Nederlands.
- Thema: tokens van shadcn/ui "neutral" (licht/donker via `theme.js` + `data-theme`), systeemletter.
- Tekeningen: inline SVG met `.d-*`-klassen, één handeling per kader, `.frame.is-wrong` = "niet zo".
- Tekeningen alleen bij inbouwen en wifi; koppelen in HA en Homey zijn genummerde stappen.
- De sticker is op elke module gelijk (`atmico-xxxx`): nooit verwijzen naar een code op het label.
- Volgorde: airco dicht, dan pas stroom. Wifi, koppelen, testen en resetten nooit met open kap onder spanning.
- Regel "app komt binnenkort" bij Homey weghalen zodra de app live staat (ook in `README.md`).
- Lokaal bekijken: `.claude/launch.json` (python http.server op `static/`).
- Volledige achtergrond (besluiten, hardware, juridisch) staat in de AGENTS.md van
  `atmico-firmware`, niet hier.

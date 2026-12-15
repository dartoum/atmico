# open-airco

Goedkope wifi-module die bestaande airco's lokaal bedienbaar maakt in Apple Home,
Google Home en Alexa, via Matter. Eerste merk: MHI (Mitsubishi Heavy Industries), met
de TinyTronics Universal Air Conditioning Controller V1.4 (ESP32-S3).
Tot 2026-12-14 heette deze repo `mhi-ac-installer` (ESPHome voor HA-gebruikers); die
versie staat in de git-historie (laatste commit 8f9dd07) en als release 26.12.1.

Deze repo is OPENBAAR. Geen secrets, IP-adressen, domeinen, namen van HA-diensten of
andere persoonlijke gegevens committen. De eigen installatie van de maker staat in een
aparte privé-repo; daar komt de geteste MHI-kennis vandaan, maar niets persoonlijks.

## Werkregel: opzoeken, niet aannemen (maker, 2026-12-15)
Alles in dit project wordt opgezocht: in de broncode (esp-matter, connectedhomeip,
hberntsen), officiële documentatie (Apple, Google, CSA, Espressif) of een meting op het
bordje. Geen beweringen op eigen kennis of aannames. Lukt opzoeken niet, zeg dat dan en
markeer het als **onbevestigd**. Noem de bron bij elke bewering over gedrag van apps,
standaarden of hardware.

Onbevestigd, nog na te lopen (stand 2026-12-15):
- Waarom Apple Home het apparaat "Matter-accessoire" noemt en de schakelaars "Stopcontact".
  Sinds 2026-12-15 hebben de schakelaars een semantic tag (Common Number 0x07, 1 en 2) met
  label "Stil" en "Swing", zoals esp-matter examples/generic_switch. Home Assistant gebruikt
  zo'n label als naam (HA PR #191976). Apple Home doet het NIET: na opnieuw koppelen
  (2026-12-15, iOS van de maker) nog steeds "Stopcontact" en "Stopcontact 2". Wel toont Apple
  beide schakelaars als knoppen binnen de airco-tegel; de labels blijven voor HA. Werkt het niet, dan is de volgende optie een bridge-opbouw (aggregator plus
  bridged_node met NodeLabel); die kost drie losse accessoires en een ruimtekeuze per stuk.
  Wel bevestigd: Apple's lijst met ondersteunde Matter-typen (support.apple.com/102135,
  mei 2026) noemt airco's, stopcontacten, schakelaars en thermostaten, maar geen
  ventilatoren. Swing via FanControl-RockSetting is daarom waarschijnlijk niet zichtbaar
  in Apple Home; niet bouwen zonder test of bron.
- Of de Google Home Developer Console gratis is.
- Knopteksten in Apple Home, Google Home en HA op de installatiepagina.
- Temperatuur in een verwarmende binnenunit (de genoemde >50 °C) en het verwekings-
  punt van PLA; PETG is een besluit van de maker, niet onderbouwd met een meting.
Bevestigd op het bordje (2026-12-15): het rode lampje is GPIO14 en actief hoog (BOOT
indrukken gaf het snelle knipperpatroon, loslaten weer het patroon "alles goed").
Bevestigd in de broncode: het BLE-koppelvenster sluit na 900 s
(`CONFIG_CHIP_DISCOVERY_TIMEOUT_SECS=900`, standaard 15 min in CHIPDeviceConfig.h).

## Koers (besluit maker, 2026-12-14)
- Matter in plaats van ESPHome: werkt zonder Home Assistant met Apple, Google en Alexa.
  ESPHome-firmware en zijn release-workflows zijn verwijderd, niet naast Matter gehouden.
- Eigen firmware in ESP-IDF + esp-matter, niet via de ESPHome-Matter-component
  (DavidvtWout/esphome-matter): die was in 2026-12 experimenteel en de thermostaat
  zat in een niet-gemergde PR.
- Eén dongle (hetzelfde bordje) voor alle merken; per merk verschilt alleen de kabel
  (MHI: JST-XH 2,5 mm op de binnenste padrij; Mitsubishi Electric CN105 en Panasonic
  CN-CNT: JST-PA 2,0 mm, UART, vermoedelijk de buitenste padrij — nog bevestigen).
- Eén firmware voor alle merken (besluit 2026-12-14), vanaf het tweede merk: bij de
  installatie kiest de gebruiker het merk en het bordje onthoudt dat (NVS). Tot dan
  alleen MHI. Waarom het past: Matter neemt ~1,4 MB, de MHI-driver 11 KB; een
  UART-driver wordt naar verwachting even klein, binnen het OTA-slot van 1,875 MB.
  Eerder stond hier "één firmware per merk vanwege 4 MB"; dat bleek na meten niet nodig.
  Automatisch merk herkennen is mogelijk maar voegt weinig toe (de kabel verschilt toch).
- Diensten: elke Matter-controller, niet per dienst gebouwd. Testdoel: Apple Home,
  Google Home, Amazon Alexa, Home Assistant (Matter-integratie), Samsung SmartThings.
  Eén bordje kan tegelijk in meerdere zitten (multi-admin, CONFIG_MAX_FABRICS=5).
  HA via Matter toont meer dan de andere apps; de afteltimer blijft daar een
  HA-automatisering.
- Lamellen links-rechts, 3D auto, buitentemperatuur en energie: nog niet in Matter;
  pas na de eerste hardwaretest beslissen hoe (zie wat de apps tonen).
- Geen certificering (besluit maker, 2026-12-14): CSA-lidmaatschap ($7.500/jaar) plus
  $3.000 per product plus testlab is te duur voor verkoop via via. Dongles worden door de
  maker gesoldeerd, in een eigen behuizing gezet en kant-en-klaar geleverd; de klant
  steekt alleen de stekker in CNS en koppelt. Gevolgen: test-VID 0xFFF1 / PID 0x8000 en
  het test-DAC van esp-matter; Apple toont "niet-gecertificeerd" (wegklikken mag); Google
  Home wil een project in de Google Home Developer Console (kosten niet bevestigd; de $5
  van Device Access is iets anders). Niet "Matter" of het Matter-logo gebruiken in de
  communicatie. Later kan: samenwerken met een bedrijf met eigen VID, of zelf
  certificeren bij een paar honderd stuks per jaar; de firmware hoeft daarvoor niet om.
- Google-route: de klant maakt zelf een project aan in de Google Home Developer Console,
  met een stap-voor-stap-uitleg op de installatiepagina (na test in fase A1). Verworpen:
  de maker zet Gmail-adressen van klanten in zijn eigen project, want de maker bewaart
  geen persoonsgegevens van klanten (besluit 2026-12-14).
- Geen support (besluit maker, 2026-12-14): zoals bij een onderdeel van TinyTronics; de
  koper weet zelf wat hij ermee doet. Gevolgen: de installatiepagina moet zelfstandig te
  volgen zijn (geen "neem contact op" als oplossing), en er komt geen diagnose-op-afstand.
- Behuizing: altijd PETG (hittebestendiger dan PLA; in een verwarmende binnenunit kan het
  boven 50 °C worden). Niet onder de warmtewisselaar leggen (condens).
- Verworpen: aparte nieuwe repo naast de installer (maker wilde deze hergebruiken);
  een bordje met 8 MB flash (geen kant-en-klaar bordje met 12V-voeding en 5V-level-
  shifter; 4 MB is genoeg, ook voor meerdere merken in één firmware).

## Firmware (`firmware/`)
- Zie `firmware/README.md` voor bouwen. ESP-IDF v6.0.2, esp-matter master van
  2026-12-10 (6b625c6c), beide in `~/esp` bij de maker.
- Matter-apparaattype Room Air Conditioner (0x0072), endpoint 1: On/Off,
  Thermostat (features Auto + Heating + Cooling, ControlSequence 4,
  MinSetpointDeadBand 0) en Fan Control (Off/Low/Med/High/Auto, MultiSpeed met
  4 standen, Auto).
- Endpoint 2 en 3: On/Off Plug-in Unit als schakelaar voor "stille buitenunit" en
  "lamellen zwaaien". Gekozen omdat Matter daar geen veld voor heeft en elke app een
  schakelaar toont. Onbekend tot de test: welke naam de apps aan deze schakelaars geven
  (zonder label waarschijnlijk iets generieks; gebruiker kan hernoemen).
- Lagen: `main/` (Matter) kent alleen `components/ac_driver/include/ac_driver.h`.
  Een nieuw merk = een nieuwe component achter die header. De driver kies je bij het
  bouwen met `-DAC_DRIVER=mhi|sim` (CMake sluit de andere uit via EXCLUDE_COMPONENTS);
  bij het tweede echte merk wordt dat een keuze tijdens runtime (zie Koers).
- Herstel na een verloren commando: een schrijfactie zet de Matter-waarde meteen. Komt
  het commando nooit aan, dan zou de app de verkeerde stand houden (het ginkage-probleem).
  Daarom zet de firmware 15 s na de laatste schrijfactie eenmalig alles terug op de stand
  van de airco. Gevonden bij het ontwerpen van de storingsmodus, 2026-12-14.
- Naar Matter gaat alleen wat veranderde (bijgehouden in `s_reported`); bij de eerste
  stand, na een herstelronde en na een onderbreking gaat alles opnieuw.
- Verbindingsbewaking (`ac::connected()`: geldig frame in de laatste 30 s). Weg: kamer-
  temperatuur wordt null ("onbekend") en schrijfacties worden geweigerd, ook vóór de eerste
  stand van de airco. Lost gat 2 van hberntsen op voor alle apps, niet alleen HA.
  Daarvoor één toevoeging in de vendored core (`last_valid_frame_get()`, gemarkeerd
  `open-airco:`); bij een update van hberntsen opnieuw toevoegen.
- Upstream-check 2026-12-14: geen nieuwe commits sinds 1e33554041; de bugs uit hberntsen
  #32 (swing links-rechts, lamelbits) en #33 (glitchfilter niet aan) zitten in deze versie
  al opgelost.
- Testplan met vooraf vastgelegde slaagcriteria: `TESTPLAN.md` (fase A1 nep-airco netjes,
  A2 storingsmodus, B echte MHI). Oordeel via de app of een neutraal hulpmiddel (HA
  Matter-integratie, chip-tool), niet alleen onze log. Criteria alleen aanpassen in een
  aparte commit met reden.
- Nep-airco (`components/ac_sim`, build `-B build-sim -DAC_DRIVER=sim`, storingsmodus
  met `-DAC_SIM_CHAOS=ON` in `build-sim-storing`): om alle
  Matter-diensten te testen zonder een airco open te maken. Bevestigt commando's na
  1 s, negeert ze zonder actieve modus (zoals MHI), zet <18 °C buiten verwarmen op 18,
  kamertemperatuur kruipt 0,1 °C per 10 s naar het setpoint (uit: naar 20 °C).
  Reden (maker, 2026-12-14): alle airco's hebben al een ESPHome-dongle; die niet via
  OTA ombouwen naar Matter, want de partitietabel verschilt en een mislukte update
  kan alleen via USB hersteld worden (airco open). `ac_driver.h` is
  C++17; de MHI-core van hberntsen is C++20 en blijft achter die header.
- MHI-core: vier bestanden ongewijzigd uit hberntsen/mhi-ac-ctrl-esp32, commit
  1e33554041 (MIT, LICENSE in de map). Pins: SCK 21, MOSI 48, MISO 34,
  `use_long_frame: true`.
- Naar Matter gaat alleen wat de airco terugmeldt (`ac::poll`, elke 100 ms),
  via `attribute::report` (roept geen schrijf-callbacks aan, dus geen echo).
  Schrijven vanuit Matter gaat via PRE_UPDATE naar `ac::set_*`.
- Keuzes in de vertaling:
  - Eén setpoint op de airco; Matter's verwarm- en koelsetpoint tonen dezelfde waarde.
    Grenzen 18-30 °C. Buiten verwarmen zet de driver een setpoint onder 18 op 18
    (zoals hberntsens ESPHome-component).
  - Auto: Matter vraagt twee setpoints met een dode band; die band staat op 0, zodat
    beide het ene MHI-setpoint spiegelen. Zet een app in auto een bereik (bijv. 20-24),
    dan wint de laatst geschreven waarde en meldt de firmware daarna beide gelijk.
    Hoe de apps dat tonen, is nog niet getest.
  - Ventilator: Low=stand 1, Medium=2, High=4, Auto=auto; stand 3 via SpeedSetting.
    FanMode Off wordt genegeerd (uit gaat via aan/uit).
- Actieve modus: aan zodra het bordje minstens één fabric heeft (gekoppeld), anders
  luistert het alleen mee. Dit vervangt de ESPHome-regel "aan zolang HA verbonden is,
  uit na 15 min zonder HA". Open vraag: willen we die terugval (airco uit als niemand
  meer verbonden is) bij Matter ook? Nu niet.
- Geen devkit-HAL (`device_hal/device/hollow`): de S3-devkit-HAL zet een LED op GPIO48,
  dat is MOSI. Lampje en knop zitten daarom in `main/status.cpp`: lampje GPIO14 (dezelfde
  pin als ESPHome's status_led), BOOT-knop GPIO0 10 s = fabrieksreset (wist koppelingen en
  wifi, niet de fctry-partitie). Patronen: langzaam = niet gekoppeld, snel = geen wifi,
  2 flitsen = geen airco, 3 flitsen = geen fabrieksgegevens, uit = goed (besluit maker
  2026-12-15; zelfde als ESPHome's status_led, dat "stay off otherwise" doet). Actief hoog, bevestigd op het bordje 2026-12-15.
- Fabrieksgegevens per dongle (fctry-partitie op 0x3E0000): eigen koppelcode
  (passcode + discriminator), vendor-naam "open-airco", productnaam, serienummer.
  Maken met `firmware/tools/nieuw-apparaat.sh <serienr> [-p poort]` (esp-matter-mfg-tool);
  uitvoer in `firmware/apparaten/` (gitignored: koppelcodes) met QR, sticker.html en
  register.csv. Het register is de enige plek om een verloren sticker terug te vinden:
  back-up maken, nooit committen. Zonder fctry start de firmware wel, maar meldt dat en
  knippert 3 keer. Het koppelvenster (BLE) gaat na 15 min dicht (esp-matter-standaard);
  stroom eraf en erop opent het weer.
- Gemeten 2026-12-14 (met auto en de twee schakelaars): binary 1,43 MB in een
  OTA-slot van 1,875 MB (24% vrij), DIRAM ~51%. Partities = esp-matter light-voorbeeld (4 MB, twee OTA-slots).
- NIET getest: niets op hardware. Volgende stap (bordjes besteld 2026-12-14):
  1. Volg TESTPLAN.md. Sim-build op een los bordje via USB; koppelen met Apple Home, Google Home, Alexa,
     HA en SmartThings (eerst `tools/nieuw-apparaat.sh` voor een koppelcode, test-VID 0xFFF1).
     Noteren hoe elke app modi, auto, ventilator en de twee schakelaars toont.
     HA draait als Container (geen add-ons): voor de Matter-integratie is een aparte
     python-matter-server-container nodig.
  2. Pas daarna één airco openmaken en de dongle wisselen voor de MHI-build: lezen,
     setpoint, modus, ventilator, stil, swing en frame-fouten.
- Twee bekende gaten in hberntsen blijven: (1) een commando geldt als verstuurd zodra er
  een geldig frame van de airco binnenkomt, zonder controle dat het is toegepast;
  (2) valt SPI weg, dan blijft de laatste stand staan (+1 frame-fout per 10 s,
  "No SPI clock"). Matter heeft nog geen bewaking op frame-fouten.

## Hardware (getest bij de maker, SRK35ZS-W)
- Bordje: TinyTronics Universal Air Conditioning Controller V1.4 (SKU UNIAIRCON,
  ESP32-S3, 4 MB flash, 5-24 V in, 5V-level-shifter).
- Binnenste rij van 5 pads: `VIN (5-24V DC)`, `21`, `48`, `34`, `GND`
  = VIN, SCK, MOSI, MISO, GND. De buitenste rij van 4 is voor een ander merk.
- CNS-poort op de MHI-print (5-polig, JST-XH): pin 1 = +12V, dan SCL, MOSI, MISO, GND.
  Dat komt één-op-één overeen met de padvolgorde.
- Grootste installatierisico: een DuPont-stekker past twee kanten op (12V op GND).
  Plan: een JST-XH-header met nok op het bordje (2,50 mm tegen 2,54 mm pads; over 5 pinnen
  0,16 mm, eerst proberen) plus een kabel met XH aan beide kanten.
- SB1 (extra 2,2 kΩ pull-up op MISO): volgens TinyTronics meestal niet nodig. Bij de maker
  werkt een SRK35ZS-W met SB1 open (0 frame-fouten, setpoint binnen 0,5 s bevestigd).
  Standaard open laten; de zelftest moet aangeven wanneer SB1 alsnog nodig is.
- Testen vóór verzenden (als de maker soldeert): geen kortsluiting tussen naburige pinnen,
  voeden via de header met 12V uit een labvoeding (niet USB), opstarten en wifi.
- Volgorde (besluit 2026-12-14): eerst MHI volledig op hardware (koppelen, alle
  diensten, bediening), pas daarna een tweede merk; wie het eerst een testadres heeft.
  Kandidaten: Mitsubishi Electric via CN105 (5V-UART 2400/9600 8E1; pins 1=12V meestal
  ongebruikt, 2=GND, 3=5V, 4=TX van de airco, 5=RX naar de airco; testadres: ouders van
  de maker, typenummer nog opvragen) en Panasonic via CN-CNT (5V-UART; oudere variant
  CN-CNT, nieuwere CN-WLAN met ander protocol; bron DomiStyle/esphome-panasonic-ac).
  Licentie nakijken vóór overnemen: ESPHome-C++ is vermoedelijk GPLv3 (botst met
  Apache-2.0); dan zelf schrijven naar het protocol.

## Zelftest (nog te bouwen)
Een MISO-probleem geeft geen frame-fouten, maar genegeerde commando's. Test daarom:
setpoint +1 °C zonder de airco aan te zetten, wachten tot de airco het terugmeldt
(max ~15 s), terugzetten. Lukt dat niet terwijl lezen wel werkt: MISO-spanning meten en
eventueel SB1 dichtsolderen.

## Installatiepagina (static/, GitHub Pages)
Sinds 2026-12-14 voor de Matter-dongle: start, voorwaarden, inbouwen, koppelen (per app
in een uitklapper: Apple, Google, HA, overige), controleren (met lampje en reset). Geen
software-installatie meer: de dongle komt geflasht. Wifi gaat via de app tijdens het
koppelen. `publish-pages.yml` haalt geen releases meer op (de oude ESPHome-binaries
staan dus niet meer op Pages; de GitHub-releases 26.12.x zelf bestaan nog).
Knopteksten per app zijn nog niet gecontroleerd (fase A1). Een merkkeuze komt erbij bij
het tweede merk. Wat uit de ESPHome-tijd blijft gelden:
- Eén stap per scherm, stap in de URL (`#stap-3`), zonder JS alle stappen onder elkaar.
- Voorwaarden-stap met losse, concrete verklaringen om af te vinken plus link naar de
  volledige tekst; "Akkoord, verder" blijft klikbaar (GOV.UK/Vercel), foutsamenvatting
  met focus. Akkoord in localStorage (`open-airco-voorwaarden`, versie 3).
- Illustraties in IKEA-stijl: lijntekeningen, één handeling per kader, "niet zo"-kader
  (`.frame.is-wrong`), gebaseerd op eigen foto's van de maker.
- Tokens als CSS-variabelen bovenin `wizard.css`, licht/donker via `prefers-color-scheme`,
  systeemletter (geen webfont).
- Privacyregel op het startscherm. Geen externe scripts meer (ESP Web Tools is weg).
- Lokaal bekijken: `.claude/launch.json` (python http.server op static/).

## Licentie en naam
- Apache-2.0 (uit het template). hberntsens core is MIT; dat past.
- Geen "TinyTronics"- of Mitsubishi-logo's gebruiken op een manier die suggereert dat het
  hun product is.

## Open punten
- Firmware-updates moeten ondertekend zijn (secure boot / gesigneerde OTA-images); de
  sleutel offline, nooit in de repo. Anders kan wie het GitHub-account overneemt alle
  dongles overnemen.
- SB1-standaard voor productie kiezen. Bij de maker: airco-1 en -3 dicht, airco-2 open,
  alle drie stabiel met hberntsen. Voorlopige voorkeur: dicht.
- Lijst met geteste typenummers bijhouden; vóór levering het typenummer vragen.
- Multi-split: een klant kan in een app de ene unit op verwarmen en de andere op koelen
  zetten (foutcode op de buitenunit). De installatiepagina waarschuwt (stap 4); nog
  onderzoeken of de firmware het kan voorkomen.
- Google-uitleg op de installatiepagina na fase A1 (nu: "nog niet beschikbaar").
  De pagina verwijst verder nergens meer naar de maker, behalve bij een dongle zonder
  fabrieksgegevens (3 flitsen): dat is een productiefout, dus terugleveren.
- Risico: Apple/Google kunnen ongecertificeerde apparaten strenger gaan weren; Google
  schrijft al dat een test-VID niet in consumentenproducten hoort. Vooraf melden aan kopers.
- CE/RED/GPSR en aansprakelijkheid (bewust later; zie git-historie voor de eerdere notities).
- CI-build voor de Matter-firmware (de oude ESPHome-workflows zijn weg; nu alleen lokaal).
- Firmware-updates zonder USB (punt 4 van 2026-12-14): met een test-VID doen Apple en
  Google geen updates; de dongle moet ze zelf ophalen (bijv. van GitHub-releases).

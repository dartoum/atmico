# Atmico (voorheen open-airco)

Browser-installatie en stap-voor-stap-wizard voor ESPHome op MHI-airco's
(Mitsubishi Heavy Industries), met een ESP32-S3-module op de CNS-poort.
Aangemaakt op 2026-12-11 vanuit `esphome/esphome-project-template`.
Hernoemd naar **Atmico** op 2026-12-17 (vóór uitlevering van klantbordjes; geen conflicten
gevonden in smart home, HVAC, Homey App Store of GitHub; BOIP/EUIPO nog onbevestigd).

## Werkregel (maker, 2026-12-15)
Alles opzoeken, geen aannames en niet alleen op eigen kennis werken. Elke bewering over
een app, bibliotheek, hardware of regelgeving krijgt een bron, of heet expliciet
**onbevestigd**.

## Koersbesluit 2026-12-15: terug naar ESPHome
Op 2026-12-14 is de repo omgebouwd naar eigen Matter-firmware (ESP-IDF + esp-matter);
op 2026-12-15 is dat teruggedraaid. Het Matter-werk staat alleen nog in de git-historie
(commits 30b9ca7 t/m 811b14a).
- Doelgroep: mensen met Home Assistant die niet willen solderen. Er is vraag: Nodo-Shop
  verkoopt alleen een kit (ESP8266, Wemos los, zelf solderen); de officiële MHI WF-RAC
  kost rond €162. Een kant-en-klare dongle (stekker erin) is er nog niet.
- Waarom niet Matter: zonder certificering een test-VID, en Google schrijft dat een
  test-VID niet in een consumentenapparaat mag; Apple toont extra's alleen als
  "Stopcontact"; minder functies dan ESPHome in HA. Buitenshuis bedienen vraagt bij
  élke lokale oplossing iets thuis (HomePod/Apple TV, Nest-hub, of HA plus Home
  Assistant Cloud of een eigen tunnel), dus dat was geen argument voor of tegen.
- Verkoop: de maker soldeert, flasht en zet de dongle in een PETG-behuizing; kant-en-klaar
  geleverd, via via. Geen support (je koopt het en zoekt het zelf uit).
  Geen persoonsgegevens van klanten opslaan.
- Juridisch (onderzocht 2026-12-15, niet afgerond): wie het eindproduct op de markt
  brengt is fabrikant onder de RED en maakt een eigen conformiteitsverklaring; de
  CE-markering van de module is niet genoeg (In Compliance Magazine; RED bijlage I: de
  amateuruitzondering geldt alleen voor radioamateurs). CRA: meldplicht sinds
  2026-09-11, volledige eisen vanaf 2027-12-11. Wettelijke garantie is bij verkoop door
  een handelaar aan consumenten niet uit te sluiten (ACM); waar "via via" ophoudt en
  handelaar begint is niet gevonden. Behuizing: vlamvertraging (UL94) van PETG nog
  opzoeken, want het zit in een apparaat met 230 V.
- Lessen uit de Matter-periode die blijven gelden: lampje uit als alles goed is (bevestigd:
  GPIO14 is actief hoog); een nep-airco met storingsmodus is de manier om zonder airco te
  testen; testcriteria vooraf vastleggen en meten in de app zelf, niet alleen in de log.

Deze repo is OPENBAAR. Geen secrets, IP-adressen, domeinen, namen van HA-diensten of
andere persoonlijke gegevens committen. De eigen installatie van de maker staat in een
aparte privé-repo; die is de bron van de geteste config, maar wordt hier niet gekopieerd
met persoonlijke extra's (zoals regelen op een externe thermostaat).

## Doel
Iemand met Home Assistant krijgt een kant-en-klare dongle (met behuizing en kabel).
Besluit 2026-12-15: de maker soldeert, flasht en test elk dongle vóór verzending (de test
vraagt firmware op het bordje). De klant flasht niet: de wizard stelt alleen wifi in via
Improv Serial (`improv_serial` in de firmware). Eerst via ESP Web Tools; dat venster is
alleen Engels, zonder i18n (src/install-dialog.ts, v10.5.2), en zijn "Skip" na het
verbinden verwarde. Sinds 2026-12-15 eigen schermen (zie Wizard-pagina). Updates gaan
daarna via de update-entiteit in HA.
Waarom het eerst anders was: het ESPHome-projecttemplate is gebouwd rond flashen in de
browser, en toen stond nog niet vast dat de maker soldeert en verkoopt.
Stappen nu: voorwaarden, wifi (laptop), inbouwen, toevoegen aan HA, controleren. Geen
helpdesk; fouten melden kan via GitHub-issues. Lampje: ESPHome's status_led knippert
langzaam bij een waarschuwing, ook zolang er geen HA-verbinding is, dus tot stap 4.
Oude opzet (klant flashte zelf):
1. Installeren: ESP Web Tools flasht de firmware (alleen Chrome/Edge op desktop; Safari
   en iPhone hebben geen Web Serial).
2. Wifi: `improv_serial` vraagt in dezelfde stap om netwerk en wachtwoord.
3. Inbouwen: stroom eraf via de groep, CNS-poort vinden, stekker erin (foto's per stap).
4. Koppelen: HA vindt het apparaat; de api-sleutel stelt HA in bij het koppelen.
5. Zelftest: verbinding met de airco OK, en bediening werkt (setpoint-test, zie onder).

Eerste stap is een pilot van 2-3 sets voor bekenden met een MHI, niet te koop.
Doel van de pilot: de wizard testen met echte gebruikers.

## Gekozen aanpak
- Hosting: GitHub Pages uit deze repo (de workflows van het template bouwen de firmware
  en publiceren de pagina). HTTPS is verplicht voor Web Serial; Pages geeft dat.
  Later eventueel een eigen subdomein via een CNAME, zonder verder iets te veranderen.
- Eén firmware voor alle bordjes: `name_add_mac_suffix: true`, geen secrets in de
  firmware, `project` + `dashboard_import` voor adoptie in HA/ESPHome Device Builder.
- Licentie (gesplitst op 2026-12-17, zie `LICENSE`): firmware-config (`atmico*.yaml`),
  workflows en `tester/` zijn Apache-2.0 (`LICENSE-APACHE`; hberntsen is MIT, ESPHome's
  C++-runtime is GPLv3). De setup-wizard (`static/`, m.u.v. `static/lib/improv-serial/`
  dat Apache-2.0 blijft), eigen teksten, illustraties, foto's en de naam/het logo Atmico
  zijn All Rights Reserved (`static/LICENSE`).
- Naam en teksten: geen merknamen of logo's van de leverancier van het bordje of van
  Mitsubishi gebruiken op een manier die suggereert dat het hun product is.
- Besluit maker 2026-12-16: merk en type van het bordje noemen we in deze repo niet (ook niet
  in code-opmerkingen); hier heet het "het bordje" of "ESP32-S3-module". Die details staan in
  de privé-aantekeningen van de maker. Oude commits bevatten de naam nog (bewust niet
  herschreven).

## Hardware (getest bij de maker, SRK35ZS-W)
- Bordje: ESP32-S3-module met een niveau-omzetter (3,3V/5V) op de CNS-lijnen.
- Binnenste rij van 5 pads: `VIN (5-24V DC)`, `21`, `48`, `34`, `GND`
  = VIN, SCK, MOSI, MISO, GND. De buitenste rij van 4 is voor een ander merk.
- CNS-poort op de MHI-print (5-polig, JST-XH): pin 1 = +12V, dan SCL, MOSI, MISO, GND.
  Dat komt één-op-één overeen met de padvolgorde.
- Grootste installatierisico: een DuPont-stekker past twee kanten op (12V op GND).
  Plan: een JST-XH-header met nok op het bordje (2,50 mm tegen 2,54 mm pads; over 5 pinnen
  0,16 mm, eerst proberen) plus een kabel met XH aan beide kanten.
- SB1 (extra 2,2 kΩ pull-up op MISO): volgens de leverancier meestal niet nodig. Bij de maker
  werkt een SRK35ZS-W met SB1 open (0 frame-fouten, setpoint binnen 0,5 s bevestigd).
  Standaard open laten; de zelftest moet aangeven wanneer SB1 alsnog nodig is.
- Testen vóór verzenden (als de maker soldeert): geen kortsluiting tussen naburige pinnen,
  voeden via de header met 12V uit een labvoeding (niet USB), opstarten en wifi.

## Firmware (overnemen uit de geteste privé-config)
- Component: `github://hberntsen/mhi-ac-ctrl-esp32@1e33554041391d5c63a1c46a5d4537e2c83da2e5`
  (master van 2026-11-02, bewust vastgezet). Vereist `framework: esp-idf`.
- `MhiAcCtrl`: mosi GPIO48, miso GPIO34, sclk GPIO21, `use_long_frame: true`.
- `status_led` op GPIO14 (uit = alles goed).
- Actieve modus: aan bij `on_client_connected` zodra een client states subscribet
  (`api.connected: state_subscription_only: true`, zodat `esphome logs` niet telt);
  uit via een script na 15 min zonder HA. Zonder actieve modus zet de airco zichzelf
  ~5 min later uit; de afstandsbediening blijft werken.
- Entiteiten: climate, lamellen op-neer en links-rechts, actieve modus, stille buitenunit,
  ontdooien, frame-fouten (throttle 1 min), buitentemperatuur, vermogen, energieverbruik.
- Geen `web_server`: die gaf iedereen op de wifi bediening zonder wachtwoord.
- Twee bekende gaten in hberntsen: (1) een commando geldt als verstuurd zodra er een
  geldig frame van de airco binnenkomt, zonder controle dat het is toegepast; (2) valt
  SPI weg, dan blijft de laatste stand staan (wel +1 frame-fout per 10 s, "No SPI clock").
  Zonder airco aangesloten is "No SPI clock detected" elke 10 s normaal.
- Meetlat: frame-fouten onder ~10 per dag.

## Zelftest (gebouwd en getest 2026-12-17)
Een MISO-probleem geeft geen frame-fouten, maar genegeerde commando's. In `atmico.yaml`
staan nu een knop `Zelftest` (`self_test_button`) en een tekstsensor `Zelftest resultaat`
(`self_test_result`), beide `entity_category: diagnostic`, gekoppeld aan `script: self_test`
(`mode: single`). De test controleert `has_received_data()` en `active_mode_get()`, wijzigt
alleen `target_temperature` (+1 °C, of −1 °C bij 30 °C) zonder de airco aan te zetten, wacht
max. 15 s op echte terugmelding via MOSI, zet terug en telt nieuwe fouten rechtstreeks via
`mhi_ac::frame_errors_get()` (zonder de 1-minuut throttle van de sensor).
Getest in Home Assistant tegen de 5V Arduino Nano nep-airco: normaal (`OK (0.1 s, 0 frame-fouten)`),
actieve modus uit (`Mislukt: zet Actieve modus eerst aan`), MISO genegeerd (`Mislukt: geen reactie
op commando (MISO/SB1)` bij 0 fouten), en foute checksum (`Mislukt: frame-fouten (+594)`).
Bij een MISO/SB1-melding op een echte airco: MISO-spanning meten en eventueel SB1 dichtsolderen.

## Open punten
- Is het bordje zelf CE-gemarkeerd? Bepaalt of verkoop van gesoldeerde bordjes haalbaar is
  (RED/GPSR). Navragen bij de leverancier, daarna KvK-adviseur.
- Andere merken (bijv. Mitsubishi Electric via CN105, ESPHome-component
  `mitsubishi_cn105`) vallen buiten deze repo tot er vraag naar is.

## Homey (gepland, 2026-12-17)
Wens maker: de dongle moet ook naadloos werken met Homey (Pro / Self-Hosted Server), met
dezelfde functionaliteit als in Home Assistant, via een eigen Homey-app (SDK v3, Node.js) in
een **aparte privé-repo** (`atmico-homey`, All Rights Reserved).
- Zelfde ESPHome-firmware (`atmico.yaml`): Homey-app ontdekt de dongle via mDNS
  (`_esphomelib._tcp`, filter op `Atmico.mhi` / `atmico-*`) en praat lokaal via de ESPHome
  Native API (`@2colors/esphome-native-api`, bron: `homey.app` / `npmjs.com`).
- Ontwikkelen en live testen zonder eigen Homey Pro kan via **Homey Self-Hosted Server**
  (`ghcr.io/athombv/homey-shs`, 30 dagen gratis proef zonder creditcard, ondersteunt LAN en
  `homey app run`; daarna betaald abonnement of licentie, bron: `homey.app`). Proefmaand pas
  starten zodra de basis van `atmico-homey` staat.
- Nog uit te zoeken (onbevestigd): (1) of `@2colors/esphome-native-api` automatische
  Noise-sleutelprovisioning (`NoiseEncryptionSetKeyRequest`) ondersteunt voor lege
  `api: encryption:`; (2) of de ESPHome `update`-entiteit via de client aanstuurbaar is voor
  firmware-updates vanuit Homey.
- Wizard (`static/`) te zijner tijd uitbreiden met een Homey-route bij stap 1, 4 en 5.

## Firmware in deze repo
- `atmico.yaml` = kern die HA/Device Builder adopteert; `atmico.factory.yaml` = wat de
  pagina flasht (improv_serial, project, dashboard_import, update via http_request).
  Manifest: `firmware/atmico.manifest.json` (geen combined-name, één chip).
- `api: encryption:` zonder sleutel: HA stelt hem in bij het koppelen. OTA-encryptie
  is daarom niet verplicht gemaakt in de firmware (er is bij het bouwen geen sleutel).
- Bewust weggelaten t.o.v. het template: `esp32_improv` (BLE, `authorizer: none`) — wifi
  gaat via improv_serial; scheelt een open provisioning-kanaal.
- Fallback-hotspot (`wifi: ap:`) staat open, zoals in het template. Afweging voor later:
  herstelroute voor leken tegen een open AP zodra wifi een minuut wegvalt.

## Eisen voor de wizard (maker, 2026-12-11)
- Vóór het flashen een verplichte stap "voorwaarden en eigen risico" die de gebruiker
  actief accepteert: zelf verantwoordelijk, Home Assistant moet al draaien, enz.
  Uitwerking: geen lap tekst met één vinkje, maar losse, concrete verklaringen om af te
  vinken (ik heb HA; ik kan de groep van de airco uitschakelen; ik begrijp dat de
  fabrieksgarantie kan vervallen; eigen risico), plus een link naar de volledige tekst.
  Installeren kan pas na accepteren (zie Wizard-pagina voor de uitvoering).
- Juridisch nog te toetsen (KvK-adviseur, samen met de CE-vraag): een disclaimer beperkt
  aansprakelijkheid niet onbeperkt (bijv. niet bij opzet of grove schuld, en
  productaansprakelijkheid is niet uit te sluiten). Niet presenteren als "volledig gedekt".
- Illustraties in IKEA-stijl: eenvoudige lijntekeningen, één handeling per plaatje,
  weinig of geen tekst erin, waarschuwingen met een duidelijk "niet zo"-plaatje (bijv.
  stekker verkeerd om). Gebaseerd op eigen foto's van de maker zodat ze kloppen met
  de echte print en het echte bordje.

## Wizard-pagina (static/)
- `index.html` + `wizard.css` + `wizard.js`, gewone HTML (Jekyll kopieert die ongewijzigd).
  Alle stijlwaarden staan als tokens (CSS-variabelen) bovenin `wizard.css`, met licht en
  donker via `prefers-color-scheme`.
- Stijl (2026-12-15, maker vond de oude "bouwplaat" te speels en te bold): de tokens van
  het shadcn/ui-thema "neutral" (ui.shadcn.com/docs/theming), in gewone CSS. shadcn zelf is
  React + Tailwind; voor één statische pagina zonder build te zwaar. Primaire knop zwart
  (donker: wit), randen 1px, radius 0,625rem, gewicht 500/600. Muted-tekst iets donkerder
  dan shadcn (0,47 i.p.v. 0,556) voor 4,5:1. Eén accent (blauw) alleen in de tekeningen.
  Systeemletter bewust (geen webfont: privacy, snel, ook op slechte wifi bij de airco).
- Licht/donker (wens maker, 2026-12-15): ronde knop rechtsonder (`theme.js`), maan in licht,
  zon in donker (icoon toont waar je heen gaat), toegankelijke naam per taal. Standaard
  volgt het systeem; een klik zet `data-theme` op `<html>` en onthoudt dat in localStorage
  (`atmico-thema`). Een inline script in de head zet het vóór het tekenen (geen flits).
  Donkere tokens staan daarom twee keer in `wizard.css` (media query en `[data-theme]`):
  bij wijzigen beide aanpassen.
- Eén stap per scherm; de stap staat in de URL (`#stap-3`), zodat je op de telefoon verder
  kunt en de terugknop werkt. JS haalt de sectie-id's weg (anders springt de browser naar
  het anker, voorbij de voortgang); zonder JS staan alle stappen onder elkaar.
- Per stap een contextregel (geen kaart: een omlijnd vlak las als knop of status): stap 2 op de laptop (Web Serial), stap 3 bij de airco (eerst
  doorlezen; apparaat vrij te kiezen, telefoon is een optie, geen eis). Stap 2 noemt het
  adres van stap 3 voor wie op de telefoon verder wil.
- Voorwaarden: "Akkoord, verder" blijft klikbaar (GOV.UK/Vercel: geen vooraf
  uitgeschakelde knop). Ontbreekt een vinkje: foutsamenvatting met focus, en per vinkje
  "Nog niet aangevinkt". Akkoord staat in localStorage (`atmico-voorwaarden`, versie 3 sinds 2026-12-15: alleen
  nog HA, groep uit, eigen risico; garantie en geen helpdesk staan wel in de volledige
  voorwaarden);
  `#stap-2` zonder akkoord stuurt terug naar stap 1. Bij een inhoudelijke wijziging van de
  voorwaarden de versie ophogen.
- Tekeningen: inline SVG met klassen `.d-*` (kleur via tokens), één handeling per kader,
  `.frame.is-wrong` voor "niet zo". Nu schematisch getekend; bijwerken naar de echte
  print en stekker zodra er foto's zijn. Elke stap heeft "Lukt het niet?" met hulp per stap.
- Wifi-stap (2026-12-15): eigen schermen in `wifi.js` op `@improv-wifi/serial-sdk` 3.1.1
  (Apache-2.0), meegeleverd in `static/lib/improv-serial/` uit `npm pack`; enige wijziging:
  `.js` aan de imports. Map heet `lib` (niet `vendor`, Jekyll-uitsluitrisico). Geen CDN meer.
  Flow: Module zoeken (requestPort, open, `initialize`; het S3 herstart bij openen) →
  netwerklijst (`scan`, sterkste eerst, "zwak signaal" onder -75 dBm, "Ander netwerk") →
  wachtwoord → `provision`; foutcodes `UNABLE_TO_CONNECT`/`TIMEOUT` krijgen eigen tekst.
  SSID's alleen via `textContent` (XSS). Bij updaten van de SDK: zelfde `npm pack`, imports
  opnieuw van `.js` voorzien.
- Talen (2026-12-15, maker verwacht Engelstalige kopers): `nl/index.html` en
  `en/index.html`, delen css/js. `index.html` is een taalkeuzescherm (wens maker: eerst de
  taal kiezen). W3C i18n en NN/g raden een verplicht keuzescherm af en adviseren de taal van
  de browser als standaard; compromis: één keer kiezen, de browsertaal staat bovenaan als
  primaire knop, keuze in localStorage (`atmico-taal`), daarna stuurt `/` meteen door
  met de stap uit de URL (`/#stap-3` → `/nl/#stap-3`). De wizard slaat de taal ook op bij
  openen, dus de taalwissel rechtsboven telt als nieuwe keuze. Scripts kiezen tekst op `<html lang>`. Taalkeuze rechts
  in de kop als link in de eigen taal ("English"/"Nederlands", geen vlag), houdt `#stap-N`
  vast; `hreflang`-links in de head. Elke tekstwijziging in beide bestanden doen.
  Entiteitnamen in HA blijven Nederlands (firmware); de Engelse pagina noemt ze met
  vertaling erbij.
- Privacy: korte regel op het startscherm (wachtwoord via de kabel, alleen eigen HA, maker
  ontvangt niets). De volledige voorwaarden noemen GitHub (IP-adres).
- Projectnaam `Atmico.mhi` (ESPHome eist een punt; voorheen `MHI-airco.module`). Niet meer
  wijzigen zodra er bordjes in gebruik zijn.
- Lokaal bekijken: `.claude/launch.json` (python http.server op static/).
- Nog te controleren bij de pilot: teksten in HA bij het koppelen, en of HA de api-sleutel
  instelt zonder handeling van de gebruiker. Mogelijk later: QR-code naar stap 3.

## Volgende stappen
1. ~~Template-checklist en één ESP32-S3-config~~ (gedaan 2026-12-11). Pages staat op
   "GitHub Actions"; eerste release 26.12.1 gepubliceerd, wizard live op
   https://dartoum.github.io/atmico/ (voorheen open-airco). Nieuwe release: concept nakijken (notes
   komen in het manifest), dan Actions → Release.
2. ~~Wizard-pagina~~ (eerste versie 2026-12-11) en ~~zelftest~~ (2026-12-17). Open:
   tekeningen op foto's baseren.
3. Testen met een nog niet ingebouwd bordje (airco-3 bij de maker), daarna aan de airco.

## Werkende modellen (startscherm, 2026-12-15)
Bronnen: README hberntsen/mhi-ac-ctrl-esp32 (officieel getest: SRK25ZS-W, SRK50ZS-W, 2022)
en README absalom-muc/MHI-AC-Ctrl (gebruikersmeldingen; daar ook de lijst "Unsupported").
SRK35ZS-W is door de maker getest. Lijst bijwerken als die READMEs veranderen.
Web Serial: Chrome/Edge, Firefox vanaf 151; Safari niet (caniuse.com/web-serial).
Het bordje heeft USB-C; er zit geen kabel bij. Besluit maker 2026-12-15: er gaat
geen USB-kabel in de doos; de koper gebruikt een eigen kabel (staat bij "Wat je nodig hebt").

## Testopstelling: tweede bordje als nep-airco (2026-12-16)
**Update 2026-12-16: verlaten, nep-airco wordt een 5V Arduino Nano (ATmega328P, USB-C, CH340G).**
Gemeten met `tester/nep-airco` (ESP-IDF) op een tweede bordje: de dongle telt 272-281
klokflanken per frame in plaats van 264, bij 78 kHz en bij 16 kHz. Met een vaste MOSI kwam
264 soms wel voor. Oorzaak volgens het schema: aan de 5V-kant trekt alleen een 10k-pull-up
(MOSFET-omzetter Q3) de klok omhoog; de datalijnen storen die slappe flank. Een extra 1k-pull-up
naar 5V helpt NIET: met R18 (510 Ω) in de pull-down wordt laag dan ~1,9 V (ESP32-S3 VIL max
0,825 V). Een 5V-Nano stuurt alle lijnen hard, zoals een echte airco, test ook de niveau-omzetters
van de dongle en geeft het tweede bordje vrij als dongle. `tester/nep-airco` is vervangen
door een Arduino Nano-sketch (`nep-airco.ino` + `README.md`, bouwen/flashen via `arduino-cli`,
incl. seriële storingsmodus; pinnen GND/D2/D3/D4 naast elkaar voor 5/4/3/2 zonder kruisen).
Doel: elke dongle vóór verzending testen zonder echte airco. Er bestaat geen MHI-emulator
(GitHub-zoektocht leeg); MHI-AC-Trace is alleen een meeluisteraar.
- Schema van het bordje (download van de leverancier, niet in deze repo; vindplaats in de
  privé-aantekeningen): CLK (IO21, via 510 Ω), IO48 en IO34 lopen elk via een AO3400A-mosfet
  met 10k pull-up naar 3,3V en naar 5V. Dat is een bidirectionele niveau-omzetter (beide
  kanten kunnen laag trekken), dus een tweede bordje kan de klok en MOSI ook naar buiten sturen.
  Header H3: 1 VIN, 2 CLK, 3 IO48, 4 IO34, 5 GND. SB1 = extra 2,2k pull-up op IO34-5V-kant.
- Aansluiten: 2↔2, 3↔3, 4↔4, 5↔5; VIN (1) niet verbinden als beide via USB stroom krijgen.
- Protocol (absalom-muc/MHI-AC-Trace SPI.md, ZS-S): airco is master, SPI mode 3 (CPOL=1,
  CPHA=1), geen CS; frame 20 bytes in 10 ms, 40 ms pauze, ~20 frames/s, bit 31,25 µs.
  Lange frames (`use_long_frame: true`) staan daar niet; nog uitzoeken in de broncode.
- Wat het niet test: echt aircogedrag, de 12V-voeding via VIN (apart met een 12V-adapter).

## Modulenaam in de wizard (2026-12-16)
Wens maker: de module makkelijk terugvinden in HA. Een eigen naam instellen kan niet zonder
eigen component: Improv heeft "Set Device Name" (0x06), maar ESPHome's improv_serial doet er
niets mee (alleen `next_url`, `uart_id`), en `name`/`friendly_name` liggen vast bij het bouwen.
Daarom: na "Verbonden" toont wifi.js de naam die HA ziet. Improv "device info" geeft de
hostnaam (`atmico-df3b60`, voorheen `mhi-ac-df3b60`); ESPHome zet hetzelfde MAC-stukje achter de
friendly_name (esphome/core/application.h), dus de wizard toont "Atmico df3b60". Stap 4:
"Atmico met de code uit stap 2" toevoegen, daarna in HA een naam en ruimte geven.


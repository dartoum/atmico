# Testplan open-airco

Vastgelegd op 2026-12-14, **vóór** de eerste test, zodat de lat achteraf niet verschuift.
Een criterium aanpassen mag, maar alleen in een aparte commit met de reden erbij.

## Spelregels
- **Wie oordeelt:** de app of een neutraal hulpmiddel, niet alleen onze eigen log.
  Neutraal = de Matter-integratie van Home Assistant (staat + geschiedenis per entiteit)
  of `chip-tool` van de Matter-organisatie. Onze log mag erbij als verklaring.
- **Geslaagd / niet geslaagd / niet getest**, met datum en wat je zag. "Bijna" is niet
  geslaagd. Wat een app niet aanbiedt (bijv. Google zonder ventilatormodus) is geen
  fout van de firmware, maar wel noteren.
- **Volgorde:** fase A1 → A2 → B. Pas aan een airco (fase B) als A1 en A2 geslaagd zijn.
- Tijden zijn ruim gekozen: de nep-airco bevestigt na 1 s (netjes) of 0,3-10 s (storing);
  een echte MHI deed dat bij de maker in 0,3-9 s.

## Fase A1 — nep-airco, netjes (los bordje aan USB)
Build: `idf.py -B build-sim -DAC_DRIVER=sim build`. Log begint met `NEP-AIRCO actief (netjes)`.
Per dienst afzonderlijk: Apple Home, Google Home, Alexa, Home Assistant, SmartThings.
Criterium toegevoegd 2026-12-14 (vóór de eerste test): S5 en R11, na de verbindingsbewaking;
K14 t/m K17, na de eigen koppelcode, het lampje, de reset en de installatiepagina.

| # | Test | Geslaagd als |
|---|---|---|
| K1 | Koppelen met de QR-code van de sticker (`tools/nieuw-apparaat.sh`) | Het apparaat staat in de app. Een waarschuwing "niet gecertificeerd" mag; noteer welke extra stappen nodig waren (bijv. Google Developer Console). |
| K2 | Hoe het apparaat verschijnt | Noteren: type (airco/thermostaat), naam, welke bediening zichtbaar is. Geen slaagcriterium, wel verplicht invullen. |
| K3 | Aan en uit vanuit de app | Log toont `Airco bevestigt aan/uit` en de app toont de nieuwe stand binnen 3 s. |
| K4 | Elke modus die de app aanbiedt | Per modus: bevestigd in de log en zichtbaar in de app binnen 3 s. Noteer welke modi de app aanbiedt. |
| K5 | Setpoint 21 → 22 | App toont 22, log `setpoint=22.0`, binnen 3 s. Ook in auto: noteer of de app één waarde of een bereik toont. |
| K6 | Setpoint 17 in koelen | App eindigt op 18 binnen 3 s (ondergrens buiten verwarmen). |
| K7 | Ventilator: elke stand die de app aanbiedt | Bevestigd in de log en zichtbaar in de app binnen 3 s. Noteer welke standen de app aanbiedt. |
| K8 | Schakelaars stil en swing | Beide zichtbaar; aan/uit bevestigd binnen 3 s. Noteer de namen die de app toont. |
| K9 | Kamertemperatuur | Verwarmen op 23 vanaf 21: binnen 2 min toont de app een stijgende temperatuur en (als de app dat kan) "verwarmt". |
| K10 | Routine op tijdstip | Routine "uit om HH:MM" (2 min vooruit) gaat af binnen 1 min na dat tijdstip. |
| K11 | Meerdere diensten tegelijk | Gekoppeld aan minstens 2 diensten waaronder HA; een wijziging in dienst X staat binnen 5 s in HA. |
| K12 | Ontkoppelen uit alle diensten | Log `Actieve modus uit`; daarna worden commando's genegeerd (log `genegeerd`). |
| K13 | Herstart (USB eruit en erin) | Binnen 2 min weer bereikbaar in alle gekoppelde diensten, met de juiste stand. |
| K14 | Naam in de app | De app toont fabrikant "open-airco" en product "Airco (test)" of "Airco MHI", niet "TEST_VENDOR". Noteer hoe de twee schakelaars heten. |
| K15 | Lampje | Elk patroon uit `main/status.cpp` gezien op het juiste moment: langzaam vóór koppelen, aan na koppelen (na 5 min uit), snel met de router uit, 2 flitsen in storingsmodus tijdens een onderbreking. Noteer of het lampje omgekeerd werkt (dan polariteit omdraaien). |
| K16 | Fabrieksreset | BOOT 10 s: dongle verdwijnt uit de apps, lampje weer langzaam, en dezelfde sticker koppelt opnieuw. Korter dan 10 s loslaten: er gebeurt niets. |
| K17 | Installatiepagina | Stappen 2 t/m 4 van de pagina gevolgd door iemand anders dan de maker, zonder hulp; noteer waar die vastliep. |

## Fase A2 — nep-airco, storingsmodus (minstens 30 min)
Build: `idf.py -B build-sim-storing -DAC_DRIVER=sim -DAC_SIM_CHAOS=ON build`. Log begint
met `NEP-AIRCO actief (storingsmodus)`. Gekoppeld aan HA plus minstens één andere dienst;
HA's geschiedenis is het neutrale bewijs. Tijdens de 30 min regelmatig iets bedienen.

| # | Test | Geslaagd als |
|---|---|---|
| S1 | Commando komt nooit aan (log `STORING: commando ... komt nooit aan`) | De app springt binnen 30 s terug naar de echte stand. Niet geslaagd als de app langer dan 30 s een stand toont die de airco niet heeft. |
| S2 | Trage bevestiging (tot 10 s) | De app eindigt op de juiste waarde. Noteer of de app tussendoor terugspringt of knippert. |
| S3 | Afstandsbediening (log `AFSTANDSBEDIENING`) | De nieuwe stand staat binnen 5 s in elke gekoppelde app. |
| S4 | Lamelstand onbekend | De swing-schakelaar houdt zijn laatste stand; geen foutmelding in de app. |
| S5 | Verbinding weg (log `STORING: verbinding met de airco 60 s weg`) | Na hooguit 45 s toont HA de kamertemperatuur als onbekend; een bediening in die tijd geeft een foutmelding in de app in plaats van een stand die niet klopt. Na `weer terug` staat de juiste stand binnen 5 s in de apps. |
| S6 | Stabiliteit | Geen herstart in 30 min (log: geen opstartregels; in HA geen "niet beschikbaar"). |

## Fase B — echte MHI-airco (één binnenunit, dongle gewisseld)
Build: `idf.py build` (MHI). Referentie is het gedrag van de ESPHome-dongle die er eerder
in zat (HA-geschiedenis van die airco).

| # | Test | Geslaagd als |
|---|---|---|
| R1 | Lezen | Kamertemperatuur binnen 0,5 °C van wat ESPHome eerder gaf onder vergelijkbare omstandigheden; aan/uit en modus kloppen met het display van de airco of de afstandsbediening. |
| R2 | Setpoint +1 via de app, airco uit | Log toont het nieuwe setpoint van de airco zelf binnen 15 s, app ook; daarna terugzetten, idem. |
| R3 | Aan en uit via de app | De airco gaat hoorbaar of zichtbaar aan of uit binnen 15 s, en de app toont dat. |
| R4 | Modi via HA (alle vijf) | Display of afstandsbediening van de airco bevestigt elke modus binnen 15 s. |
| R5 | Afstandsbediening | Setpoint en modus gewijzigd met de afstandsbediening staan binnen 15 s in de app. |
| R6 | Ventilator 4 standen + auto | Elke stand bevestigd door de airco (log) binnen 15 s. |
| R7 | Stil en swing | Stil: log meldt de nieuwe stand van de airco. Swing: de lamellen bewegen. Beide binnen 15 s. |
| R8 | Frame-fouten | Minder dan 10 per dag over 24 uur (zelfde meetlat als bij ESPHome). |
| R9 | Niet gekoppeld | Vers bordje, nog niet gekoppeld: commando's worden genegeerd (actieve modus uit) en de afstandsbediening werkt gewoon. Let ook op: volgens de oude ESPHome-notities zet de airco zichzelf ~5 min uit als het bordje uit actieve modus gaat. Noteer of dat hier gebeurt (bij koppelen en ontkoppelen). |
| R10 | Stroom eraf via de groep en terug | Bordje binnen 2 min terug in de apps, met de juiste stand. |
| R11 | Kabel naar de airco los terwijl het bordje via USB stroom houdt | Binnen 45 s kamertemperatuur onbekend in HA en log `Geen verbinding met de airco`; bediening geeft een foutmelding. Kabel terug: juiste stand binnen 15 s. |

## Resultaten
Per test een regel: datum, build (commit), dienst, geslaagd / niet geslaagd / niet getest,
wat je zag. Nieuwe resultaten onderaan toevoegen.

| Datum | Commit | Dienst | Test | Uitslag | Wat je zag |
|---|---|---|---|---|---|

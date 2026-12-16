# Nep-airco (Arduino Nano, 5 V)

Bootst de CNS-poort van een MHI-binnenunit na op een 5V Arduino Nano (ATmega328P,
16 MHz), zodat dongles vóór verzending getest kunnen worden zonder echte airco.

## Aansluiten

Soldeer 4 draden van een 5-pins JST-XH-kabel rechtstreeks op 4 naast elkaar gelegen
pinnen van de Nano (geen gekruiste draden):

| Nano | Dongle-header (5-pins JST-XH) | Signaal |
| ---- | ----------------------------- | ------- |
| GND  | pin 5                         | GND     |
| D2   | pin 4                         | MISO    |
| D3   | pin 3                         | MOSI    |
| D4   | pin 2                         | SCK     |
| —    | pin 1                         | VIN (12 V) **niet aansluiten** |

De 12V-voeding via VIN test je apart met een 12V-voeding.

## Bouwen, flashen en log bekijken (`arduino-cli`)

Eenmalig installeren (macOS):

```sh
brew install arduino-cli
arduino-cli core update-index
arduino-cli core install arduino:avr
```

Poort opzoeken (met de Nano aangesloten via USB):

```sh
arduino-cli board list
```

Bouwen en flashen (vervang `/dev/cu.usbserial-XXXX` door jouw poort; als `atmega328old`
een sync-fout geeft, probeer `arduino:avr:nano:cpu=atmega328`):

```sh
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328old tester/nep-airco
arduino-cli upload  --fqbn arduino:avr:nano:cpu=atmega328old -p /dev/cu.usbserial-XXXX tester/nep-airco
```

Log bekijken (en optioneel storingsmodus sturen):

```sh
arduino-cli monitor -p /dev/cu.usbserial-XXXX -c baudrate=115200
```

Opdrachten in de monitor: `n` normaal, `m` MISO negeren, `c` foute checksum, `e` foutcode DB4, `s` status, `?` hulp.
De ingebouwde LED op de Nano (`D13`) brandt zodra de dongle geldige frames terugstuurt (actieve modus aan in HA).

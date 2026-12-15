# @improv-wifi/serial-sdk 3.1.1 (Apache-2.0)

Alleen de bestanden zonder UI (`dist/serial.js`, `dist/const.js`, `dist/util/hex-formatter.js`,
`dist/util/to-hex.js`) uit het npm-pakket, ongewijzigd behalve één ding: imports zonder
extensie (`./util/hex-formatter`, `./to-hex`) kregen `.js`, zodat de browser ze als ES-module
laadt. Bron: https://github.com/improv-wifi/sdk-serial-js

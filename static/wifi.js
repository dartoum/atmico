// Stap 2: wifi instellen op een module die de maker al heeft geflasht.
// Praat via Web Serial en het Improv-protocol met de module (improv_serial in de
// ESPHome-firmware). Bibliotheek: lib/improv-serial (Apache-2.0), zonder eigen UI,
// zodat alle schermen Nederlands zijn. Alleen de poortkeuze is van de browser zelf.
import { ImprovSerial } from './lib/improv-serial/serial.js';
import { ImprovSerialCurrentState } from './lib/improv-serial/const.js';

// Tweetalig: de taal volgt <html lang>. Netwerknamen komen als tekst in de pagina
// (textContent), nooit als HTML.
const EN = document.documentElement.lang.startsWith('en');
const T = EN ? {
  weak: (n) => `${n} (weak signal)`,
  other: 'Other network…',
  scanning: 'Searching for Wi-Fi networks…',
  pick: 'Choose your network and enter the password.',
  none: 'No networks found. Choose Other network and type the name.',
  scanFailed: 'Searching for networks failed. Choose Other network and type the name.',
  lost: 'The connection to the module was lost. Is the cable still plugged in? Then click Find module again.',
  noPort: 'No port was chosen. Click Find module again and choose the line with USB JTAG.',
  noHttps: 'Setting up the module only works over a secure connection (https). Open this page via the official address.',
  busyPort: 'The module is in use. Close other tabs or programs that use the module and try again.',
  detecting: 'Looking for the module… this can take up to 15 seconds.',
  noAnswer: 'The module does not respond. Unplug the cable, wait ten seconds, plug it back in and try again.',
  already: 'This module already has Wi-Fi. Go on to step 3, or choose another network below.',
  needName: 'Enter the name of the network.',
  needPassword: 'Enter the password of the network.',
  connecting: (s) => `Connecting to ${s}… this can take up to 30 seconds.`,
  failed: (s) => `Connecting to ${s} failed. Is the password correct? The module only works with 2.4 GHz Wi-Fi.`,
  timeout: 'The module did not answer. Please try again.',
  other_error: (e) => `Something went wrong (${e}). Please try again.`,
  done: (s) => `Connected to ${s}. Unplug the USB cable.`,
  namePrefix: 'In Home Assistant your module is called ',
} : {
  weak: (n) => `${n} (zwak signaal)`,
  other: 'Ander netwerk…',
  scanning: 'Wifi-netwerken zoeken…',
  pick: 'Kies je netwerk en vul het wachtwoord in.',
  none: 'Geen netwerken gevonden. Kies Ander netwerk en typ de naam.',
  scanFailed: 'Zoeken naar netwerken lukte niet. Kies Ander netwerk en typ de naam.',
  lost: 'De verbinding met de module is verbroken. Zit de kabel er nog goed in? Klik dan opnieuw op Module zoeken.',
  noPort: 'Er is geen aansluiting gekozen. Klik opnieuw op Module zoeken en kies de regel met USB JTAG.',
  noHttps: 'Instellen kan alleen via een beveiligde verbinding (https). Open deze pagina via het officiële adres.',
  busyPort: 'De module is bezet. Sluit andere tabbladen of programma\'s die de module gebruiken en probeer het opnieuw.',
  detecting: 'Module zoeken… dit duurt tot 15 seconden.',
  noAnswer: 'De module reageert niet. Haal de kabel los, wacht tien seconden, steek hem er weer in en probeer het opnieuw.',
  already: 'Deze module heeft al wifi. Ga door naar stap 3, of kies hieronder een ander netwerk.',
  needName: 'Vul de naam van het netwerk in.',
  needPassword: 'Vul het wachtwoord van het netwerk in.',
  connecting: (s) => `Verbinden met ${s}… dit duurt tot 30 seconden.`,
  failed: (s) => `Verbinden met ${s} lukte niet. Klopt het wachtwoord? De module werkt alleen met 2,4 GHz-wifi.`,
  timeout: 'De module gaf geen antwoord. Probeer het opnieuw.',
  other_error: (e) => `Er ging iets mis (${e}). Probeer het opnieuw.`,
  done: (s) => `Verbonden met ${s}. Haal de USB-kabel los.`,
  namePrefix: 'In Home Assistant heet je module ',
};

const OTHER = '__other__';
// Zwakker dan dit noemen we "zwak": onder ongeveer -75 dBm wordt wifi onbetrouwbaar.
const WEAK_RSSI = -75;
// De ESP32-S3 herstart als de poort opengaat; de firmware heeft een paar seconden nodig.
const DETECT_TIMEOUT_MS = 15000;
// Espressif USB Vendor ID (gemeten op het bordje: 0x303a / PID 0x1001).
// Filtert Bluetooth en andere niet-Espressif-poorten uit de browserlijst.
const ESPRESSIF_VID = 0x303a;

const el = (id) => document.getElementById(id);
const ui = {
  unsupported: el('wifi-unsupported'),
  start: el('wifi-start'),
  connect: el('wifi-connect'),
  status: el('wifi-status'),
  error: el('wifi-error'),
  form: el('wifi-form'),
  ssid: el('wifi-ssid'),
  otherField: el('wifi-other-field'),
  other: el('wifi-other'),
  password: el('wifi-password'),
  show: el('wifi-show'),
  submit: el('wifi-submit'),
  rescan: el('wifi-rescan'),
  done: el('wifi-done'),
  doneText: el('wifi-done-text'),
  name: el('wifi-name'),
  again: el('wifi-again'),
  another: el('wifi-another'),
  next: el('wifi-next'),
};

let port = null;
let improv = null;
let finished = false;
let networks = [];
let unsubscribeScan = null;
let emptyScanTimer = null;
let userPicked = false;

// Stille logger: de bibliotheek logt anders elk pakket in de console.
const logger = { log() {}, debug() {}, error: (...a) => console.warn('[improv]', ...a) };

function setStatus(text) { ui.status.textContent = text; }
function setError(text) {
  ui.error.textContent = text;
  if (text) ui.error.focus();
}
function busy(on) {
  ui.connect.disabled = on;
  ui.submit.disabled = on;
  ui.rescan.disabled = on;
  if (ui.another) ui.another.disabled = on;
  ui.status.dataset.busy = String(on);
}

function setNextPrimary(on) {
  if (!ui.next) return;
  ui.next.classList.toggle('button-primary', on);
  ui.next.classList.toggle('button-secondary', !on);
}

async function stopScan() {
  clearTimeout(emptyScanTimer);
  emptyScanTimer = null;
  if (!unsubscribeScan) return;
  const stop = unsubscribeScan;
  unsubscribeScan = null;
  try { await stop(); } catch (e) { /* poort al dicht */ }
}

async function closePort() {
  await stopScan();
  try { if (improv) await improv.close(); } catch (e) { /* al dicht */ }
  try { if (port) await port.close(); } catch (e) { /* al dicht */ }
  improv = null;
  port = null;
}

function fillNetworks(list) {
  const prev = ui.ssid.value;
  // Sterkste eerst: de eigen router staat dan meestal bovenaan.
  networks = list.filter((n) => n.name).sort((a, b) => b.rssi - a.rssi);
  ui.ssid.replaceChildren();
  for (const n of networks) {
    const o = document.createElement('option');
    o.value = n.name;
    o.textContent = n.rssi < WEAK_RSSI ? T.weak(n.name) : n.name;
    ui.ssid.append(o);
  }
  const other = document.createElement('option');
  other.value = OTHER;
  other.textContent = T.other;
  ui.ssid.append(other);

  // Houd de keuze van de gebruiker vast als er tijdens het invullen nieuwe netwerken binnenkomen.
  if (userPicked && (prev === OTHER || networks.some((n) => n.name === prev))) {
    ui.ssid.value = prev;
  }
  updateOther();
}

function updateOther() {
  const isOther = ui.ssid.value === OTHER;
  ui.otherField.hidden = !isOther;
}

function chosenSsid() {
  return ui.ssid.value === OTHER ? ui.other.value.trim() : ui.ssid.value;
}

function setIdleStatus() {
  ui.status.dataset.busy = 'false';
  if (improv && improv.state === ImprovSerialCurrentState.PROVISIONED) {
    setStatus(T.already);
    setNextPrimary(true);
  } else if (networks.length) {
    setStatus(T.pick);
  } else {
    setStatus(T.none);
  }
}

// ESPHome's improv_serial geeft bij GET_WIFI_NETWORKS de gecachete scan terug; vlak na
// het opstarten is die nog leeg. subscribeSSIDs pollt elke 3 s tot de scan klaar is.
function startScan() {
  if (!improv || unsubscribeScan) return;
  setError('');
  if (!networks.length) {
    fillNetworks([]);
    setStatus(T.scanning);
    ui.status.dataset.busy = 'true';
    clearTimeout(emptyScanTimer);
    emptyScanTimer = setTimeout(() => {
      if (!networks.length && improv) setIdleStatus();
    }, 12000);
  }
  unsubscribeScan = improv.subscribeSSIDs((list) => {
    if (!improv) return;
    if (list === null) {
      clearTimeout(emptyScanTimer);
      ui.status.dataset.busy = 'false';
      fillNetworks([]);
      setStatus(T.scanFailed);
      return;
    }
    if (list.length === 0) {
      // Nog aan het scannen op de module: blijf wachten tot de eerste resultaten of timeout.
      return;
    }
    clearTimeout(emptyScanTimer);
    fillNetworks(list);
    setIdleStatus();
  });
}

async function rescan() {
  if (!improv) return;
  await stopScan();
  networks = [];
  userPicked = false;
  startScan();
}

function onDisconnect() {
  if (finished) return;
  clearTimeout(emptyScanTimer);
  unsubscribeScan = null;
  improv = null;
  port = null;
  networks = [];
  userPicked = false;
  ui.form.hidden = true;
  ui.start.hidden = false;
  busy(false);
  setStatus('');
  setError(T.lost);
}

async function connect() {
  setError('');
  ui.done.hidden = true;
  if (ui.again) ui.again.hidden = true;
  setNextPrimary(false);
  finished = false;
  await closePort();

  try {
    port = await navigator.serial.requestPort({ filters: [{ usbVendorId: ESPRESSIF_VID }] });
  } catch (e) {
    // NotFoundError: de lijst is gesloten zonder keuze.
    ui.start.hidden = false;
    setStatus('');
    setError(e && e.name === 'SecurityError' ? T.noHttps : T.noPort);
    return;
  }

  busy(true);
  try {
    await port.open({ baudRate: 115200 });
  } catch (e) {
    port = null;
    ui.start.hidden = false;
    busy(false);
    setError(T.busyPort);
    return;
  }

  setStatus(T.detecting);
  try {
    improv = new ImprovSerial(port, logger);
    improv.addEventListener('disconnect', onDisconnect, { once: true });
    await improv.initialize(DETECT_TIMEOUT_MS);
  } catch (e) {
    await closePort();
    ui.start.hidden = false;
    busy(false);
    setStatus('');
    setError(T.noAnswer);
    return;
  }

  networks = [];
  userPicked = false;
  ui.start.hidden = true;
  ui.form.hidden = false;
  busy(false);
  if (improv && improv.state === ImprovSerialCurrentState.PROVISIONED) {
    setNextPrimary(true);
  }
  startScan();
  ui.ssid.focus();
}

async function submit(event) {
  event.preventDefault();
  setError('');
  const ssid = chosenSsid();
  const password = ui.password.value;
  if (!ssid) {
    setError(T.needName);
    ui.other.focus();
    return;
  }
  const known = networks.find((n) => n.name === ssid);
  if (known && known.secured && !password) {
    setError(T.needPassword);
    ui.password.focus();
    return;
  }
  if (!improv) {
    onDisconnect();
    return;
  }

  busy(true);
  setStatus(T.connecting(ssid));
  await stopScan();
  try {
    await improv.provision(ssid, password);
  } catch (e) {
    busy(false);
    setStatus('');
    if (e === 'UNABLE_TO_CONNECT') {
      setError(T.failed(ssid));
    } else if (e === 'TIMEOUT') {
      setError(T.timeout);
    } else {
      setError(T.other_error(e));
    }
    startScan();
    return;
  }

  finished = true;
  // Improv "device info" geeft de hostnaam (mhi-ac-df3b60). HA toont de friendly_name met
  // hetzelfde MAC-stukje erachter ("MHI airco df3b60", ESPHome application.h). Zo herken je
  // de module in HA, ook als er meer zijn. Andere vorm: toon de naam zoals hij is.
  const rawName = improv && improv.info && improv.info.name;
  const suffix = rawName && /^mhi-ac-([0-9a-f]{6})$/.exec(rawName);
  const moduleName = suffix ? `MHI airco ${suffix[1]}` : rawName;
  await closePort();
  ui.form.hidden = true;
  setStatus('');
  (ui.doneText || ui.done).textContent = T.done(ssid);
  ui.done.hidden = false;
  if (ui.name) {
    ui.name.replaceChildren();
    if (moduleName) {
      const strong = document.createElement('strong');
      strong.textContent = moduleName; // tekst, nooit HTML
      ui.name.append(T.namePrefix, strong, '.');
    }
    ui.name.hidden = !moduleName;
  }
  if (ui.again) ui.again.hidden = false;
  setNextPrimary(true);
  busy(false);
  ui.done.focus();
  ui.password.value = '';
}

if ('serial' in navigator) {
  ui.unsupported.hidden = true;
  ui.start.hidden = false;
  ui.connect.addEventListener('click', connect);
  if (ui.another) ui.another.addEventListener('click', connect);
  ui.form.addEventListener('submit', submit);
  ui.rescan.addEventListener('click', rescan);
  ui.ssid.addEventListener('change', () => {
    userPicked = true;
    updateOther();
  });
  ui.other.addEventListener('input', () => { userPicked = true; });
  ui.show.addEventListener('change', () => {
    ui.password.type = ui.show.checked ? 'text' : 'password';
  });
  // Pagina weg of herladen: poort netjes dichtdoen.
  window.addEventListener('pagehide', closePort);
}

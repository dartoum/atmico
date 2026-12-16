// Nep-airco voor Arduino Nano (5V, ATmega328P, 16 MHz): bootst de CNS-poort van een
// MHI-binnenunit na, om dongles vóór verzending te testen zonder echte airco.
//
// De airco is SPI-master (mode 3: CPOL=1, CPHA=1, LSB eerst, geen chip select).
// Elke ~50 ms gaat er een frame van 33 bytes (~16,5 ms) met ~33 ms rust; tegelijk stuurt
// de dongle zijn eigen frame terug. Frame-indeling, controlegetallen en set-bits komen
// uit hberntsen/mhi-ac-ctrl-esp32 (MHI-AC-Ctrl-core.cpp en MHI-AC-Ctrl-internal.h,
// commit 1e33554). Timing uit absalom-muc/MHI-AC-Trace SPI.md (half bit 31,25 µs).
//
// Aansluiten (4 naast elkaar gelegen pinnen op de Nano, geen gekruiste draden met een
// 5-pins JST-XH-kabel):
//   Nano GND <-> dongle pin 5 (GND)
//   Nano D2  <-> dongle pin 4 (MISO)
//   Nano D3  <-> dongle pin 3 (MOSI)
//   Nano D4  <-> dongle pin 2 (SCK)
//   dongle pin 1 (VIN, 12V) NIET aansluiten!
//
// Seriële monitor op 115200 baud. Enkelletter-opdrachten voor storingsmodus:
//   n = normaal (standaard)
//   m = MISO-commando's negeren (simuleert MISO/SB1-probleem)
//   c = foute checksum sturen (test frame-foutenteller op de dongle)
//   e = foutcode in DB4 wisselen (0 <-> 1)
//   s = status direct tonen
//   ? = overzicht opdrachten

#include <stdint.h>
#include <string.h>
#include <util/delay.h>

// Pinnen op PORTD (D2=PD2, D3=PD3, D4=PD4) voor directe, jittervrije poort-aansturing.
static constexpr uint8_t PIN_MISO = 2;
static constexpr uint8_t PIN_MOSI = 3;
static constexpr uint8_t PIN_SCK  = 4;

static constexpr uint8_t BIT_MISO = PD2;
static constexpr uint8_t BIT_MOSI = PD3;
static constexpr uint8_t BIT_SCK  = PD4;

static constexpr uint8_t FRAME_LEN = 33;
static constexpr uint8_t HALF_BIT_US = 31;  // ~16,1 kbit/s (MHI: 31,25 µs per halve bit)
static constexpr uint8_t IDLE_MS = 33;      // ~16,4 ms frame + 33 ms rust ≈ 50 ms (~20 Hz)

// Byteposities (MHI-AC-Ctrl-internal.h)
enum {
  SB0 = 0, SB1 = 1, SB2 = 2,
  DB0 = 3,   // modus [4:2], aan/uit [0]
  DB1 = 4,   // ventilator [2:0]
  DB2 = 5,   // setpoint [6:0] = T*2
  DB3 = 6,   // kamertemperatuur = T*4 + 61
  DB4 = 7,   // foutcode
  DB13 = 16, // [0] aan, [1] verwarmen, [2] compressor
  DB14 = 17,
  CBH = 18, CBL = 19,
  DB15 = 20,
  CBL2 = 32,
};

static constexpr uint8_t PWR_MASK  = 0x01;
static constexpr uint8_t MODE_MASK = 0x1C;
static constexpr uint8_t FAN_MASK  = 0x07;
static constexpr uint8_t MODE_HEAT = 0x10;

static struct {
  bool power;
  uint8_t mode;        // ACMode: 0 auto, 4 dry, 8 cool, 12 fan, 16 heat
  uint8_t fan;         // 0..2 = 1..3, 6 = 4, 7 = auto
  uint8_t setpoint_x2; // setpoint * 2
  uint8_t troom;       // kamertemperatuur * 4 + 61
  uint8_t error_code;  // DB4
} ac = {
  .power = false,
  .mode = 0x08,         // koelen
  .fan = 7,             // auto
  .setpoint_x2 = 21 * 2,
  .troom = 21 * 4 + 61, // 21,0 °C
  .error_code = 0,
};

static bool fault_ignore_miso = false;
static bool fault_bad_checksum = false;

static uint8_t tx_buf[FRAME_LEN];
static uint8_t rx_buf[FRAME_LEN];
static uint32_t cnt_frames = 0;
static uint32_t cnt_valid = 0;
static uint32_t cnt_inactive = 0;
static uint32_t cnt_invalid = 0;
static bool was_active = false;

static const __FlashStringHelper *mode_name(uint8_t m) {
  switch (m) {
    case 0x00: return F("auto");
    case 0x04: return F("drogen");
    case 0x08: return F("koelen");
    case 0x0C: return F("ventilator");
    case 0x10: return F("verwarmen");
    default:   return F("?");
  }
}

static void print_half_deg(uint8_t x2) {
  Serial.print(x2 >> 1);
  Serial.print((x2 & 1) ? F(",5") : F(",0"));
}

static void print_status() {
  Serial.print(F("frames="));
  Serial.print(cnt_frames);
  Serial.print(F(" geldig="));
  Serial.print(cnt_valid);
  Serial.print(F(" inactief="));
  Serial.print(cnt_inactive);
  Serial.print(F(" ongeldig="));
  Serial.print(cnt_invalid);
  Serial.print(F(" | "));
  Serial.print(ac.power ? F("aan") : F("uit"));
  Serial.print(' ');
  Serial.print(mode_name(ac.mode));
  Serial.print(' ');
  print_half_deg(ac.setpoint_x2);
  Serial.print(F(" C fan="));
  Serial.print(ac.fan);
  if (fault_ignore_miso)  Serial.print(F(" [STORING: MISO genegeerd]"));
  if (fault_bad_checksum) Serial.print(F(" [STORING: foute checksum]"));
  if (ac.error_code) {
    Serial.print(F(" [STORING: DB4="));
    Serial.print(ac.error_code);
    Serial.print(']');
  }
  Serial.println();
}

static void build_mosi(uint8_t *f) {
  memset(f, 0, FRAME_LEN);
  f[SB0] = 0x6C;  // handtekening airco: (SB0 & 0xfe) == 0x6c
  f[SB1] = 0x80;
  f[SB2] = 0x04;
  f[DB0] = (ac.mode & MODE_MASK) | (ac.power ? PWR_MASK : 0);
  f[DB1] = ac.fan & FAN_MASK;
  f[DB2] = ac.setpoint_x2 & 0x7F;
  f[DB3] = ac.troom;
  f[DB4] = ac.error_code;
  f[DB13] = ac.power ? (0x01 | (ac.mode == MODE_HEAT ? 0x02 : 0) | 0x04) : 0;

  uint16_t sum = 0;
  for (uint8_t i = 0; i < CBH; i++) sum += f[i];
  f[CBH] = sum >> 8;
  f[CBL] = sum & 0xFF;
  sum += f[CBH] + f[CBL];
  for (uint8_t i = DB15; i < CBL2; i++) sum += f[i];
  f[CBL2] = sum & 0xFF;

  if (fault_bad_checksum) {
    f[CBL] ^= 0xFF;
  }
}

static bool miso_valid(const uint8_t *f) {
  if (f[SB0] != 0xA9 && f[SB0] != 0xAA) return false;
  uint16_t sum = 0;
  for (uint8_t i = 0; i < CBH; i++) sum += f[i];
  if (f[CBH] != (uint8_t)(sum >> 8) || f[CBL] != (uint8_t)(sum & 0xFF)) return false;
  if (f[SB0] == 0xAA) {
    sum += f[CBH] + f[CBL];
    for (uint8_t i = DB15; i < CBL2; i++) sum += f[i];
    if (f[CBL2] != (uint8_t)(sum & 0xFF)) return false;
  }
  return true;
}

static void apply_miso(const uint8_t *f) {
  if (fault_ignore_miso) return;

  if (f[DB0] & 0x02) {
    bool p = f[DB0] & PWR_MASK;
    if (p != ac.power) {
      Serial.print(F("Commando: "));
      Serial.println(p ? F("AAN") : F("UIT"));
    }
    ac.power = p;
  }
  if (f[DB0] & 0x20) {
    uint8_t m = f[DB0] & MODE_MASK;
    if (m != ac.mode) {
      Serial.print(F("Commando: modus "));
      Serial.println(mode_name(m));
    }
    ac.mode = m;
  }
  if (f[DB1] & 0x08) {
    uint8_t fan = f[DB1] & FAN_MASK;
    if (fan != ac.fan) {
      Serial.print(F("Commando: ventilator "));
      Serial.println(fan);
    }
    ac.fan = fan;
  }
  if (f[DB2] & 0x80) {
    uint8_t sp = f[DB2] & 0x7F;
    if (sp != ac.setpoint_x2) {
      Serial.print(F("Commando: setpoint "));
      print_half_deg(sp);
      Serial.println(F(" C"));
    }
    ac.setpoint_x2 = sp;
  }
}

// Eén frame uitwisselen als SPI-master, mode 3 (klok rust hoog; data wisselt tijdens laag,
// wordt gelezen op de stijgende flank), LSB eerst. Interrupts staan uit tijdens het frame
// (~16,4 ms) zodat de klok zonder jitter loopt.
static void transfer(const uint8_t *tx, uint8_t *rx) {
  cli();
  for (uint8_t i = 0; i < FRAME_LEN; i++) {
    uint8_t out = tx[i];
    uint8_t in = 0;
    for (uint8_t b = 0; b < 8; b++) {
      PORTD &= ~(1 << BIT_SCK);  // dalende flank: dongle schuift MISO uit
      _delay_us(HALF_BIT_US / 2);
      if (out & (1 << b)) {
        PORTD |= (1 << BIT_MOSI);
      } else {
        PORTD &= ~(1 << BIT_MOSI);
      }
      _delay_us(HALF_BIT_US - HALF_BIT_US / 2);
      PORTD |= (1 << BIT_SCK);   // stijgende flank: dongle leest MOSI
      _delay_us(2);              // korte rusttijd vóór MISO lezen
      if (PIND & (1 << BIT_MISO)) in |= (1 << b);
      _delay_us(HALF_BIT_US - 2);
    }
    rx[i] = in;
  }
  sei();
}

static void handle_serial() {
  while (Serial.available() > 0) {
    int ch = Serial.read();
    switch (ch) {
      case 'n':
      case 'N':
        fault_ignore_miso = false;
        fault_bad_checksum = false;
        ac.error_code = 0;
        Serial.println(F("Modus: normaal"));
        break;
      case 'm':
      case 'M':
        fault_ignore_miso = !fault_ignore_miso;
        Serial.print(F("MISO negeren: "));
        Serial.println(fault_ignore_miso ? F("AAN") : F("UIT"));
        break;
      case 'c':
      case 'C':
        fault_bad_checksum = !fault_bad_checksum;
        Serial.print(F("Foute checksum: "));
        Serial.println(fault_bad_checksum ? F("AAN") : F("UIT"));
        break;
      case 'e':
      case 'E':
        ac.error_code = ac.error_code ? 0 : 1;
        Serial.print(F("Foutcode DB4: "));
        Serial.println(ac.error_code);
        break;
      case 's':
      case 'S':
        print_status();
        break;
      case '?':
        Serial.println(F("Opdrachten: n=normaal, m=negeer MISO, c=foute checksum, e=foutcode DB4, s=status"));
        break;
      default:
        break;
    }
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  digitalWrite(PIN_SCK, HIGH);  // klok rust hoog (SPI mode 3)
  pinMode(PIN_SCK, OUTPUT);
  pinMode(PIN_MOSI, OUTPUT);
  pinMode(PIN_MISO, INPUT);

  Serial.begin(115200);
  Serial.println(F("Nep-airco gestart (5V Nano, 16 kbit/s, 33 bytes). Typ ? voor opdrachten."));
  print_status();
}

void loop() {
  build_mosi(tx_buf);
  transfer(tx_buf, rx_buf);
  cnt_frames++;

  bool active = false;
  if (miso_valid(rx_buf)) {
    cnt_valid++;
    active = true;
    apply_miso(rx_buf);
  } else if (rx_buf[SB0] == 0xFF) {
    cnt_inactive++;  // dongle zonder actieve modus (nog geen HA) of niet aangesloten
  } else {
    cnt_invalid++;
  }

  if (active != was_active) {
    Serial.println(active ? F("Dongle actief: stuurt geldige frames") : F("Dongle niet actief"));
    was_active = active;
  }
  digitalWrite(LED_BUILTIN, active ? HIGH : LOW);

  if (cnt_frames % 200 == 0) {  // ongeveer elke 10 s
    print_status();
  }

  handle_serial();
  // Pauze tussen frames (~33 ms). Interrupts staan nu aan, dus Serial verzendt/ontvangt hier.
  _delay_ms(IDLE_MS);
}

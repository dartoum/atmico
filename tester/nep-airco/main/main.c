// Nep-airco: bootst de CNS-poort van een MHI-binnenunit na, om dongles te testen zonder
// echte airco. Draait op een tweede bordje van hetzelfde type als de dongle.
//
// De airco is SPI-master (mode 3, LSB eerst, geen chip select). Elke ~40 ms gaat er een
// frame van 33 bytes over de lijn; tegelijk stuurt de dongle zijn eigen frame terug.
// Frame-indeling, controlegetallen en "set"-bits komen uit hberntsen/mhi-ac-ctrl-esp32
// (MHI-AC-Ctrl-core.cpp en MHI-AC-Ctrl-internal.h, commit 1e33554). Timing uit
// absalom-muc/MHI-AC-Trace SPI.md.
//
// Aansluiten (header met 5 pinnen, pin op dezelfde pin): 2 klok, 3 MOSI, 4 MISO, 5 GND.
// Pin 1 (VIN) niet verbinden als beide bordjes via USB stroom krijgen.
//
// Wat hij doet: toestand bijhouden (aan/uit, modus, setpoint, ventilator, kamertemperatuur),
// die elke frame naar de dongle sturen, en commando's van de dongle toepassen en loggen.
// Wat hij niet doet: bedrijfsdata (buitentemperatuur, stroom) beantwoorden. De dongle meldt
// daarom af en toe "Timeout when requesting Operation Data"; dat is hier normaal.

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "nep-airco";

// Pinnen zoals in de dongle-config (mhi-ac.yaml); hier stuurt dit bordje klok en MOSI.
#define PIN_SCK 21
#define PIN_MOSI 48
#define PIN_MISO 34
#define PIN_LED 14

#define FRAME_LEN 33
#define FRAME_PERIOD_MS 50   // frame van ~17 ms plus ~33 ms rust, zoals hberntsen beschrijft
#define HALF_BIT_US 31       // ~16 kbit/s: "about 2 bytes per millisecond" (hberntsen),
                             // half bit 31,25 µs (TBit in SPI.md). De SPI-driver kan niet
                             // langzamer dan ~78 kHz, dus de klok wordt hier zelf gemaakt.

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

#define PWR_MASK 0x01
#define MODE_MASK 0x1C
#define FAN_MASK 0x07
#define MODE_HEAT 0x10

static struct {
  bool power;
  uint8_t mode;          // ACMode-waarde (0 auto, 4 dry, 8 cool, 12 fan, 16 heat)
  uint8_t fan;           // 0..2 = 1..3, 6 = 4, 7 = auto
  uint8_t setpoint_x2;   // setpoint * 2
  uint8_t troom;         // kamertemperatuur * 4 + 61
} ac = {
  .power = false,
  .mode = 0x08,          // koelen
  .fan = 7,              // auto
  .setpoint_x2 = 21 * 2,
  .troom = 21 * 4 + 61,  // 21,0 °C
};

static const char *mode_name(uint8_t m) {
  switch (m) {
    case 0x00: return "auto";
    case 0x04: return "drogen";
    case 0x08: return "koelen";
    case 0x0C: return "ventilator";
    case 0x10: return "verwarmen";
    default: return "?";
  }
}

static void build_mosi(uint8_t *f) {
  memset(f, 0, FRAME_LEN);
  f[SB0] = 0x6C;  // handtekening airco (validate_signature: (SB0 & 0xfe) == 0x6c)
  f[SB1] = 0x80;
  f[SB2] = 0x04;
  f[DB0] = (ac.mode & MODE_MASK) | (ac.power ? PWR_MASK : 0);
  f[DB1] = ac.fan & FAN_MASK;
  f[DB2] = ac.setpoint_x2 & 0x7F;
  f[DB3] = ac.troom;
  f[DB4] = 0;
  f[DB13] = ac.power ? (0x01 | (ac.mode == MODE_HEAT ? 0x02 : 0) | 0x04) : 0;

  uint16_t sum = 0;
  for (int i = 0; i < CBH; i++) sum += f[i];
  f[CBH] = sum >> 8;
  f[CBL] = sum & 0xFF;
  sum += f[CBH] + f[CBL];
  for (int i = DB15; i < CBL2; i++) sum += f[i];
  f[CBL2] = sum & 0xFF;
}

// Geeft true als het frame van de dongle geldig is (handtekening en controlegetallen).
static bool miso_valid(const uint8_t *f) {
  if (f[SB0] != 0xA9 && f[SB0] != 0xAA) return false;  // 0xff = dongle niet actief
  uint16_t sum = 0;
  for (int i = 0; i < CBH; i++) sum += f[i];
  if (f[CBH] != (sum >> 8) || f[CBL] != (sum & 0xFF)) return false;
  if (f[SB0] == 0xAA) {  // lang frame: ook CBL2
    sum += f[CBH] + f[CBL];
    for (int i = DB15; i < CBL2; i++) sum += f[i];
    if (f[CBL2] != (sum & 0xFF)) return false;
  }
  return true;
}

// Commando's toepassen zoals de dongle ze zet (power_set, mode_set, fan_set,
// target_temperature_set in MHI-AC-Ctrl-core.cpp).
static void apply_miso(const uint8_t *f) {
  if (f[DB0] & 0x02) {
    bool p = f[DB0] & PWR_MASK;
    if (p != ac.power) ESP_LOGI(TAG, "Commando: %s", p ? "AAN" : "UIT");
    ac.power = p;
  }
  if (f[DB0] & 0x20) {
    uint8_t m = f[DB0] & MODE_MASK;
    if (m != ac.mode) ESP_LOGI(TAG, "Commando: modus %s", mode_name(m));
    ac.mode = m;
  }
  if (f[DB1] & 0x08) {
    uint8_t fan = f[DB1] & FAN_MASK;
    if (fan != ac.fan) ESP_LOGI(TAG, "Commando: ventilator %u", fan);
    ac.fan = fan;
  }
  if (f[DB2] & 0x80) {
    uint8_t sp = f[DB2] & 0x7F;
    if (sp != ac.setpoint_x2) ESP_LOGI(TAG, "Commando: setpoint %.1f °C", sp / 2.0);
    ac.setpoint_x2 = sp;
  }
}

// Eén frame uitwisselen als SPI-master, mode 3 (klok rust hoog; data wisselt op de
// dalende flank, wordt gelezen op de stijgende), LSB eerst.
static void transfer(const uint8_t *tx, uint8_t *rx) {
  for (int i = 0; i < FRAME_LEN; i++) {
    uint8_t in = 0;
    for (int b = 0; b < 8; b++) {
      gpio_set_level(PIN_SCK, 0);
      esp_rom_delay_us(HALF_BIT_US / 2);
      gpio_set_level(PIN_MOSI, (tx[i] >> b) & 1);  // midden in de lage fase: minste storing
      esp_rom_delay_us(HALF_BIT_US - HALF_BIT_US / 2);
      gpio_set_level(PIN_SCK, 1);
      if (gpio_get_level(PIN_MISO)) in |= 1 << b;
      esp_rom_delay_us(HALF_BIT_US);
    }
    rx[i] = in;
  }
}

void app_main(void) {
  gpio_reset_pin(PIN_LED);
  gpio_set_direction(PIN_LED, GPIO_MODE_OUTPUT);

  gpio_reset_pin(PIN_SCK);
  gpio_reset_pin(PIN_MOSI);
  gpio_reset_pin(PIN_MISO);
  gpio_set_level(PIN_SCK, 1);  // klok rust hoog
  gpio_set_direction(PIN_SCK, GPIO_MODE_OUTPUT);
  gpio_set_direction(PIN_MOSI, GPIO_MODE_OUTPUT);
  gpio_set_direction(PIN_MISO, GPIO_MODE_INPUT);

  ESP_LOGI(TAG, "Nep-airco gestart: %s, %s, setpoint %.1f °C, kamer %.2f °C",
           ac.power ? "aan" : "uit", mode_name(ac.mode), ac.setpoint_x2 / 2.0,
           (ac.troom - 61) / 4.0);

  static uint8_t tx[FRAME_LEN];
  static uint8_t rx[FRAME_LEN];
  uint32_t frames = 0, valid = 0, inactive = 0, invalid = 0;
  bool was_active = false;
  TickType_t last = xTaskGetTickCount();

  while (true) {
    build_mosi(tx);
    transfer(tx, rx);
    frames++;

    bool active = false;
    if (miso_valid(rx)) {
      valid++;
      active = true;
      apply_miso(rx);
    } else if (rx[SB0] == 0xFF) {
      inactive++;  // dongle zonder actieve modus (nog geen HA) of niet aangesloten
    } else {
      invalid++;
    }
    if (active != was_active) {
      ESP_LOGI(TAG, "Dongle %s", active ? "actief: stuurt geldige frames" : "niet actief");
      was_active = active;
    }
    gpio_set_level(PIN_LED, active);

    if (frames % 200 == 0) {  // elke 10 s
      ESP_LOGI(TAG, "frames %lu: geldig %lu, inactief (0xff) %lu, ongeldig %lu | %s %s %.1f °C",
               frames, valid, inactive, invalid, ac.power ? "aan" : "uit", mode_name(ac.mode),
               ac.setpoint_x2 / 2.0);
    }
    vTaskDelayUntil(&last, pdMS_TO_TICKS(FRAME_PERIOD_MS));
  }
}

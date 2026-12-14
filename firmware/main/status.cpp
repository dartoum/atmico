// Statuslampje en resetknop van de dongle.
//
// Lampje (GPIO14, het statuslampje van de UAC v1.4; ESPHome gebruikte dezelfde pin):
//   langzaam knipperen (1 s aan, 1 s uit)  nog niet gekoppeld, wacht op een app
//   snel knipperen                          gekoppeld, maar geen wifi
//   twee korte flitsen, pauze               wifi goed, maar geen contact met de airco
//   drie korte flitsen, pauze               geen fabrieksgegevens (koppelcode ontbreekt)
//   aan                                     alles goed; gaat na 5 minuten uit
//   heel snel knipperen                     resetknop ingedrukt; na 10 s fabrieksreset
//
// Resetknop: BOOT-knop (GPIO0) 10 s ingedrukt houden. Wist koppelingen en wifi, niet de
// koppelcode; de dongle start opnieuw en wacht op een app.
#include "status.h"

#include <atomic>

#include <driver/gpio.h>
#include <esp_log.h>
#include <esp_matter.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs.h>

#include "ac_driver.h"

namespace status {

static const char *TAG = "status";

static constexpr gpio_num_t kLedPin = GPIO_NUM_14;
static constexpr gpio_num_t kButtonPin = GPIO_NUM_0;
static constexpr int kTickMs = 50;
static constexpr int64_t kResetHoldUs = 10 * 1000 * 1000;
static constexpr int64_t kButtonFeedbackUs = 1 * 1000 * 1000;
static constexpr int64_t kOkLedUs = 5 * 60 * 1000 * 1000LL;

enum class Pattern { Unpaired, NoWifi, NoAc, NoFactoryData, Ok, OkDark, Resetting };

static bool s_factory_data = true;

// Lampje aan of uit voor dit patroon op tijdstip t (ms).
static bool led_on(Pattern p, int64_t t_ms)
{
    switch (p) {
    case Pattern::Unpaired:  return (t_ms % 2000) < 1000;
    case Pattern::NoWifi:    return (t_ms % 400) < 200;
    case Pattern::NoAc: {
        const int64_t f = t_ms % 2000; // flits 0-150 en 300-450 ms
        return f < 150 || (f >= 300 && f < 450);
    }
    case Pattern::NoFactoryData: {
        const int64_t f = t_ms % 2500;
        return f < 150 || (f >= 300 && f < 450) || (f >= 600 && f < 750);
    }
    case Pattern::Ok:        return true;
    case Pattern::OkDark:    return false;
    case Pattern::Resetting: return (t_ms % 100) < 50;
    }
    return false;
}

static bool wifi_connected()
{
    wifi_ap_record_t ap;
    return esp_wifi_sta_get_ap_info(&ap) == ESP_OK;
}

static bool has_factory_data()
{
    nvs_handle_t h;
    if (nvs_open_from_partition("fctry", "chip-factory", NVS_READONLY, &h) != ESP_OK) {
        return false;
    }
    uint32_t discriminator = 0;
    const bool ok = nvs_get_u32(h, "discriminator", &discriminator) == ESP_OK;
    nvs_close(h);
    return ok;
}

static void status_task(void *)
{
    int64_t pressed_since = 0;
    int64_t ok_since = 0;
    Pattern last = Pattern::Unpaired;

    for (;;) {
        const int64_t now = esp_timer_get_time();
        const bool pressed = gpio_get_level(kButtonPin) == 0;

        if (pressed && pressed_since == 0) {
            pressed_since = now;
            ESP_LOGI(TAG, "Resetknop ingedrukt; 10 s vasthouden voor fabrieksreset");
        } else if (!pressed && pressed_since != 0) {
            if (now - pressed_since < kResetHoldUs) {
                ESP_LOGI(TAG, "Resetknop losgelaten; geen reset");
            }
            pressed_since = 0;
        }
        if (pressed_since != 0 && now - pressed_since >= kResetHoldUs) {
            ESP_LOGW(TAG, "Fabrieksreset: koppelingen en wifi worden gewist");
            gpio_set_level(kLedPin, 1);
            esp_matter::factory_reset(); // start opnieuw op
            vTaskDelay(portMAX_DELAY);
        }

        Pattern p;
        if (pressed_since != 0 && now - pressed_since >= kButtonFeedbackUs) {
            p = Pattern::Resetting;
        } else if (!s_factory_data) {
            p = Pattern::NoFactoryData;
        } else if (!ac::is_active()) {
            p = Pattern::Unpaired;
        } else if (!wifi_connected()) {
            p = Pattern::NoWifi;
        } else if (!ac::connected()) {
            p = Pattern::NoAc;
        } else {
            if (last != Pattern::Ok && last != Pattern::OkDark) {
                ok_since = now;
            }
            p = now - ok_since < kOkLedUs ? Pattern::Ok : Pattern::OkDark;
        }
        if (p != last) {
            static const char *names[] = {"wacht op koppelen", "geen wifi", "geen contact met airco",
                                          "geen fabrieksgegevens", "alles goed", "alles goed (lampje uit)",
                                          "resetknop"};
            ESP_LOGI(TAG, "Status: %s", names[static_cast<int>(p)]);
            last = p;
        }

        gpio_set_level(kLedPin, led_on(p, now / 1000) ? 1 : 0);
        vTaskDelay(pdMS_TO_TICKS(kTickMs));
    }
}

void start()
{
    gpio_config_t led = {};
    led.pin_bit_mask = 1ULL << kLedPin;
    led.mode = GPIO_MODE_OUTPUT;
    gpio_config(&led);

    gpio_config_t btn = {};
    btn.pin_bit_mask = 1ULL << kButtonPin;
    btn.mode = GPIO_MODE_INPUT;
    btn.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&btn);

    s_factory_data = has_factory_data();
    if (!s_factory_data) {
        ESP_LOGE(TAG, "Geen fabrieksgegevens in de fctry-partitie: deze dongle heeft geen eigen "
                      "koppelcode. Maak ze met tools/nieuw-apparaat.sh (zie firmware/README.md).");
    }

    xTaskCreate(status_task, "status", 3072, nullptr, 3, nullptr);
}

} // namespace status

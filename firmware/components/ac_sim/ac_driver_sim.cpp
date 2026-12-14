// Nep-airco voor testen zonder airco (build met -DAC_DRIVER=sim).
//
// Gedraagt zich zoals de echte MHI-driver van buitenaf:
// - Commando's komen pas na ~1 s terug in poll(), alsof de airco ze bevestigt.
// - Zonder actieve modus (nog niet gekoppeld) worden commando's genegeerd, net als
//   bij de echte airco.
// - Buiten verwarmen gaat een setpoint onder 18 °C naar 18 °C.
// - De kamertemperatuur kruipt naar het setpoint als de airco verwarmt of koelt,
//   en zakt terug naar 20 °C als hij uit staat.
// Er is geen hardware nodig; alleen USB-voeding.
#include "ac_driver.h"

#include <cmath>

#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>

namespace ac {

static const char *TAG = "ac_sim";

static constexpr int64_t kConfirmDelayUs = 1000 * 1000; // bevestiging na 1 s
static constexpr int64_t kClimateStepUs = 10 * 1000 * 1000; // elke 10 s 0,1 °C
static constexpr float kIdleRoomC = 20.0f;

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_active = false;

// Wat de "airco" nu doet, en wat er nog onderweg is.
static State s_ac;
static State s_pending;
static int64_t s_apply_at = 0; // 0 = niets onderweg
static int64_t s_next_climate_step = 0;
static bool s_first = true;

void init()
{
    s_ac.power = false;
    s_ac.mode = Mode::Cool;
    s_ac.target_c = 21.0f;
    s_ac.room_c = 21.0f;
    s_ac.fan = FanSpeed::Auto;
    s_ac.silent = Tri::Off;
    s_ac.swing = Tri::Off;
    s_pending = s_ac;
    s_next_climate_step = esp_timer_get_time() + kClimateStepUs;
    ESP_LOGW(TAG, "NEP-AIRCO actief: dit is een testbuild zonder echte airco");
}

void set_active(bool active)
{
    taskENTER_CRITICAL(&s_lock);
    s_active = active;
    taskEXIT_CRITICAL(&s_lock);
}

bool is_active()
{
    return s_active;
}

uint32_t frame_errors()
{
    return 0;
}

// Past een commando toe op de "onderweg"-stand. Geeft false als het genegeerd wordt.
template <typename F> static void command(const char *what, F change)
{
    taskENTER_CRITICAL(&s_lock);
    const bool active = s_active;
    if (active) {
        change(s_pending);
        s_apply_at = esp_timer_get_time() + kConfirmDelayUs;
    }
    taskEXIT_CRITICAL(&s_lock);
    if (active) {
        ESP_LOGI(TAG, "Commando %s, bevestiging over 1 s", what);
    } else {
        ESP_LOGW(TAG, "Commando %s genegeerd: actieve modus uit (nog niet gekoppeld)", what);
    }
}

void set_power(bool on) { command("aan/uit", [on](State &s) { s.power = on; }); }
void set_mode(Mode mode) { command("modus", [mode](State &s) { s.mode = mode; }); }
void set_target(float c) { command("setpoint", [c](State &s) { s.target_c = std::round(c * 2) / 2; }); }
void set_fan(FanSpeed f) { command("ventilator", [f](State &s) { s.fan = f; }); }
void set_silent(bool on) { command("stil", [on](State &s) { s.silent = on ? Tri::On : Tri::Off; }); }
void set_swing(bool on) { command("swing", [on](State &s) { s.swing = on ? Tri::On : Tri::Off; }); }

static bool same(const State &a, const State &b)
{
    return a.power == b.power && a.mode == b.mode && a.target_c == b.target_c && a.room_c == b.room_c &&
           a.fan == b.fan && a.compressor == b.compressor && a.heating == b.heating && a.silent == b.silent &&
           a.swing == b.swing;
}

// Compressor en richting volgen uit modus en temperaturen.
static void update_derived(State &s)
{
    const float diff = s.target_c - s.room_c;
    switch (s.mode) {
    case Mode::Heat: s.heating = true; break;
    case Mode::Cool:
    case Mode::Dry:  s.heating = false; break;
    case Mode::Auto: s.heating = diff > 0; break;
    default:         break;
    }
    const bool wants = (s.mode == Mode::Heat && diff > 0.3f) || (s.mode == Mode::Cool && diff < -0.3f) ||
                       (s.mode == Mode::Auto && std::fabs(diff) > 0.3f) || s.mode == Mode::Dry;
    s.compressor = s.power && wants;
}

bool poll(State &out)
{
    const int64_t now = esp_timer_get_time();
    const State before = s_ac;

    taskENTER_CRITICAL(&s_lock);
    if (s_apply_at != 0 && now >= s_apply_at) {
        // Alleen wat je kunt instellen; kamertemperatuur blijft van de simulatie.
        s_ac.power = s_pending.power;
        s_ac.mode = s_pending.mode;
        s_ac.target_c = s_pending.target_c;
        s_ac.fan = s_pending.fan;
        s_ac.silent = s_pending.silent;
        s_ac.swing = s_pending.swing;
        s_apply_at = 0;
    }
    if (s_ac.mode != Mode::Heat && s_ac.target_c < 18) {
        s_ac.target_c = 18;
        s_pending.target_c = 18;
    }
    taskEXIT_CRITICAL(&s_lock);

    if (now >= s_next_climate_step) {
        s_next_climate_step = now + kClimateStepUs;
        float goal = kIdleRoomC;
        if (s_ac.compressor) {
            goal = s_ac.target_c;
        }
        if (std::fabs(goal - s_ac.room_c) >= 0.1f) {
            s_ac.room_c += goal > s_ac.room_c ? 0.1f : -0.1f;
            s_ac.room_c = std::round(s_ac.room_c * 10) / 10;
        }
    }

    update_derived(s_ac);

    const bool changed = s_first || !same(before, s_ac);
    s_first = false;
    if (changed) {
        out = s_ac;
    }
    return changed;
}

} // namespace ac

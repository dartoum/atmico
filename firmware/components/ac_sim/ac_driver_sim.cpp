// Nep-airco voor testen zonder airco (build met -DAC_DRIVER=sim).
//
// Gedraagt zich zoals de echte MHI-driver van buitenaf:
// - Commando's komen pas na een vertraging terug in poll(), alsof de airco ze bevestigt.
// - Zonder actieve modus (nog niet gekoppeld) worden commando's genegeerd, net als
//   bij de echte airco.
// - Buiten verwarmen gaat een setpoint onder 18 °C naar 18 °C.
// - De kamertemperatuur kruipt naar het setpoint als de airco verwarmt of koelt,
//   en zakt terug naar 20 °C als hij uit staat.
//
// Twee smaken:
// - Netjes (standaard): elke bevestiging na 1 s, niets gaat mis. Voor het koppelen
//   en een eerste rondgang door de apps.
// - Storing (-DAC_SIM_CHAOS=ON): zoals het echt gaat. Vertraging 0,3-10 s, 1 op de 10
//   commando's komt nooit aan, af en toe een frame-fout, en elke 2-5 min verandert
//   "de afstandsbediening" iets (waarna de lamelstand onbekend kan zijn, zoals bij MHI).
//   Elke 20-40 min valt de verbinding 60 s weg (geen frames, +1 frame-fout per 10 s,
//   zoals "No SPI clock" bij MHI); commando's komen dan niet aan.
//   Alles wat misgaat staat in de log, zodat je kunt nagaan of de app het goed toonde.
//
// Er is geen hardware nodig; alleen USB-voeding.
#include "ac_driver.h"

#include <atomic>
#include <cmath>

#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>

namespace ac {

static const char *TAG = "ac_sim";

#ifdef AC_SIM_CHAOS
static constexpr bool kChaos = true;
#else
static constexpr bool kChaos = false;
#endif

static constexpr int64_t kSecond = 1000 * 1000;
static constexpr int64_t kClimateStepUs = 10 * kSecond; // elke 10 s 0,1 °C
static constexpr float kIdleRoomC = 20.0f;

// ---------- commando's onderweg ----------

enum class Kind : uint8_t { Power, Mode, Target, Fan, Silent, Swing };

struct Cmd {
    Kind kind;
    float value;
    int64_t apply_at; // 0 = vrij vak
};

static constexpr int kQueueSize = 16;
static Cmd s_queue[kQueueSize];

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_active = false;

static State s_ac;          // wat de "airco" nu doet
static bool s_first = true;
static int64_t s_next_climate_step = 0;
static int64_t s_next_remote = 0;
static uint32_t s_frame_errors = 0;
static int64_t s_next_frame_error = 0;
static int64_t s_next_outage = 0;   // begin van de volgende onderbreking
static int64_t s_outage_end = 0;    // 0 = geen onderbreking bezig
static std::atomic<int64_t> s_last_frame{0}; // laatste "geldige frame" (ook gelezen door status)
static constexpr int64_t kOutageUs = 60 * kSecond;

static uint32_t rnd(uint32_t lo, uint32_t hi) // inclusief
{
    return lo + esp_random() % (hi - lo + 1);
}

static const char *kind_name(Kind k)
{
    switch (k) {
    case Kind::Power:  return "aan/uit";
    case Kind::Mode:   return "modus";
    case Kind::Target: return "setpoint";
    case Kind::Fan:    return "ventilator";
    case Kind::Silent: return "stil";
    case Kind::Swing:  return "swing";
    }
    return "?";
}

static void apply(State &s, Kind kind, float v)
{
    switch (kind) {
    case Kind::Power:  s.power = v != 0; break;
    case Kind::Mode:   s.mode = static_cast<Mode>(static_cast<int>(v)); break;
    case Kind::Target: s.target_c = std::round(v * 2) / 2; break;
    case Kind::Fan:    s.fan = static_cast<FanSpeed>(static_cast<int>(v)); break;
    case Kind::Silent: s.silent = v != 0 ? Tri::On : Tri::Off; break;
    case Kind::Swing:  s.swing = v != 0 ? Tri::On : Tri::Off; break;
    }
}

static void command(Kind kind, float value)
{
    const char *name = kind_name(kind);
    if (!s_active) {
        ESP_LOGW(TAG, "Commando %s genegeerd: actieve modus uit (nog niet gekoppeld)", name);
        return;
    }
    if (kChaos && rnd(1, 10) == 1) {
        ESP_LOGW(TAG, "STORING: commando %s komt nooit aan; de app moet de oude stand houden", name);
        return;
    }
    const int64_t delay = kChaos ? static_cast<int64_t>(rnd(300, 10000)) * 1000 : kSecond;

    bool queued = false;
    taskENTER_CRITICAL(&s_lock);
    for (auto &c : s_queue) {
        if (c.apply_at == 0) {
            c = {kind, value, esp_timer_get_time() + delay};
            queued = true;
            break;
        }
    }
    taskEXIT_CRITICAL(&s_lock);

    if (queued) {
        ESP_LOGI(TAG, "Commando %s, bevestiging over %.1f s", name, delay / 1e6);
    } else {
        ESP_LOGW(TAG, "Commando %s weggegooid: wachtrij vol", name);
    }
}

void set_power(bool on) { command(Kind::Power, on ? 1 : 0); }
void set_mode(Mode mode) { command(Kind::Mode, static_cast<float>(mode)); }
void set_target(float c) { command(Kind::Target, c); }
void set_fan(FanSpeed f) { command(Kind::Fan, static_cast<float>(f)); }
void set_silent(bool on) { command(Kind::Silent, on ? 1 : 0); }
void set_swing(bool on) { command(Kind::Swing, on ? 1 : 0); }

// ---------- de "airco" ----------

void init()
{
    s_ac.power = false;
    s_ac.mode = Mode::Cool;
    s_ac.target_c = 21.0f;
    s_ac.room_c = 21.0f;
    s_ac.fan = FanSpeed::Auto;
    s_ac.silent = Tri::Off;
    s_ac.swing = Tri::Off;
    const int64_t now = esp_timer_get_time();
    s_next_climate_step = now + kClimateStepUs;
    s_next_remote = now + static_cast<int64_t>(rnd(120, 300)) * kSecond;
    s_next_frame_error = now + static_cast<int64_t>(rnd(60, 600)) * kSecond;
    s_next_outage = now + static_cast<int64_t>(rnd(20 * 60, 40 * 60)) * kSecond;
    s_last_frame = now;
    ESP_LOGW(TAG, "NEP-AIRCO actief (%s): dit is een testbuild zonder echte airco",
             kChaos ? "storingsmodus" : "netjes");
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
    return s_frame_errors;
}

bool connected()
{
    const int64_t last = s_last_frame.load();
    return last != 0 && esp_timer_get_time() - last < 30 * kSecond;
}

static const char *mode_name(Mode m)
{
    switch (m) {
    case Mode::Auto: return "auto";
    case Mode::Cool: return "koelen";
    case Mode::Heat: return "verwarmen";
    case Mode::Dry:  return "drogen";
    case Mode::Fan:  return "ventilator";
    default:         return "?";
    }
}

// Iemand pakt de afstandsbediening. Gebeurt alleen in storingsmodus.
static void remote_control(State &s)
{
    switch (rnd(0, 4)) {
    case 0:
        s.target_c = std::fmin(30, std::fmax(18, s.target_c + (rnd(0, 1) ? 1.0f : -1.0f)));
        ESP_LOGW(TAG, "AFSTANDSBEDIENING: setpoint naar %.1f; de app moet dit binnen ~1 s tonen", s.target_c);
        break;
    case 1: {
        static const Mode modes[] = {Mode::Auto, Mode::Cool, Mode::Heat, Mode::Dry, Mode::Fan};
        s.mode = modes[rnd(0, 4)];
        s.power = true;
        ESP_LOGW(TAG, "AFSTANDSBEDIENING: aan, modus %s; de app moet dit binnen ~1 s tonen", mode_name(s.mode));
        break;
    }
    case 2:
        s.power = !s.power;
        ESP_LOGW(TAG, "AFSTANDSBEDIENING: %s; de app moet dit binnen ~1 s tonen", s.power ? "aan" : "uit");
        break;
    case 3:
        s.fan = static_cast<FanSpeed>(rnd(0, 4));
        ESP_LOGW(TAG, "AFSTANDSBEDIENING: ventilator naar %d (4 = auto)", static_cast<int>(s.fan));
        break;
    default:
        // Bij MHI is de lamelstand onbekend zodra de afstandsbediening hem zet.
        s.swing = Tri::Unknown;
        ESP_LOGW(TAG, "AFSTANDSBEDIENING: lamellen gezet; stand nu onbekend, de swing-schakelaar "
                      "moet zijn laatste stand houden");
        break;
    }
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

static bool same(const State &a, const State &b)
{
    return a.power == b.power && a.mode == b.mode && a.target_c == b.target_c && a.room_c == b.room_c &&
           a.fan == b.fan && a.compressor == b.compressor && a.heating == b.heating && a.silent == b.silent &&
           a.swing == b.swing;
}

bool poll(State &out)
{
    const int64_t now = esp_timer_get_time();
    const State before = s_ac;

    // Onderbreking: geen frames, dus ook geen bevestigingen of nieuwe stand.
    if (kChaos && s_outage_end == 0 && now >= s_next_outage) {
        s_outage_end = now + kOutageUs;
        ESP_LOGW(TAG, "STORING: verbinding met de airco 60 s weg; na 30 s moet de app de "
                      "kamertemperatuur als onbekend tonen");
    }
    if (s_outage_end != 0) {
        if (now < s_outage_end) {
            if (now >= s_next_frame_error) {
                s_next_frame_error = now + 10 * kSecond;
                s_frame_errors++;
            }
            return false;
        }
        s_outage_end = 0;
        s_next_outage = now + static_cast<int64_t>(rnd(20 * 60, 40 * 60)) * kSecond;
        ESP_LOGW(TAG, "Verbinding met de airco weer terug; de app moet de stand binnen 5 s tonen");
    }
    s_last_frame = now;

    // Bevestigde commando's toepassen, in volgorde van binnenkomst per vak.
    Cmd due[kQueueSize];
    int n_due = 0;
    taskENTER_CRITICAL(&s_lock);
    for (auto &c : s_queue) {
        if (c.apply_at != 0 && now >= c.apply_at) {
            due[n_due++] = c;
            c.apply_at = 0;
        }
    }
    taskEXIT_CRITICAL(&s_lock);
    for (int i = 0; i < n_due; i++) {
        apply(s_ac, due[i].kind, due[i].value);
        ESP_LOGI(TAG, "Airco bevestigt %s", kind_name(due[i].kind));
    }

    if (kChaos && now >= s_next_remote) {
        s_next_remote = now + static_cast<int64_t>(rnd(120, 300)) * kSecond;
        remote_control(s_ac);
    }
    if (kChaos && now >= s_next_frame_error) {
        s_next_frame_error = now + static_cast<int64_t>(rnd(60, 600)) * kSecond;
        s_frame_errors++;
    }

    if (s_ac.mode != Mode::Heat && s_ac.target_c < 18) {
        s_ac.target_c = 18;
    }

    if (now >= s_next_climate_step) {
        s_next_climate_step = now + kClimateStepUs;
        const float goal = s_ac.compressor ? s_ac.target_c : kIdleRoomC;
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

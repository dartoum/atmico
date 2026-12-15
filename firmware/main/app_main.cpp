// open-airco: airco als Matter-apparaat (type Room Air Conditioner, 0x0072).
//
// Matter-kant: endpoint 1 met On/Off, Thermostat (verwarmen + koelen) en Fan Control.
// Merkkant: ac_driver.h. Alles wat naar Matter gaat, komt uit wat de airco terugmeldt
// (ac::poll), niet uit een aanname na een commando. Een commando dat niet aankomt,
// blijft dus zichtbaar als "niet gelukt" in de Home-app.

#include <atomic>
#include <cmath>

#include <esp_err.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <nvs_flash.h>

#include <esp_matter.h>
#include <esp_matter_ota.h>

#include <common_macros.h>

#include <app/server/CommissioningWindowManager.h>

#include "status.h"
#include <app/server/Server.h>

#include "ac_driver.h"

static const char *TAG = "open_airco";

using namespace esp_matter;
using namespace esp_matter::attribute;
using namespace esp_matter::endpoint;
using namespace chip::app::Clusters;

static uint16_t s_ep = 0;        // de airco
static uint16_t s_ep_silent = 0; // schakelaar stille buitenunit
static uint16_t s_ep_swing = 0;  // schakelaar lamellen zwaaien

// Matter-waarden (Thermostat-cluster, spec 4.3).
namespace sysmode {
constexpr uint8_t kOff = 0, kAuto = 1, kCool = 3, kHeat = 4, kFanOnly = 7, kDry = 8;
}
namespace running {
constexpr uint16_t kHeat = 0x0001, kCool = 0x0002, kFan = 0x0004;
}
// Fan Control: FanMode-enum en de reeks Off/Low/Med/High/Auto.
namespace fanmode {
constexpr uint8_t kOff = 0, kLow = 1, kMedium = 2, kHigh = 3, kOn = 4, kAuto = 5;
constexpr uint8_t kSeqOffLowMedHighAuto = 2;
}
constexpr uint8_t kSpeedMax = 4; // MHI heeft 4 standen

// Setpoint-grenzen in 0,01 °C. MHI: 18-30 °C (verwarmen kan lager, zie ac_driver).
constexpr int16_t kMinSetpoint = 1800, kMaxSetpoint = 3000;

// ---------- airco -> Matter ----------

static uint8_t to_system_mode(const ac::State &s)
{
    if (!s.power) {
        return sysmode::kOff;
    }
    switch (s.mode) {
    case ac::Mode::Cool: return sysmode::kCool;
    case ac::Mode::Heat: return sysmode::kHeat;
    case ac::Mode::Dry:  return sysmode::kDry;
    case ac::Mode::Fan:  return sysmode::kFanOnly;
    case ac::Mode::Auto: return sysmode::kAuto;
    default:             return sysmode::kOff;
    }
}

static uint16_t to_running_state(const ac::State &s)
{
    if (!s.power) {
        return 0;
    }
    uint16_t r = running::kFan;
    if (s.compressor) {
        r |= s.heating ? running::kHeat : running::kCool;
    }
    return r;
}

static uint8_t to_speed(ac::FanSpeed f)
{
    switch (f) {
    case ac::FanSpeed::S1: return 1;
    case ac::FanSpeed::S2: return 2;
    case ac::FanSpeed::S3: return 3;
    case ac::FanSpeed::S4: return 4;
    default:               return 0;
    }
}

static uint8_t to_fan_mode(ac::FanSpeed f)
{
    switch (f) {
    case ac::FanSpeed::S1:   return fanmode::kLow;
    case ac::FanSpeed::S2:   return fanmode::kMedium;
    case ac::FanSpeed::S3:
    case ac::FanSpeed::S4:   return fanmode::kHigh;
    case ac::FanSpeed::Auto: return fanmode::kAuto;
    default:                 return fanmode::kAuto;
    }
}

// Wat we het laatst naar Matter stuurden, in Matter-waarden. Alleen op de Matter-thread.
struct Reported {
    bool valid = false;
    bool power;
    uint8_t system_mode;
    uint16_t running;
    bool room_known;
    int16_t room;
    int16_t target;
    uint8_t fan_mode;
    uint8_t speed;
    ac::Tri silent;
    ac::Tri swing;
};
static Reported s_reported;

// Draait op de Matter-thread. report() roept geen schrijf-callbacks aan, dus dit gaat
// niet terug naar de airco. Alleen wat veranderde wordt verstuurd, tenzij `force`:
// dan alles, omdat een app intussen een eigen waarde in Matter kan hebben gezet.
// `connected` false: de stand is oud, de kamertemperatuur wordt "onbekend".
static void report_state(const ac::State s, bool force, bool connected)
{
    Reported n;
    n.valid = true;
    n.power = s.power;
    n.system_mode = to_system_mode(s);
    n.running = to_running_state(s);
    n.room_known = connected;
    n.room = static_cast<int16_t>(lroundf(s.room_c * 100));
    n.target = static_cast<int16_t>(lroundf(s.target_c * 100));
    n.fan_mode = to_fan_mode(s.fan);
    n.speed = to_speed(s.fan);
    n.silent = s.silent;
    n.swing = s.swing;

    const Reported &o = s_reported;
    const bool all = force || !o.valid;
    auto rep = [](uint16_t ep, uint32_t cluster, uint32_t attr, esp_matter_attr_val_t v) {
        attribute::report(ep, cluster, attr, &v);
    };

    if (all || n.power != o.power) {
        rep(s_ep, OnOff::Id, OnOff::Attributes::OnOff::Id, esp_matter_bool(n.power));
    }
    if (all || n.system_mode != o.system_mode) {
        rep(s_ep, Thermostat::Id, Thermostat::Attributes::SystemMode::Id, esp_matter_enum8(n.system_mode));
    }
    if (all || n.running != o.running) {
        rep(s_ep, Thermostat::Id, Thermostat::Attributes::ThermostatRunningState::Id, esp_matter_bitmap16(n.running));
    }
    if (all || n.room_known != o.room_known || (n.room_known && n.room != o.room)) {
        const nullable<int16_t> room = n.room_known ? nullable<int16_t>(n.room) : nullable<int16_t>();
        rep(s_ep, Thermostat::Id, Thermostat::Attributes::LocalTemperature::Id, esp_matter_nullable_int16(room));
    }
    if (all || n.target != o.target) {
        // Eén setpoint op de airco: beide Matter-setpoints tonen dezelfde waarde.
        rep(s_ep, Thermostat::Id, Thermostat::Attributes::OccupiedHeatingSetpoint::Id, esp_matter_int16(n.target));
        rep(s_ep, Thermostat::Id, Thermostat::Attributes::OccupiedCoolingSetpoint::Id, esp_matter_int16(n.target));
    }
    if (n.silent != ac::Tri::Unknown && (all || n.silent != o.silent)) {
        rep(s_ep_silent, OnOff::Id, OnOff::Attributes::OnOff::Id, esp_matter_bool(n.silent == ac::Tri::On));
    }
    if (n.swing != ac::Tri::Unknown && (all || n.swing != o.swing)) {
        rep(s_ep_swing, OnOff::Id, OnOff::Attributes::OnOff::Id, esp_matter_bool(n.swing == ac::Tri::On));
    }
    if (all || n.fan_mode != o.fan_mode) {
        rep(s_ep, FanControl::Id, FanControl::Attributes::FanMode::Id, esp_matter_enum8(n.fan_mode));
    }
    if (n.speed > 0 && (all || n.speed != o.speed)) {
        const uint8_t percent = n.speed * 100 / kSpeedMax;
        rep(s_ep, FanControl::Id, FanControl::Attributes::SpeedSetting::Id, esp_matter_nullable_uint8(n.speed));
        rep(s_ep, FanControl::Id, FanControl::Attributes::SpeedCurrent::Id, esp_matter_uint8(n.speed));
        rep(s_ep, FanControl::Id, FanControl::Attributes::PercentSetting::Id, esp_matter_nullable_uint8(percent));
        rep(s_ep, FanControl::Id, FanControl::Attributes::PercentCurrent::Id, esp_matter_uint8(percent));
    }

    // Onbekende schakelstanden houden hun laatst verstuurde waarde.
    if (n.silent == ac::Tri::Unknown) {
        n.silent = o.silent;
    }
    if (n.swing == ac::Tri::Unknown) {
        n.swing = o.swing;
    }
    s_reported = n;
}

// Een schrijfactie uit een app zet de Matter-waarde meteen, nog vóór de airco hem
// bevestigt. Komt het commando nooit aan, dan zou de app de verkeerde stand blijven
// tonen (het oude ginkage-probleem). Daarom: 15 s na de laatste schrijfactie zetten
// we eenmalig alles terug op wat de airco meldt.
static constexpr int64_t kResyncUs = 15 * 1000 * 1000;
static std::atomic<int64_t> s_last_write_us{0};
// Pas commando's doorgeven als de airco zich gemeld heeft en bereikbaar is.
static std::atomic<bool> s_have_state{false};

static void schedule_report(const ac::State &state, bool force, bool connected)
{
    const ac::State copy = state;
    chip::DeviceLayer::SystemLayer().ScheduleLambda(
        [copy, force, connected]() { report_state(copy, force, connected); });
}

static void poll_task(void *)
{
    ac::State state;
    bool have_state = false;
    bool was_connected = false;
    bool ever_connected = false;
    int64_t handled_write = 0;
    uint32_t last_errors = 0;
    for (;;) {
        const int64_t now = esp_timer_get_time();
        const bool connected = ac::connected();

        if (ac::poll(state)) {
            ESP_LOGI(TAG, "Airco: power=%d mode=%d setpoint=%.1f kamer=%.2f fan=%d compressor=%d",
                     state.power, (int)state.mode, state.target_c, state.room_c, (int)state.fan, state.compressor);
            // Eerste stand, of terug na een onderbreking: alles opnieuw versturen.
            schedule_report(state, !have_state || (connected && !was_connected), connected);
            have_state = true;
            s_have_state.store(true);
        } else if (have_state && connected != was_connected) {
            if (!connected) {
                ESP_LOGE(TAG, "Geen verbinding met de airco (30 s geen geldig frame); kamertemperatuur onbekend");
            }
            schedule_report(state, connected, connected);
        }
        if (connected && !was_connected) {
            ESP_LOGI(TAG, "%s", have_state && ever_connected ? "Verbinding met de airco hersteld"
                                                              : "Airco gevonden");
            ever_connected = true;
        }
        was_connected = connected;

        const int64_t last_write = s_last_write_us.load();
        if (have_state && last_write != handled_write && now - last_write > kResyncUs) {
            handled_write = last_write;
            schedule_report(state, true, connected);
        }

        const uint32_t errors = ac::frame_errors();
        if (errors != last_errors) {
            ESP_LOGW(TAG, "Frame-fouten: %" PRIu32, errors);
            last_errors = errors;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// ---------- Matter -> airco ----------

static ac::FanSpeed speed_to_fan(uint8_t speed)
{
    switch (speed) {
    case 1:  return ac::FanSpeed::S1;
    case 2:  return ac::FanSpeed::S2;
    case 3:  return ac::FanSpeed::S3;
    default: return ac::FanSpeed::S4;
    }
}

static esp_err_t handle_write(uint32_t cluster, uint32_t attr, const esp_matter_attr_val_t *val)
{
    if (cluster == OnOff::Id && attr == OnOff::Attributes::OnOff::Id) {
        ac::set_power(val->val.b);
        return ESP_OK;
    }

    if (cluster == Thermostat::Id) {
        switch (attr) {
        case Thermostat::Attributes::SystemMode::Id:
            switch (val->val.u8) {
            case sysmode::kOff:     ac::set_power(false); return ESP_OK;
            case sysmode::kAuto:    ac::set_mode(ac::Mode::Auto); break;
            case sysmode::kCool:    ac::set_mode(ac::Mode::Cool); break;
            case sysmode::kHeat:    ac::set_mode(ac::Mode::Heat); break;
            case sysmode::kDry:     ac::set_mode(ac::Mode::Dry); break;
            case sysmode::kFanOnly: ac::set_mode(ac::Mode::Fan); break;
            default:                return ESP_ERR_NOT_SUPPORTED;
            }
            ac::set_power(true);
            return ESP_OK;
        case Thermostat::Attributes::OccupiedHeatingSetpoint::Id:
        case Thermostat::Attributes::OccupiedCoolingSetpoint::Id:
            ac::set_target(val->val.i16 / 100.0f);
            return ESP_OK;
        default:
            return ESP_OK;
        }
    }

    if (cluster == FanControl::Id) {
        switch (attr) {
        case FanControl::Attributes::FanMode::Id:
            switch (val->val.u8) {
            case fanmode::kLow:    ac::set_fan(ac::FanSpeed::S1); break;
            case fanmode::kMedium: ac::set_fan(ac::FanSpeed::S2); break;
            case fanmode::kHigh:   ac::set_fan(ac::FanSpeed::S4); break;
            case fanmode::kOn:
            case fanmode::kAuto:   ac::set_fan(ac::FanSpeed::Auto); break;
            case fanmode::kOff:    break; // de ventilator los uitzetten kan niet; uit gaat via aan/uit
            default:               return ESP_ERR_NOT_SUPPORTED;
            }
            return ESP_OK;
        case FanControl::Attributes::SpeedSetting::Id:
            if (val->val.u8 >= 1 && val->val.u8 <= kSpeedMax) {
                ac::set_fan(speed_to_fan(val->val.u8));
            }
            return ESP_OK;
        case FanControl::Attributes::PercentSetting::Id:
            if (val->val.u8 >= 1 && val->val.u8 <= 100) {
                ac::set_fan(speed_to_fan((val->val.u8 * kSpeedMax + 99) / 100));
            }
            return ESP_OK;
        default:
            return ESP_OK;
        }
    }
    return ESP_OK;
}

static esp_err_t app_attribute_update_cb(attribute::callback_type_t type, uint16_t endpoint_id, uint32_t cluster_id,
                                         uint32_t attribute_id, esp_matter_attr_val_t *val, void *priv_data)
{
    if (type != PRE_UPDATE) {
        return ESP_OK;
    }
    if (endpoint_id == s_ep || endpoint_id == s_ep_silent || endpoint_id == s_ep_swing) {
        if (!s_have_state.load() || !ac::connected()) {
            // Weigeren in plaats van doen alsof: de app toont dan dat het niet lukte.
            ESP_LOGW(TAG, "Schrijfactie geweigerd: airco nog niet gemeld of niet bereikbaar");
            return ESP_ERR_INVALID_STATE;
        }
        s_last_write_us.store(esp_timer_get_time());
    }
    const bool is_on_off = cluster_id == OnOff::Id && attribute_id == OnOff::Attributes::OnOff::Id;
    if (endpoint_id == s_ep_silent && is_on_off) {
        ac::set_silent(val->val.b);
        return ESP_OK;
    }
    if (endpoint_id == s_ep_swing && is_on_off) {
        ac::set_swing(val->val.b);
        return ESP_OK;
    }
    if (endpoint_id != s_ep) {
        return ESP_OK;
    }
    return handle_write(cluster_id, attribute_id, val);
}

static esp_err_t app_identification_cb(identification::callback_type_t type, uint16_t endpoint_id, uint8_t effect_id,
                                       uint8_t effect_variant, void *priv_data)
{
    ESP_LOGI(TAG, "Identify: type %u, effect %u", type, effect_id);
    return ESP_OK;
}

// ---------- actieve modus ----------
// Alleen als het bordje aan een Matter-netwerk (fabric) hangt, stuurt het commando's.
// Daarvoor luistert het alleen mee; de afstandsbediening werkt altijd.

static void update_active_mode()
{
    const bool commissioned = chip::Server::GetInstance().GetFabricTable().FabricCount() > 0;
    if (commissioned != ac::is_active()) {
        ESP_LOGI(TAG, "Actieve modus %s", commissioned ? "aan" : "uit");
        ac::set_active(commissioned);
    }
}

static void app_event_cb(const ChipDeviceEvent *event, intptr_t arg)
{
    switch (event->Type) {
    case chip::DeviceLayer::DeviceEventType::kServerReady:
    case chip::DeviceLayer::DeviceEventType::kCommissioningComplete:
    case chip::DeviceLayer::DeviceEventType::kFabricCommitted:
        update_active_mode();
        break;

    case chip::DeviceLayer::DeviceEventType::kFabricRemoved:
        update_active_mode();
        if (chip::Server::GetInstance().GetFabricTable().FabricCount() == 0) {
            auto &mgr = chip::Server::GetInstance().GetCommissioningWindowManager();
            if (!mgr.IsCommissioningWindowOpen()) {
                CHIP_ERROR e = mgr.OpenBasicCommissioningWindow(chip::System::Clock::Seconds16(300),
                                                                chip::CommissioningWindowAdvertisement::kDnssdOnly);
                if (e != CHIP_NO_ERROR) {
                    ESP_LOGE(TAG, "Koppelvenster openen mislukt: %" CHIP_ERROR_FORMAT, e.Format());
                }
            }
        }
        break;

    default:
        break;
    }
}

// ---------- opstarten ----------

static endpoint_t *create_air_conditioner(node_t *node)
{
    room_air_conditioner::config_t cfg;
    cfg.on_off.on_off = false;
    cfg.thermostat.control_sequence_of_operation = 4; // koelen en verwarmen
    cfg.thermostat.system_mode = sysmode::kOff;
    // Auto met een dode band van 0: verwarm- en koelsetpoint mogen gelijk zijn, zodat
    // beide het ene setpoint van de airco kunnen spiegelen (spec: MinSetpointDeadBand >= 0).
    cfg.thermostat.feature_flags = cluster::thermostat::feature::auto_mode::get_id() |
                                   cluster::thermostat::feature::heating::get_id() |
                                   cluster::thermostat::feature::cooling::get_id();
    cfg.thermostat.features.auto_mode.min_setpoint_dead_band = 0;
    cfg.thermostat.features.heating.occupied_heating_setpoint = 2100;
    cfg.thermostat.features.cooling.occupied_cooling_setpoint = 2100;

    endpoint_t *ep = room_air_conditioner::create(node, &cfg, ENDPOINT_FLAG_NONE, nullptr);
    if (!ep) {
        return nullptr;
    }

    cluster_t *th = cluster::get(ep, Thermostat::Id);
    cluster::thermostat::attribute::create_thermostat_running_state(th, 0);
    cluster::thermostat::attribute::create_abs_min_heat_setpoint_limit(th, kMinSetpoint);
    cluster::thermostat::attribute::create_abs_max_heat_setpoint_limit(th, kMaxSetpoint);
    cluster::thermostat::attribute::create_abs_min_cool_setpoint_limit(th, kMinSetpoint);
    cluster::thermostat::attribute::create_abs_max_cool_setpoint_limit(th, kMaxSetpoint);
    cluster::thermostat::attribute::create_min_heat_setpoint_limit(th, kMinSetpoint);
    cluster::thermostat::attribute::create_max_heat_setpoint_limit(th, kMaxSetpoint);
    cluster::thermostat::attribute::create_min_cool_setpoint_limit(th, kMinSetpoint);
    cluster::thermostat::attribute::create_max_cool_setpoint_limit(th, kMaxSetpoint);

    cluster::fan_control::config_t fan_cfg;
    fan_cfg.fan_mode = fanmode::kAuto;
    fan_cfg.fan_mode_sequence = fanmode::kSeqOffLowMedHighAuto;
    cluster_t *fan = cluster::fan_control::create(ep, &fan_cfg, CLUSTER_FLAG_SERVER);
    cluster::fan_control::feature::multi_speed::config_t ms;
    ms.speed_max = kSpeedMax;
    cluster::fan_control::feature::multi_speed::add(fan, &ms);
    cluster::fan_control::feature::fan_auto::add(fan);

    return ep;
}

extern "C" void app_main()
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    node::config_t node_config;
    node_t *node = node::create(&node_config, app_attribute_update_cb, app_identification_cb);
    ABORT_APP_ON_FAILURE(node != nullptr, ESP_LOGE(TAG, "Matter-node aanmaken mislukt"));

    endpoint_t *ep = create_air_conditioner(node);
    ABORT_APP_ON_FAILURE(ep != nullptr, ESP_LOGE(TAG, "Airco-endpoint aanmaken mislukt"));
    s_ep = endpoint::get_id(ep);

    // Extra functies als gewone schakelaars: die toont elke Matter-app.
    on_off_plug_in_unit::config_t sw_cfg;
    endpoint_t *silent = on_off_plug_in_unit::create(node, &sw_cfg, ENDPOINT_FLAG_NONE, nullptr);
    endpoint_t *swing = on_off_plug_in_unit::create(node, &sw_cfg, ENDPOINT_FLAG_NONE, nullptr);
    ABORT_APP_ON_FAILURE(silent && swing, ESP_LOGE(TAG, "Schakelaar-endpoints aanmaken mislukt"));
    s_ep_silent = endpoint::get_id(silent);
    s_ep_swing = endpoint::get_id(swing);

    // Twee endpoints van hetzelfde type moeten volgens Matter te onderscheiden
    // zijn: elk krijgt een semantic tag (namespace Common Number 0x07) met een
    // label. Home Assistant gebruikt dat label als naam; of Apple Home het doet
    // is onbevestigd. Werkwijze zoals esp-matter examples/generic_switch.
    {
        using Descriptor::Structs::SemanticTagStruct::Type;
        static constexpr uint8_t kNamespaceCommonNumber = 0x07;
        static const Type silent_tags[] = {{.namespaceID = kNamespaceCommonNumber, .tag = 1,
                                            .label = chip::MakeOptional(chip::app::DataModel::MakeNullable(
                                                chip::CharSpan::fromCharString("Stil")))}};
        static const Type swing_tags[] = {{.namespaceID = kNamespaceCommonNumber, .tag = 2,
                                           .label = chip::MakeOptional(chip::app::DataModel::MakeNullable(
                                               chip::CharSpan::fromCharString("Swing")))}};
        for (endpoint_t *ep : {silent, swing}) {
            cluster::descriptor::feature::tag_list::add(cluster::get(ep, Descriptor::Id));
        }
        endpoint::set_semantic_tags(silent, silent_tags, 1);
        endpoint::set_semantic_tags(swing, swing_tags, 1);
    }

    err = esp_matter::start(app_event_cb);
    ABORT_APP_ON_FAILURE(err == ESP_OK, ESP_LOGE(TAG, "Matter starten mislukt: %d", err));

    ac::init();
    xTaskCreate(poll_task, "ac_poll", 4096, nullptr, 5, nullptr);
    status::start();
    ESP_LOGI(TAG, "open-airco gestart, endpoint %u", s_ep);
}

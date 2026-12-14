// ac_driver.h voor MHI (CNS-poort, SPI), bovenop de core van hberntsen.
// De leeslogica volgt de ESPHome-component van hberntsen (mhi_ac_ctrl.h, loop()).
#include "ac_driver.h"
#include "MHI-AC-Ctrl-core.h"

#include <cmath>

#include <esp_timer.h>

namespace ac {

// TinyTronics Universal Airco Controller V1.4: SCK 21, MOSI 48, MISO 34.
static constexpr mhi_ac::Config kConfig = {
    .use_long_frame = true,
    .mosi_pin = 48,
    .miso_pin = 34,
    .sclk_pin = 21,
};

static bool s_first = true;
static Tri s_silent = Tri::Unknown;
// Vaste lamelstand om naar terug te gaan als swing uit gaat.
static mhi_ac::ACVanesUD s_last_fixed_vanes = mhi_ac::ACVanesUD::UpCenter;

void init()
{
    mhi_ac::init(kConfig);
    // Stille buitenunit komt via operation data (een vraag-antwoord met de airco),
    // niet uit het normale frame. Alleen opvragen wat we gebruiken.
    mhi_ac::operation_data_state.silent_operation_.enabled = true;
}

static Tri to_swing(mhi_ac::ACVanesUD v)
{
    switch (v) {
    case mhi_ac::ACVanesUD::Swing:       return Tri::On;
    case mhi_ac::ACVanesUD::SeeIRRemote: return Tri::Unknown;
    default:                             return Tri::Off;
    }
}

// Leest de stille-buitenunit-stand. True als die veranderde.
static bool poll_silent()
{
    auto &od = mhi_ac::operation_data_state;
    if (!od.value_semaphore_take()) {
        return false;
    }
    bool changed = false;
    auto &so = od.silent_operation_;
    if (so.has_value() && so.was_changed()) {
        s_silent = so.get_reset_changed() ? Tri::On : Tri::Off;
        changed = true;
    }
    od.value_semaphore_give();
    return changed;
}

void set_active(bool active) { mhi_ac::active_mode_set(active); }
bool is_active() { return mhi_ac::active_mode_get(); }
uint32_t frame_errors() { return mhi_ac::frame_errors_get(); }

bool connected()
{
    const int64_t last = mhi_ac::last_valid_frame_get();
    return last != 0 && esp_timer_get_time() - last < 30LL * 1000 * 1000;
}

static Mode to_mode(mhi_ac::ACMode m)
{
    switch (m) {
    case mhi_ac::ACMode::mode_auto: return Mode::Auto;
    case mhi_ac::ACMode::mode_cool: return Mode::Cool;
    case mhi_ac::ACMode::mode_heat: return Mode::Heat;
    case mhi_ac::ACMode::mode_dry:  return Mode::Dry;
    case mhi_ac::ACMode::mode_fan:  return Mode::Fan;
    default:                        return Mode::Unknown;
    }
}

static FanSpeed to_fan(mhi_ac::ACFan f)
{
    switch (f) {
    case mhi_ac::ACFan::speed_1:    return FanSpeed::S1;
    case mhi_ac::ACFan::speed_2:    return FanSpeed::S2;
    case mhi_ac::ACFan::speed_3:    return FanSpeed::S3;
    case mhi_ac::ACFan::speed_4:    return FanSpeed::S4;
    case mhi_ac::ACFan::speed_auto: return FanSpeed::Auto;
    default:                        return FanSpeed::Unknown;
    }
}

bool poll(State &out)
{
    auto &s = mhi_ac::spi_state;
    if (!s.has_received_data()) {
        return false;
    }
    if (!s.snapshot_semaphore_take()) {
        return false;
    }

    bool changed = s_first || s.target_temperature_changed() || s.power_changed() || s.mode_changed() ||
                   s.compressor_changed() || s.heatcool_changed() || s.fan_changed() ||
                   s.current_temperature_changed() || s.vanes_updown_changed();
    changed |= poll_silent();

    const mhi_ac::ACVanesUD vanes = s.vanes_updown_get();
    if (vanes != mhi_ac::ACVanesUD::Swing && vanes != mhi_ac::ACVanesUD::SeeIRRemote) {
        s_last_fixed_vanes = vanes;
    }

    if (changed) {
        out.swing = to_swing(vanes);
        out.silent = s_silent;
        out.power = s.power_get() == mhi_ac::ACPower::power_on;
        out.mode = to_mode(s.mode_get());
        out.target_c = s.target_temperature_get();
        out.room_c = s.current_temperature_get();
        out.fan = to_fan(s.fan_get());
        out.compressor = s.compressor_get();
        out.heating = s.heatcool_get();
    }

    // Zoals in de ESPHome-component: buiten verwarmen geen setpoint onder 18 °C.
    if (out.mode != Mode::Heat && out.target_c < 18) {
        s.target_temperature_set(18);
    }

    s.set_snapshot_as_previous();
    s.snapshot_semaphore_give();
    s_first = false;
    return changed;
}

void set_power(bool on)
{
    mhi_ac::spi_state.power_set(on ? mhi_ac::ACPower::power_on : mhi_ac::ACPower::power_off);
}

void set_mode(Mode mode)
{
    switch (mode) {
    case Mode::Auto: mhi_ac::spi_state.mode_set(mhi_ac::ACMode::mode_auto); break;
    case Mode::Cool: mhi_ac::spi_state.mode_set(mhi_ac::ACMode::mode_cool); break;
    case Mode::Heat: mhi_ac::spi_state.mode_set(mhi_ac::ACMode::mode_heat); break;
    case Mode::Dry:  mhi_ac::spi_state.mode_set(mhi_ac::ACMode::mode_dry); break;
    case Mode::Fan:  mhi_ac::spi_state.mode_set(mhi_ac::ACMode::mode_fan); break;
    default: break;
    }
}

void set_target(float celsius)
{
    mhi_ac::spi_state.target_temperature_set(celsius);
}

void set_fan(FanSpeed speed)
{
    switch (speed) {
    case FanSpeed::S1:   mhi_ac::spi_state.fan_set(mhi_ac::ACFan::speed_1); break;
    case FanSpeed::S2:   mhi_ac::spi_state.fan_set(mhi_ac::ACFan::speed_2); break;
    case FanSpeed::S3:   mhi_ac::spi_state.fan_set(mhi_ac::ACFan::speed_3); break;
    case FanSpeed::S4:   mhi_ac::spi_state.fan_set(mhi_ac::ACFan::speed_4); break;
    case FanSpeed::Auto: mhi_ac::spi_state.fan_set(mhi_ac::ACFan::speed_auto); break;
    default: break;
    }
}

void set_silent(bool on)
{
    mhi_ac::spi_state.silent_operation_set(on);
}

void set_swing(bool on)
{
    mhi_ac::spi_state.vanes_updown_set(on ? mhi_ac::ACVanesUD::Swing : s_last_fixed_vanes);
}

} // namespace ac

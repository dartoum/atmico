// Merkonafhankelijke laag tussen de Matter-kant (main/) en het protocol van een merk.
// Elk merk levert deze functies; main/ kent alleen deze header. Bewust zonder C++20,
// zodat main/ met de C++17-instellingen van esp-matter kan bouwen.
#pragma once
#include <stdint.h>

namespace ac {

enum class Mode : uint8_t { Auto, Cool, Heat, Dry, Fan, Unknown };
enum class FanSpeed : uint8_t { S1, S2, S3, S4, Auto, Unknown };

struct State {
    bool power = false;
    Mode mode = Mode::Unknown;
    float target_c = 0;      // setpoint zoals de airco hem terugmeldt
    float room_c = 0;        // kamertemperatuur volgens de airco
    FanSpeed fan = FanSpeed::Unknown;
    bool compressor = false; // compressor draait
    bool heating = false;    // buitenunit verwarmt (anders koelt hij)
};

// Start de communicatie met de airco.
void init();

// Actieve modus: alleen dan stuurt het bordje commando's naar de airco.
void set_active(bool active);
bool is_active();

// Kijkt of er een nieuwe stand van de airco is. Geeft true en vult `out` als er
// sinds de vorige keer iets veranderde (of bij de eerste geldige stand).
// Alles komt uit wat de airco zelf terugmeldt, niet uit eigen aannames.
bool poll(State &out);

// Commando's. Ze gaan in het volgende frame naar de airco; of hij ze toepast, blijkt
// pas uit poll().
void set_power(bool on);
void set_mode(Mode mode);
void set_target(float celsius);
void set_fan(FanSpeed speed);

uint32_t frame_errors();

} // namespace ac

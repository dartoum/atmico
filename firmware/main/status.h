#pragma once

// Statuslampje (GPIO14) en resetknop (BOOT, GPIO0). Zie status.cpp voor de patronen.
namespace status {

// Na esp_matter::start() en ac::init() aanroepen.
void start();

} // namespace status

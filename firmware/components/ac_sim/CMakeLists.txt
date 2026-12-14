# Nep-airco: implementeert ac_driver.h zonder hardware. Alleen voor testbuilds
# (idf.py -B build-sim -DAC_DRIVER=sim build).
idf_component_register(
    SRCS "ac_driver_sim.cpp"
    REQUIRES ac_driver esp_timer
)

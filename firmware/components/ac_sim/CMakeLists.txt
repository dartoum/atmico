# Nep-airco: implementeert ac_driver.h zonder hardware. Alleen voor testbuilds:
#   netjes:  idf.py -B build-sim -DAC_DRIVER=sim build
#   storing: idf.py -B build-sim-storing -DAC_DRIVER=sim -DAC_SIM_CHAOS=ON build
idf_component_register(
    SRCS "ac_driver_sim.cpp"
    REQUIRES ac_driver esp_timer esp_hw_support
)

if(AC_SIM_CHAOS)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE AC_SIM_CHAOS=1)
endif()

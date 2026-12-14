# Matter-firmware voor airco's. Bouwen: zie README.md in deze map.
cmake_minimum_required(VERSION 3.5)

if(NOT DEFINED ENV{ESP_MATTER_PATH})
    message(FATAL_ERROR "Zet ESP_MATTER_PATH naar de esp-matter-map (source export.sh van esp-matter)")
endif()

# Geen devkit-HAL: die zet een LED op GPIO48, en dat is MOSI op de airco-controller.
set(ENV{ESP_MATTER_DEVICE_PATH} $ENV{ESP_MATTER_PATH}/device_hal/device/hollow)

if(NOT DEFINED CLI_PROJECT_VER)
    set(PROJECT_VER "0.1.0")
else()
    set(PROJECT_VER "${CLI_PROJECT_VER}")
endif()
if(NOT DEFINED CLI_PROJECT_VER_NUMBER)
    set(PROJECT_VER_NUMBER 1)
else()
    set(PROJECT_VER_NUMBER "${CLI_PROJECT_VER_NUMBER}")
endif()

set(ESP_MATTER_PATH $ENV{ESP_MATTER_PATH})
set(MATTER_SDK_PATH ${ESP_MATTER_PATH}/connectedhomeip/connectedhomeip)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
include(${ESP_MATTER_PATH}/examples/common/cmake_common/components_include.cmake)
include($ENV{ESP_MATTER_DEVICE_PATH}/esp_matter_device.cmake)

set(EXTRA_COMPONENT_DIRS
    "${ESP_MATTER_PATH}/examples/common"
    "${MATTER_SDK_PATH}/config/esp32/components"
    "${ESP_MATTER_PATH}/components"
    "${ESP_MATTER_PATH}/device_hal/device"
    ${extra_components_dirs_append})

# Welke airco-driver: mhi (standaard) of sim (nep-airco, testen zonder airco).
# Bijv.: idf.py -B build-sim -DAC_DRIVER=sim build
set(AC_DRIVER "mhi" CACHE STRING "Airco-driver: mhi of sim")
set_property(CACHE AC_DRIVER PROPERTY STRINGS mhi sim)
if(AC_DRIVER STREQUAL "sim")
    set(EXCLUDE_COMPONENTS mhi_ac)
elseif(AC_DRIVER STREQUAL "mhi")
    set(EXCLUDE_COMPONENTS ac_sim)
else()
    message(FATAL_ERROR "Onbekende AC_DRIVER '${AC_DRIVER}' (kies mhi of sim)")
endif()
message(STATUS "open-airco: airco-driver = ${AC_DRIVER}")

project(open-airco)

idf_build_set_property(CXX_COMPILE_OPTIONS "-std=gnu++17;-Os;-DCHIP_HAVE_CONFIG_H;-Wno-overloaded-virtual" APPEND)
idf_build_set_property(C_COMPILE_OPTIONS "-Os" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-format-nonliteral;-Wno-format-security" APPEND)

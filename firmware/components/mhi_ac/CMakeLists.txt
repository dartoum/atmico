# MHI-merkdriver. De vier MHI-AC-*-bestanden komen uit hberntsen/mhi-ac-ctrl-esp32,
# commit 1e33554041391d5c63a1c46a5d4537e2c83da2e5 (master van 2026-11-02).
# Licentie: MIT, zie LICENSE in deze map. Eén eigen aanpassing, gemarkeerd met
# "open-airco:": last_valid_frame_get() (tijd van het laatste geldige frame).
# Bij het overnemen van een nieuwere versie die aanpassing opnieuw toevoegen.
# ac_driver_mhi.cpp is eigen code en implementeert ac_driver.h (component ac_driver).
idf_component_register(
    SRCS "MHI-AC-Ctrl-core.cpp" "ac_driver_mhi.cpp"
    PRIV_INCLUDE_DIRS "."
    REQUIRES ac_driver esp_driver_spi esp_driver_gpio esp_driver_rmt esp_timer
)

# De core gebruikt C++20 (<span>, <ranges>); main/ ziet alleen ac_driver.h (C++17).
target_compile_options(${COMPONENT_LIB} PRIVATE "-std=gnu++20")

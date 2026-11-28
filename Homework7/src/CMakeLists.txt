idf_component_register(
    SRCS
        "main.cpp"
        "lcd.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES
        esp_driver_gpio
        esp_rom
        freertos
        log
)
idf_component_register(
    SRCS
        "main.cpp"
        "lcd.cpp"
        "buzzer.cpp"
        "button.cpp"
    INCLUDE_DIRS "." "../include"
    PRIV_REQUIRES
        esp_driver_gpio
        esp_driver_ledc
        esp_rom
        esp_timer
        freertos
        log
)
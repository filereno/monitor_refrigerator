idf_component_register(SRCS "sensores_esp.c"
                    INCLUDE_DIRS "include"
                    REQUIRES esp_adc esp_hw_support driver esp_driver_gpio)

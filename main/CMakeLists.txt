idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    PRIV_REQUIRES wifi_esp mqtt_esp sensores_esp cjson)

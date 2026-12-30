idf_component_register(SRCS "refresh.c"
                    INCLUDE_DIRS "include"
                    PRIV_REQUIRES driver encoder
                    REQUIRES nvs_flash esp_event esp_timer buffer output esp_driver_gpio)

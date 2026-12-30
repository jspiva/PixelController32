idf_component_register(SRCS "ethernet.c"
                    INCLUDE_DIRS "include"
                    PRIV_REQUIRES driver esp_eth w5500
                    REQUIRES driver esp_event nvs_flash esp_netif esp_driver_gpio)

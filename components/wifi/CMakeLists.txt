idf_component_register(SRCS "wifi.c"
                    INCLUDE_DIRS "include"
                    PRIV_REQUIRES driver esp_wifi
                    REQUIRES driver esp_event nvs_flash esp_netif)

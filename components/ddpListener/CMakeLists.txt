idf_component_register(SRCS "ddpListener.c"
                    INCLUDE_DIRS "include"
                    PRIV_REQUIRES driver input
                    REQUIRES nvs_flash buffer cjson esp_netif)

idf_component_register(SRCS "output.c"
                    INCLUDE_DIRS "include"
                    PRIV_REQUIRES driver
                    REQUIRES nvs_flash)

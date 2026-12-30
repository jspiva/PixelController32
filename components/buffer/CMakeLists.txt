idf_component_register(SRCS "buffer.c"
                    INCLUDE_DIRS "include"
                    PRIV_REQUIRES driver
                    REQUIRES nvs_flash input output)

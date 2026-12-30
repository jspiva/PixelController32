idf_component_register(SRCS "http_setting_ethernet.c" "http_setting_wifi.c" "http_setting_buffer.c" "http_setting_output.c" "http_setting_input.c" "http_setting.c" "http.c"
                    INCLUDE_DIRS "include"
#                    EMBED_TXTFILES "certs/cacert.pem"
#                                   "certs/prvtkey.pem"
                    PRIV_REQUIRES driver esp_wifi esp_eth refresh encoder input
                    REQUIRES esp_http_server cjson spiffs nvs_flash vfs)
              
    set(WEB_SRC_DIR "${CMAKE_SOURCE_DIR}/web/www")
    set(WEB_GZIP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/www")

    cmake_minimum_required(VERSION 3.16)

    # Add a custom target to run the npm build command
    add_custom_target(npm_build ALL
        COMMAND npm run build
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/web
        COMMENT "Running npm build"
    )

    file(MAKE_DIRECTORY ${WEB_GZIP_DIR})

    add_custom_target(gzip_files ALL
        DEPENDS npm_build
        COMMAND ${CMAKE_COMMAND} -E remove_directory ${WEB_GZIP_DIR}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${WEB_GZIP_DIR}
        COMMAND ${CMAKE_COMMAND}
                -DWEB_SRC_DIR=${WEB_SRC_DIR}
                -DWEB_GZIP_DIR=${WEB_GZIP_DIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/gzip_www.cmake
        COMMENT "Gzipping web/www"
    )

    spiffs_create_partition_image(www ${WEB_GZIP_DIR} FLASH_IN_PROJECT DEPENDS gzip_files)
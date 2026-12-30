idf_component_register(SRCS "http_setting_ethernet.c" "http_setting_wifi.c" "http_setting_buffer.c" "http_setting_output.c" "http_setting_input.c" "http_setting.c" "http.c"
                    INCLUDE_DIRS "include"
                    EMBED_TXTFILES "certs/cacert.pem"
                                   "certs/prvtkey.pem"
                    PRIV_REQUIRES driver esp_wifi esp_eth refresh encoder input
                    REQUIRES esp_http_server cjson spiffs nvs_flash vfs)
              
    set(WEB_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/www")
    set(WEB_GZIP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/gzip")

    cmake_minimum_required(VERSION 3.16)

    # Add a custom target to run the npm build command
    add_custom_target(npm_build ALL
        COMMAND npm run build
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} # Adjust if your package.json is in a different directory
        COMMENT "Running npm build"
    )

    # Clean the gzip directory
    add_custom_target(clean_gzip ALL
        COMMAND ${CMAKE_COMMAND} -E remove "${WEB_GZIP_DIR}/*"
        COMMENT "Cleaning gzip directory"
    )

    ## Collect the files that need to be zipped
    #file(GLOB_RECURSE WEB_FILES ${WEB_SRC_DIR}/*.js ${WEB_SRC_DIR}/*.css ${WEB_SRC_DIR}/*.html ${WEB_SRC_DIR}/*.svg ${WEB_SRC_DIR}/*.png)
    file(GLOB_RECURSE WEB_FILES ${WEB_SRC_DIR}/*.*)

    ## Add a custom command to gzip the files
    foreach(file ${WEB_FILES})
        get_filename_component(filename ${file} NAME)
        get_filename_component(dir ${file} DIRECTORY)
        file(RELATIVE_PATH rel_dir ${WEB_SRC_DIR} ${dir})
        set(dir_path ${WEB_GZIP_DIR}/${rel_dir})

        # Create the directory command
        add_custom_command(
            OUTPUT ${dir_path}
            COMMAND ${CMAKE_COMMAND} -E make_directory  ${dir_path}
            COMMENT "Creating directory ${WEB_GZIP_DIR}/${rel_dir}"
        )

        # Add the gzip command wiht directory dependency
        add_custom_command(
            OUTPUT ${dir_path}/${filename}.gz
            COMMAND ${CMAKE_COMMAND} -E echo "Gzipping ${file}"
            COMMAND gzip -c -f -v -9 -k ${file} > ${dir_path}/${filename}.gz
            DEPENDS ${file} ${dir_path}
            COMMENT "Gzipping ${filename}"
        )
        list(APPEND GZIPPED_FILES ${dir_path}/${filename}.gz)
    endforeach()

    ## Add a custom target to depend on the gzipped files
    add_custom_target(gzip_files ALL DEPENDS ${GZIPPED_FILES})

    if(EXISTS ${WEB_GZIP_DIR})
        spiffs_create_partition_image(www ${WEB_GZIP_DIR} FLASH_IN_PROJECT)
    else()
        message(FATAL_ERROR "${WEB_GZIP_DIR} doesn't exit. Please run 'npm run build' in ${WEB_GZIP_DIR}")
    endif()
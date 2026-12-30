file(GLOB_RECURSE WEB_FILES "${WEB_SRC_DIR}/*.*")

foreach(file ${WEB_FILES})
    get_filename_component(filename "${file}" NAME)
    get_filename_component(dir "${file}" DIRECTORY)
    file(RELATIVE_PATH rel_dir "${WEB_SRC_DIR}" "${dir}")
    set(dir_path "${WEB_GZIP_DIR}/${rel_dir}")
    file(MAKE_DIRECTORY "${dir_path}")

    execute_process(
        COMMAND gzip -c -f -9 "${file}"
        OUTPUT_FILE "${dir_path}/${filename}.gz"
        RESULT_VARIABLE gzip_result
    )

    if(NOT gzip_result EQUAL 0)
        message(FATAL_ERROR "Failed to gzip ${file}")
    endif()
endforeach()

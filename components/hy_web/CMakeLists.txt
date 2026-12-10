idf_component_register(
    SRCS
        "src/server.c"
        "src/session.c"
        "src/ws.c"
        "src/h_core.c"
        "src/h_util.c"
        "src/h_meds.c"
        "src/h_log.c"
        "src/h_settings.c"
        "src/h_wifi.c"
        "src/h_backup.c"
        "src/h_ota.c"
        "src/h_update.c"
        "src/h_cabinet.c"
        "src/h_integ.c"
    INCLUDE_DIRS
        "include"
    PRIV_INCLUDE_DIRS
        "src"
    REQUIRES
        hy_core
        hy_job
        hy_integ
        esp_common
    PRIV_REQUIRES
        app_update
        esp_http_server
        esp_app_format
        esp_timer
        freertos
        lwip
        mbedtls
        nvs_flash
        hy_audio
        hy_board
        hy_clock
        hy_motion
        hy_net
        hy_power
        hy_sched
        hy_store
        hy_update
        lvgl__lvgl
        espressif__cjson
    WHOLE_ARCHIVE
)

# The web UI bundle: tools/web_bundle.py gzips web/ into a C table whenever a file under web/ or the script changes.
# The script fails the build when the gzipped total is above 200 KB.
idf_build_get_property(project_dir PROJECT_DIR)
idf_build_get_property(python PYTHON)
file(GLOB_RECURSE web_sources CONFIGURE_DEPENDS "${project_dir}/web/*")
set(web_assets_c "${CMAKE_CURRENT_BINARY_DIR}/web_assets.c")
add_custom_command(
    OUTPUT "${web_assets_c}"
    COMMAND "${python}" "${project_dir}/tools/web_bundle.py" --src "${project_dir}/web" --out "${web_assets_c}"
    DEPENDS ${web_sources} "${project_dir}/tools/web_bundle.py"
    COMMENT "Bundling the web UI"
    VERBATIM)
target_sources(${COMPONENT_LIB} PRIVATE "${web_assets_c}")

# The git commit of the build, for GET /api/info. A custom target runs on every build, not only at configure time,
# and rewrites the header only when the commit or the dirty flag changed, so an unchanged tree does not recompile or relink.
set(gitinfo_dir "${CMAKE_CURRENT_BINARY_DIR}/gen")
set(gitinfo_h "${gitinfo_dir}/hy_gitinfo.h")
file(MAKE_DIRECTORY "${gitinfo_dir}")
add_custom_target(hy_gitinfo
    COMMAND "${CMAKE_COMMAND}" "-DREPO=${project_dir}" "-DOUT=${gitinfo_h}" -P "${CMAKE_CURRENT_LIST_DIR}/cmake/gitinfo.cmake"
    BYPRODUCTS "${gitinfo_h}"
    COMMENT "Reading the git commit"
    VERBATIM)
add_dependencies(${COMPONENT_LIB} hy_gitinfo)
target_include_directories(${COMPONENT_LIB} PRIVATE "${gitinfo_dir}")

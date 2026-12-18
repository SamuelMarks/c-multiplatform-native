target_sources(cmn PRIVATE
    cmn_linux_app.c
    cmn_linux_window.c
    cmn_linux_widget.c
    cmn_linux_extended.c
)

if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN AND NOT ANDROID)
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(GTK3 QUIET IMPORTED_TARGET gtk+-3.0)
    endif()
    if(TARGET PkgConfig::GTK3)
        target_compile_definitions(cmn PRIVATE CMN_HAS_GTK3=1)
        target_link_libraries(cmn PRIVATE PkgConfig::GTK3)
    endif()
endif()

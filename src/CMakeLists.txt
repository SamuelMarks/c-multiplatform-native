add_library(cmn
    error.c
    memory.c
    string_safe.c
    signals.c
    form.c
    router.c
    a11y_i18n.c
    automation.c
    widget.c
    widget_toggles.c
    widget_selectors.c
    widget_views.c
    widget_extended.c
    layout.c
    layout_flex.c
    layout_grid.c
    handle_map.c
    room.c
)
add_library(cmn::cmn ALIAS cmn)

cmn_configure_target(cmn)

if(WIN32 AND BUILD_SHARED_LIBS)
    set_property(TARGET cmn PROPERTY WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

target_include_directories(cmn
    PUBLIC
        "$<BUILD_INTERFACE:${cmn_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:include>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
)

add_subdirectory(backends)

target_link_libraries(cmn
    PUBLIC
        cfc::cfc
        c-orm
    PRIVATE
        c89stringutils
)

if(_CMN_STATIC_CAH_IN_DLL)
    target_link_libraries(cmn PRIVATE c-abstract-http)
    target_include_directories(cmn PUBLIC
        "$<TARGET_PROPERTY:c-abstract-http,INTERFACE_INCLUDE_DIRECTORIES>"
    )
else()
    target_link_libraries(cmn PUBLIC c-abstract-http)
endif()

if(_CMN_SINGLE_THREADED)
    target_compile_definitions(cmn PUBLIC CMN_SINGLE_THREADED=1)
elseif(TARGET Threads::Threads)
    target_link_libraries(cmn PUBLIC Threads::Threads)
endif()

if(TARGET cmn_coverage_flags)
    target_link_libraries(cmn PRIVATE "$<BUILD_INTERFACE:cmn_coverage_flags>")
endif()

if(CMN_TESTING_HOOKS)
    target_compile_definitions(cmn PRIVATE CMN_TESTING=1)
endif()

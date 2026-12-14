target_sources(cmn PRIVATE
    cmn_android_app.c
    cmn_android_widget.c
    cmn_android_a11y.c
    cmn_android_automation.c
)

target_include_directories(cmn PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(cmn PRIVATE
    jnigraphics
    android
    log
)

target_sources(cmn PRIVATE
    cmn_win32_app.c
    cmn_win32_window.c
    cmn_win32_widget.c
    cmn_win32_extended.c
)

target_link_libraries(cmn PRIVATE
    user32
    gdi32
    comctl32
    comdlg32
    ole32
)

target_sources(cmn PRIVATE
    cmn_web_app.c
    cmn_web_window.c
    cmn_web_widget.c
    cmn_web_extended.c
)

target_compile_options(cmn PRIVATE "-fdollars-in-identifiers")

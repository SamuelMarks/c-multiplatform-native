target_sources(cmn PRIVATE
    cmn_web_app.c
    cmn_web_widget.c
)

target_compile_options(cmn PRIVATE "-fdollars-in-identifiers")

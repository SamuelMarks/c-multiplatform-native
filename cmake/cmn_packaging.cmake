include_guard(GLOBAL)

option(CMN_PACKAGE_DMG "Generate macOS .dmg disk images during post-build packaging" OFF)

function(cmn_package_macos_app TARGET_NAME ICON_PNG_PATH)
    if(NOT (APPLE AND NOT IOS) OR CMAKE_C_COMPILER_ID STREQUAL "GNU")
        return()
    endif()

    set(_plist_file "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}_Info.plist")
    file(WRITE "${_plist_file}"
"<?xml version=\"1.0\" encoding=\"UTF-8\"?>
<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">
<plist version=\"1.0\">
<dict>
    <key>CFBundleExecutable</key>
    <string>${TARGET_NAME}</string>
    <key>CFBundleIdentifier</key>
    <string>com.example.${TARGET_NAME}</string>
    <key>CFBundleName</key>
    <string>${TARGET_NAME}</string>
    <key>CFBundleIconFile</key>
    <string>AppIcon.icns</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>NSHighResolutionCapable</key>
    <true/>
</dict>
</plist>
")
    set_target_properties("${TARGET_NAME}" PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST "${_plist_file}"
    )

    if(ICON_PNG_PATH)
        set(_iconset "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}_AppIcon.iconset")
        set(_icns "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}_AppIcon.icns")
        add_custom_command(TARGET "${TARGET_NAME}" POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${_iconset}"
            COMMAND sips -z 16 16     "${ICON_PNG_PATH}" --out "${_iconset}/icon_16x16.png"
            COMMAND sips -z 32 32     "${ICON_PNG_PATH}" --out "${_iconset}/icon_16x16@2x.png"
            COMMAND sips -z 32 32     "${ICON_PNG_PATH}" --out "${_iconset}/icon_32x32.png"
            COMMAND sips -z 64 64     "${ICON_PNG_PATH}" --out "${_iconset}/icon_32x32@2x.png"
            COMMAND sips -z 128 128   "${ICON_PNG_PATH}" --out "${_iconset}/icon_128x128.png"
            COMMAND sips -z 256 256   "${ICON_PNG_PATH}" --out "${_iconset}/icon_128x128@2x.png"
            COMMAND sips -z 256 256   "${ICON_PNG_PATH}" --out "${_iconset}/icon_256x256.png"
            COMMAND sips -z 512 512   "${ICON_PNG_PATH}" --out "${_iconset}/icon_256x256@2x.png"
            COMMAND sips -z 512 512   "${ICON_PNG_PATH}" --out "${_iconset}/icon_512x512.png"
            COMMAND sips -z 1024 1024 "${ICON_PNG_PATH}" --out "${_iconset}/icon_512x512@2x.png"
            COMMAND iconutil -c icns "${_iconset}" -o "${_icns}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_BUNDLE_CONTENT_DIR:${TARGET_NAME}>/Resources"
            COMMAND "${CMAKE_COMMAND}" -E copy "${_icns}" "$<TARGET_BUNDLE_CONTENT_DIR:${TARGET_NAME}>/Resources/AppIcon.icns"
            VERBATIM
        )
    endif()

    find_program(_cmn_codesign_prog codesign)
    if(_cmn_codesign_prog)
        add_custom_command(TARGET "${TARGET_NAME}" POST_BUILD
            COMMAND "${_cmn_codesign_prog}" --force --deep -s "-" "$<TARGET_BUNDLE_DIR:${TARGET_NAME}>"
            VERBATIM
        )
    endif()

    if(CMN_PACKAGE_DMG)
        find_program(_cmn_hdiutil_prog hdiutil)
        if(_cmn_hdiutil_prog)
            set(_dmg_root "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}_dmg_root")
            add_custom_command(TARGET "${TARGET_NAME}" POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_dmg_root}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${_dmg_root}"
                COMMAND "${CMAKE_COMMAND}" -E copy_directory "$<TARGET_BUNDLE_DIR:${TARGET_NAME}>" "${_dmg_root}/${TARGET_NAME}.app"
                COMMAND "${_cmn_hdiutil_prog}" create -volname "${TARGET_NAME}" -srcfolder "${_dmg_root}" -ov -format UDZO "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.dmg"
                VERBATIM
            )
        endif()
    endif()
endfunction()

function(cmn_package_windows_exe TARGET_NAME)
    if(NOT WIN32)
        return()
    endif()

    if(CMAKE_RC_COMPILER)
        set(_manifest_file "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.manifest")
        set(_rc_file "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.rc")
        file(WRITE "${_manifest_file}"
"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>
<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">
  <dependency>
    <dependentAssembly>
      <assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\" processorArchitecture=\"*\" publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/>
    </dependentAssembly>
  </dependency>
  <application xmlns=\"urn:schemas-microsoft-com:asm.v3\">
    <windowsSettings>
      <dpiAware xmlns=\"http://schemas.microsoft.com/SMI/2005/WindowsSettings\">true/PM</dpiAware>
      <dpiAwareness xmlns=\"http://schemas.microsoft.com/SMI/2016/WindowsSettings\">PerMonitorV2, PerMonitor</dpiAwareness>
    </windowsSettings>
  </application>
</assembly>
")
        file(WRITE "${_rc_file}" "1 24 \"${TARGET_NAME}.manifest\"\n")
        target_sources("${TARGET_NAME}" PRIVATE "${_rc_file}")
        if(MSVC)
            target_link_options("${TARGET_NAME}" PRIVATE "/MANIFEST:NO")
        endif()
    endif()
endfunction()

function(cmn_package_linux_app TARGET_NAME)
    if(NOT (UNIX AND NOT APPLE AND NOT ANDROID AND NOT EMSCRIPTEN AND NOT CYGWIN))
        return()
    endif()

    set(_desktop_file "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.desktop")
    set(_appdir "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.AppDir")
    file(WRITE "${_desktop_file}"
"[Desktop Entry]
Name=${TARGET_NAME}
Exec=${TARGET_NAME}
Icon=${TARGET_NAME}
Type=Application
Terminal=false
")
    add_custom_command(TARGET "${TARGET_NAME}" POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_appdir}/usr/bin"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_appdir}/usr/share/applications"
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:${TARGET_NAME}>" "${_appdir}/usr/bin/"
        COMMAND "${CMAKE_COMMAND}" -E copy "${_desktop_file}" "${_appdir}/usr/share/applications/"
        VERBATIM
    )
endfunction()

function(cmn_package_android_apk TARGET_NAME)
    if(NOT ANDROID)
        return()
    endif()

    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}_AndroidManifest.xml"
"<?xml version=\"1.0\" encoding=\"utf-8\"?>
<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\" package=\"com.example.${TARGET_NAME}\">
    <application android:label=\"${TARGET_NAME}\" android:hasCode=\"false\">
        <activity android:name=\"android.app.NativeActivity\" android:exported=\"true\">
            <meta-data android:name=\"android.app.lib_name\" android:value=\"${TARGET_NAME}\" />
            <intent-filter>
                <action android:name=\"android.intent.action.MAIN\" />
                <category android:name=\"android.intent.category.LAUNCHER\" />
            </intent-filter>
        </activity>
    </application>
</manifest>
")
endfunction()

function(cmn_package_ios_ipa TARGET_NAME)
    if(NOT (APPLE AND IOS))
        return()
    endif()

    set(_plist_file "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}_Info.plist")
    set(_payload_dir "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}_Payload/Payload")
    file(WRITE "${_plist_file}"
"<?xml version=\"1.0\" encoding=\"UTF-8\"?>
<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">
<plist version=\"1.0\">
<dict>
    <key>CFBundleExecutable</key>
    <string>${TARGET_NAME}</string>
    <key>CFBundleIdentifier</key>
    <string>com.example.${TARGET_NAME}</string>
    <key>CFBundleName</key>
    <string>${TARGET_NAME}</string>
    <key>UIRequiresFullScreen</key>
    <true/>
</dict>
</plist>
")
    set_target_properties("${TARGET_NAME}" PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST "${_plist_file}"
    )
    add_custom_command(TARGET "${TARGET_NAME}" POST_BUILD
        COMMAND codesign --force --sign "-" "$<TARGET_BUNDLE_DIR:${TARGET_NAME}>"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_payload_dir}"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "$<TARGET_BUNDLE_DIR:${TARGET_NAME}>" "${_payload_dir}/${TARGET_NAME}.app"
        COMMAND "${CMAKE_COMMAND}" -E tar "cf" "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.ipa" --format=zip "${_payload_dir}"
        VERBATIM
    )
endfunction()

function(cmn_package_web_bundle TARGET_NAME)
    if(NOT EMSCRIPTEN)
        return()
    endif()

    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.html"
"<!DOCTYPE html>
<html>
<body>
    <canvas id=\"canvas\" oncontextmenu=\"event.preventDefault()\"></canvas>
    <script type=\"text/javascript\">
        var Module = {
            canvas: (function() { return document.getElementById('canvas'); })()
        };
    </script>
    <script async type=\"text/javascript\" src=\"${TARGET_NAME}.js\"></script>
</body>
</html>
")
endfunction()

function(cmn_package_app TARGET_NAME)
    cmake_parse_arguments(ARG "" "ICON" "" ${ARGN})
    if(APPLE AND IOS)
        cmn_package_ios_ipa("${TARGET_NAME}")
    elseif(APPLE)
        cmn_package_macos_app("${TARGET_NAME}" "${ARG_ICON}")
    elseif(WIN32)
        cmn_package_windows_exe("${TARGET_NAME}")
    elseif(EMSCRIPTEN)
        cmn_package_web_bundle("${TARGET_NAME}")
    elseif(ANDROID)
        cmn_package_android_apk("${TARGET_NAME}")
    elseif(UNIX)
        cmn_package_linux_app("${TARGET_NAME}")
    endif()
endfunction()

function(cmn_create_bundle TARGET_NAME)
    if(APPLE AND NOT IOS)
        cmn_package_macos_app("${TARGET_NAME}" "")
    elseif(WIN32)
        set_target_properties("${TARGET_NAME}" PROPERTIES WIN32_EXECUTABLE TRUE)
        cmn_package_windows_exe("${TARGET_NAME}")
    endif()
endfunction()

function(cmn_configure_install)
    if(NOT CMN_INSTALL)
        return()
    endif()

    if(_CMN_IS_DOS AND NOT DEFINED CMAKE_INSTALL_LIBDIR)
        set(CMAKE_INSTALL_LIBDIR "lib" CACHE PATH "Object code libraries")
    endif()
    include(GNUInstallDirs)

    install(TARGETS cmn
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )
    install(DIRECTORY "${cmn_SOURCE_DIR}/include/cmn"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )

    if(CMN_IS_TOP_LEVEL AND NOT _CMN_IS_DOS)
        set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
        set(CPACK_PACKAGE_VENDOR "SamuelMarks")
        set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
        if(WIN32)
            set(CPACK_GENERATOR "ZIP")
        elseif(UNIX AND NOT APPLE AND NOT ANDROID AND NOT EMSCRIPTEN AND NOT CYGWIN)
            set(CPACK_GENERATOR "TGZ")
            set(CPACK_PACKAGE_CONTACT "https://github.com/SamuelMarks/c-multiplatform-native")
        endif()
        include(CPack)
    endif()
endfunction()

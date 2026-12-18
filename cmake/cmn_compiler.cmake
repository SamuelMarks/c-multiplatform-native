include_guard(GLOBAL)

# ==============================================================================
# Toolchain & Frontend Detection
# ==============================================================================
set(_CMN_IS_DOS FALSE)
if(CMAKE_SYSTEM_NAME STREQUAL "DOS" OR DOS)
    set(_CMN_IS_DOS TRUE)
endif()

set(_CMN_IS_WATCOM FALSE)
set(_CMN_IS_WATCOM_16 FALSE)
set(_CMN_IS_MSVC_FRONTEND FALSE)
set(_CMN_IS_GNU_FRONTEND FALSE)

if(CMAKE_C_COMPILER_ID MATCHES "Watcom")
    set(_CMN_IS_WATCOM TRUE)
    get_filename_component(_cmn_ow_cc "${CMAKE_C_COMPILER}" NAME)
    if(_cmn_ow_cc MATCHES "^wcl(\\.exe)?$"
       OR CMAKE_SYSTEM_PROCESSOR STREQUAL "I86"
       OR (DEFINED CMAKE_SIZEOF_VOID_P AND CMAKE_SIZEOF_VOID_P EQUAL 2))
        set(_CMN_IS_WATCOM_16 TRUE)
    endif()
    unset(_cmn_ow_cc)
elseif(MSVC AND NOT CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
    set(_CMN_IS_MSVC_FRONTEND TRUE)
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang|ARMClang|LCC"
       OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
    set(_CMN_IS_GNU_FRONTEND TRUE)
endif()

if(MSVC AND CMAKE_HOST_UNIX)
    # Wine MSVC expects standard -I rather than host-path -external:I flags
    set(CMAKE_INCLUDE_SYSTEM_FLAG_C "-I")
    if(POLICY CMP0141 AND (NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT OR "${CMAKE_MSVC_DEBUG_INFORMATION_FORMAT}" STREQUAL ""))
        set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
    endif()
    if("${CMAKE_C_CL_SHOWINCLUDES_PREFIX}" STREQUAL "")
        set(CMAKE_C_CL_SHOWINCLUDES_PREFIX "Note: including file: ")
        set(CMAKE_CL_SHOWINCLUDES_PREFIX "Note: including file: ")
    endif()
endif()

# ==============================================================================
# Incoming CLI Flag Isolation (Prevent Leakage Into FetchContent Dependencies)
# ==============================================================================
if("${CMAKE_C_FLAGS};${CMAKE_C_FLAGS_DEBUG}" MATCHES "(--coverage|-fprofile-arcs|-ftest-coverage)")
    set(CMN_ENABLE_COVERAGE ON)
endif()
foreach(_cov_var
    CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
    CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_C_FLAGS_MINSIZEREL
    CMAKE_EXE_LINKER_FLAGS CMAKE_EXE_LINKER_FLAGS_DEBUG
    CMAKE_SHARED_LINKER_FLAGS CMAKE_SHARED_LINKER_FLAGS_DEBUG)
    if(DEFINED ${_cov_var})
        string(REGEX REPLACE "(--coverage|-fprofile-arcs|-ftest-coverage)" "" ${_cov_var} "${${_cov_var}}")
    endif()
endforeach()

# Ensure uniform Large Memory Model (-ml) across 16-bit DOS subprojects so far-pointer ABIs match
if(CMN_IS_TOP_LEVEL AND _CMN_IS_WATCOM)
    if(_CMN_IS_WATCOM_16)
        string(REGEX REPLACE "(^| )-m[smch]( |$)" "\\1-ml\\2" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
        if(NOT CMAKE_C_FLAGS MATCHES "(^| )-m[lh]( |$)")
            string(APPEND CMAKE_C_FLAGS " -ml")
        endif()
        string(REGEX REPLACE "(^| )-zc( |$)" " " CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
        string(REPLACE "-d2" "-d0" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
        string(REPLACE "-od" "-os" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    endif()
    if(_CMN_IS_DOS)
        foreach(_ow_link_var CMAKE_EXE_LINKER_FLAGS CMAKE_EXE_LINKER_FLAGS_DEBUG CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO)
            if(DEFINED ${_ow_link_var})
                string(REPLACE "debug all" "" ${_ow_link_var} "${${_ow_link_var}}")
            endif()
        endforeach()
    endif()
endif()

# ==============================================================================
# Per-Target MSVC Runtime, Debug Format & Runtime Checks (Zero Global Mutations)
# ==============================================================================
set(_CMN_MSVC_RUNTIME_LIBRARY "")
set(_CMN_MSVC_DEBUG_FORMAT "")
set(_CMN_RTC_FLAG "")
set(_CMN_RTC_CLEAN "")
set(_CMN_RTC_OVERRIDE_ACTIVE FALSE)

if(_CMN_IS_MSVC_FRONTEND)
    if(CMAKE_C_FLAGS MATCHES "[/-]W[0-4]")
        string(REGEX REPLACE "[/-]W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
    endif()

    if(_CMN_CRT_UPPER STREQUAL "STATIC" OR _CMN_CRT_UPPER STREQUAL "MT")
        if(DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "^MultiThreaded(Debug)?$")
            set(_CMN_MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        else()
            set(_CMN_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        endif()
        set(_cmn_effective_crt "Static")
    else()
        if(DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "^MultiThreaded(Debug)?DLL$")
            set(_CMN_MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        else()
            set(_CMN_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
        endif()
        set(_cmn_effective_crt "Shared")
    endif()

    if(POLICY CMP0141
       AND NOT MSVC_VERSION LESS 1600
       AND NOT CMAKE_GENERATOR MATCHES "Visual Studio 8 2005")
        if(DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT AND NOT "${CMAKE_MSVC_DEBUG_INFORMATION_FORMAT}" STREQUAL "")
            set(_CMN_MSVC_DEBUG_FORMAT "${CMAKE_MSVC_DEBUG_INFORMATION_FORMAT}")
        elseif(CMAKE_HOST_UNIX OR CMN_IS_TOP_LEVEL)
            set(_CMN_MSVC_DEBUG_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
        endif()
    endif()

    if(MSVC_VERSION LESS 1600 AND CMN_IS_TOP_LEVEL AND DEFINED ENV{VCINSTALLDIR})
        file(GLOB _cmn_msvc80_dbg_crt "$ENV{VCINSTALLDIR}/redist/Debug_NonRedist/x86/Microsoft.VC80.DebugCRT/*")
        if(_cmn_msvc80_dbg_crt)
            file(MAKE_DIRECTORY "${cmn_BINARY_DIR}/bin")
            file(COPY ${_cmn_msvc80_dbg_crt} DESTINATION "${cmn_BINARY_DIR}/bin")
        endif()
    endif()

    string(TOUPPER "${_cmn_effective_rtc}" _cmn_rtc_upper)
    if(_cmn_rtc_upper STREQUAL "OFF" OR _cmn_rtc_upper STREQUAL "NONE")
        set(_CMN_RTC_OVERRIDE_ACTIVE TRUE)
        set(CMAKE_MSVC_RUNTIME_CHECKS "")
        foreach(_flag_var CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG)
            if(DEFINED ${_flag_var})
                string(REGEX REPLACE "[/-]RTC[1csu]+" "" ${_flag_var} "${${_flag_var}}")
            endif()
        endforeach()
    elseif(NOT "${_cmn_effective_rtc}" STREQUAL "")
        set(_CMN_RTC_OVERRIDE_ACTIVE TRUE)
        set(CMAKE_MSVC_RUNTIME_CHECKS "")
        string(REGEX REPLACE "^/" "" _CMN_RTC_CLEAN "${_cmn_effective_rtc}")
        string(REGEX REPLACE "^[Rr][Tt][Cc]" "" _CMN_RTC_CLEAN "${_CMN_RTC_CLEAN}")
        set(_CMN_RTC_FLAG "/RTC${_CMN_RTC_CLEAN}")
        foreach(_flag_var CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG)
            if(DEFINED ${_flag_var})
                string(REGEX REPLACE "([/-]RTC[1csu]+|[/-]O(1|2|x|b1|b2)|[/-]GL)" "" ${_flag_var} "${${_flag_var}}")
            endif()
        endforeach()
    endif()
endif()

# ==============================================================================
# Per-Target IPO / LTO Detection
# ==============================================================================
set(_CMN_IPO_SUPPORTED FALSE)
set(_CMN_USE_LLD FALSE)
    if((${PROJECT_NAME}_LTO OR CDD_LTO OR CMAKE_INTERPROCEDURAL_OPTIMIZATION)
   AND "${_CMN_RTC_FLAG}" STREQUAL ""
   AND NOT _CMN_IS_WATCOM
   AND NOT _CMN_IS_DOS
   AND NOT (APPLE AND CMAKE_C_COMPILER_ID STREQUAL "GNU"))
    if(CMAKE_C_COMPILER_ID STREQUAL "Clang" AND NOT APPLE AND NOT MSVC AND NOT WIN32)
        find_program(_cmn_lld_prog NAMES ld.lld lld)
        if(_cmn_lld_prog)
            set(_CMN_USE_LLD TRUE)
        endif()
    endif()
    include(CheckIPOSupported)
    if(_CMN_USE_LLD)
        set(_cmn_saved_exe_lf "${CMAKE_EXE_LINKER_FLAGS}")
        set(_cmn_saved_sh_lf "${CMAKE_SHARED_LINKER_FLAGS}")
        string(APPEND CMAKE_EXE_LINKER_FLAGS " -fuse-ld=lld")
        string(APPEND CMAKE_SHARED_LINKER_FLAGS " -fuse-ld=lld")
    endif()
    check_ipo_supported(RESULT _CMN_IPO_SUPPORTED OUTPUT _CMN_IPO_ERR LANGUAGES C)
    if(_CMN_USE_LLD)
        set(CMAKE_EXE_LINKER_FLAGS "${_cmn_saved_exe_lf}")
        set(CMAKE_SHARED_LINKER_FLAGS "${_cmn_saved_sh_lf}")
        unset(_cmn_saved_exe_lf)
        unset(_cmn_saved_sh_lf)
    endif()
    if(NOT _CMN_IPO_SUPPORTED)
        message(WARNING "IPO/LTO requested for cmn, but not supported by toolchain: ${_CMN_IPO_ERR}")
    endif()
endif()

# ==============================================================================
# Target-Scoped Compiler Warning & Sanitizer Interface Targets
# ==============================================================================
add_library(cmn_build_flags INTERFACE)

if(_CMN_IS_MSVC_FRONTEND)
    target_compile_options(cmn_build_flags INTERFACE
        "/W4"
        "/WX"
        "$<$<VERSION_GREATER_EQUAL:$<C_COMPILER_VERSION>,19.10>:/permissive->"
    )
    if(CMAKE_HOST_UNIX)
        target_link_options(cmn_build_flags INTERFACE "/MANIFEST:NO" "/INCREMENTAL:NO")
    elseif(MSVC_VERSION LESS 1600)
        target_link_options(cmn_build_flags INTERFACE "/MANIFEST:NO")
    endif()
    if(NOT "${_CMN_RTC_FLAG}" STREQUAL "")
        target_compile_options(cmn_build_flags INTERFACE
            "$<$<OR:$<CONFIG:Debug>,$<CONFIG:>>:/Od;/Ob0;${_CMN_RTC_FLAG}>"
        )
    endif()
elseif(_CMN_IS_WATCOM)
    if(_CMN_IS_WATCOM_16)
        target_compile_options(cmn_build_flags INTERFACE "-ml" "-os" "-d0" "-zm" "-zt=32")
    else()
        target_compile_options(cmn_build_flags INTERFACE "-zm" "-zc")
    endif()
    target_compile_options(cmn_build_flags INTERFACE "-w4" "$<$<BOOL:${CMN_IS_TOP_LEVEL}>:-we>")
    target_compile_definitions(cmn_build_flags INTERFACE "__inline__=__inline")
elseif(_CMN_IS_GNU_FRONTEND)
    if(NOT EMSCRIPTEN)
        target_compile_options(cmn_build_flags INTERFACE "-ansi" "-pedantic")
    endif()
    target_compile_options(cmn_build_flags INTERFACE
        "-Wall"
        "-Wextra"
        "-Werror"
        "-Wformat=2"
        "-Wshadow"
        "-Wwrite-strings"
        "-Wstrict-prototypes"
        "-Wmissing-prototypes"
        "-Wmissing-declarations"
        "-Wold-style-definition"
        "-Wredundant-decls"
        "-Wnested-externs"
        "-Wdeclaration-after-statement"
        "-Wvla"
        "-Winit-self"
        "-Wpointer-arith"
        "-Wundef"
        "-Wcast-align"
        "-Wnull-dereference"
        "-Wdouble-promotion"
        "-Wformat-security"
        "$<$<C_COMPILER_ID:Clang,AppleClang>:-Wdocumentation>"
        "$<$<C_COMPILER_ID:Clang,AppleClang>:-Wdocumentation-unknown-command>"
        "$<$<C_COMPILER_ID:Clang,AppleClang>:-Wcomma>"
        "$<$<C_COMPILER_ID:Clang,AppleClang>:-Wunreachable-code>"
    )
    if(MINGW)
        target_compile_definitions(cmn_build_flags INTERFACE "__USE_MINGW_ANSI_STDIO=1")
    endif()
    if(EMSCRIPTEN)
        target_link_options(cmn_build_flags INTERFACE
            "SHELL:-s STACK_SIZE=5MB"
            "SHELL:-s EMULATE_FUNCTION_POINTER_CASTS=1"
            "SHELL:-s EXIT_RUNTIME=1"
        )
        if(NOT _CMN_SINGLE_THREADED)
            target_compile_options(cmn_build_flags INTERFACE "-pthread")
            target_link_options(cmn_build_flags INTERFACE
                "-pthread"
                "SHELL:-s PTHREAD_POOL_SIZE=4"
            )
        endif()
    endif()
    if(CMN_ENABLE_ASAN)
        target_compile_options(cmn_build_flags INTERFACE "-fsanitize=address" "-fno-omit-frame-pointer" "-g")
        target_link_options(cmn_build_flags INTERFACE "-fsanitize=address")
    endif()
    if(CMN_ENABLE_UBSAN)
        target_compile_options(cmn_build_flags INTERFACE "-fsanitize=undefined" "-fno-omit-frame-pointer" "-g")
        target_link_options(cmn_build_flags INTERFACE "-fsanitize=undefined")
    endif()
endif()

if(WIN32)
    if(_CMN_CHARSET_UPPER STREQUAL "UNICODE")
        target_compile_definitions(cmn_build_flags INTERFACE UNICODE _UNICODE)
    else()
        target_compile_definitions(cmn_build_flags INTERFACE _MBCS)
    endif()
endif()

if(_CMN_SINGLE_THREADED)
    target_compile_definitions(cmn_build_flags INTERFACE CMN_SINGLE_THREADED=1)
endif()

if(CMN_IS_TOP_LEVEL AND _CMN_IS_GNU_FRONTEND AND CMN_ENABLE_COVERAGE)
    add_library(cmn_coverage_flags INTERFACE)
    target_compile_options(cmn_coverage_flags INTERFACE "--coverage" "-O0" "-g")
    target_link_options(cmn_coverage_flags INTERFACE "--coverage")
endif()

# ==============================================================================
# DRY Target Configuration Helpers
# ==============================================================================
function(cmn_apply_target_runtime_and_dirs target_name)
    if(_CMN_IS_MSVC_FRONTEND)
        if(NOT "${_CMN_MSVC_RUNTIME_LIBRARY}" STREQUAL "")
            set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_LIBRARY "${_CMN_MSVC_RUNTIME_LIBRARY}")
        endif()
        if(POLICY CMP0141 AND NOT "${_CMN_MSVC_DEBUG_FORMAT}" STREQUAL "")
            set_property(TARGET "${target_name}" PROPERTY MSVC_DEBUG_INFORMATION_FORMAT "${_CMN_MSVC_DEBUG_FORMAT}")
        endif()
        if(POLICY CMP0184 AND _CMN_RTC_OVERRIDE_ACTIVE)
            set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_CHECKS "")
        endif()
    endif()
    if(CMN_IS_TOP_LEVEL)
        file(MAKE_DIRECTORY "${cmn_BINARY_DIR}/bin" "${cmn_BINARY_DIR}/lib")
        set_target_properties("${target_name}" PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${cmn_BINARY_DIR}/bin"
            LIBRARY_OUTPUT_DIRECTORY "${cmn_BINARY_DIR}/lib"
            ARCHIVE_OUTPUT_DIRECTORY "${cmn_BINARY_DIR}/lib"
        )
    endif()
endfunction()

function(cmn_configure_target target_name)
    if(NOT TARGET "${target_name}")
        return()
    endif()
    get_target_property(_tgt_type "${target_name}" TYPE)
    if(_tgt_type STREQUAL "INTERFACE_LIBRARY")
        return()
    endif()

    target_link_libraries("${target_name}" PRIVATE "$<BUILD_INTERFACE:cmn_build_flags>")
    if(TARGET cmn_coverage_flags AND _tgt_type STREQUAL "EXECUTABLE")
        target_link_options("${target_name}" PRIVATE "--coverage")
    endif()

    set_property(TARGET "${target_name}" PROPERTY C_STANDARD 90)
    if(NOT _CMN_IS_WATCOM)
        if(EMSCRIPTEN)
            set_property(TARGET "${target_name}" PROPERTY C_EXTENSIONS ON)
        else()
            set_property(TARGET "${target_name}" PROPERTY C_EXTENSIONS OFF)
        endif()
        if((NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
           AND "c_std_90" IN_LIST CMAKE_C_COMPILE_FEATURES)
            set_property(TARGET "${target_name}" PROPERTY C_STANDARD_REQUIRED ON)
        endif()
    endif()

    if(_tgt_type MATCHES "^(STATIC_LIBRARY|SHARED_LIBRARY|OBJECT_LIBRARY)$")
        if(NOT WIN32 AND NOT CYGWIN AND NOT MINGW AND NOT _CMN_IS_WATCOM AND NOT _CMN_IS_DOS)
            set_property(TARGET "${target_name}" PROPERTY POSITION_INDEPENDENT_CODE ON)
        endif()
    endif()

    if(_CMN_IPO_SUPPORTED)
        set_property(TARGET "${target_name}" PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
        if(_CMN_USE_LLD AND _tgt_type MATCHES "^(EXECUTABLE|SHARED_LIBRARY|MODULE_LIBRARY)$")
            target_link_options("${target_name}" PRIVATE "-fuse-ld=lld")
        endif()
    endif()

    if(EMSCRIPTEN AND _tgt_type STREQUAL "EXECUTABLE")
        target_link_options("${target_name}" PRIVATE "-sSTACK_SIZE=5242880")
    elseif(_CMN_IS_DOS AND _CMN_IS_WATCOM AND _tgt_type STREQUAL "EXECUTABLE")
        target_link_options("${target_name}" PRIVATE "SHELL:opt eliminate")
        if(NOT CMAKE_EXE_LINKER_FLAGS MATCHES "stack=")
            if(_CMN_IS_WATCOM_16)
                target_link_options("${target_name}" PRIVATE "SHELL:option stack=16384")
            else()
                target_link_options("${target_name}" PRIVATE "SHELL:option stack=65536")
            endif()
        endif()
    endif()

    cmn_apply_target_runtime_and_dirs("${target_name}")
endfunction()

function(cmn_add_objc_backend target_name)
    cmake_parse_arguments(ARG "" "FRAMEWORK" "SOURCES" ${ARGN})
    add_library("${target_name}" OBJECT ${ARG_SOURCES})
    set_target_properties("${target_name}" PROPERTIES
        C_STANDARD 99
        POSITION_INDEPENDENT_CODE ON
    )
    target_compile_options("${target_name}" PRIVATE "-fobjc-arc" "-Wall" "-Wextra" "-Werror")
    if(TARGET cmn_coverage_flags)
        target_link_libraries("${target_name}" PRIVATE "$<BUILD_INTERFACE:cmn_coverage_flags>")
    endif()
    if(CMN_TESTING_HOOKS)
        target_compile_definitions("${target_name}" PRIVATE CMN_TESTING=1)
    endif()
    target_include_directories("${target_name}" PRIVATE
        "${cmn_SOURCE_DIR}/include"
        "${cmn_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    # Propagate dependency include dirs and compile definitions via target properties
    # without inheriting C90-only INTERFACE_COMPILE_OPTIONS onto Objective-C (.m) files
    foreach(_objc_dep cfc::cfc c-orm c-abstract-http)
        if(TARGET ${_objc_dep})
            target_include_directories("${target_name}" SYSTEM PRIVATE
                "$<TARGET_PROPERTY:${_objc_dep},INTERFACE_INCLUDE_DIRECTORIES>"
            )
            target_compile_definitions("${target_name}" PRIVATE
                "$<TARGET_PROPERTY:${_objc_dep},INTERFACE_COMPILE_DEFINITIONS>"
            )
        endif()
    endforeach()
    target_sources(cmn PRIVATE "$<TARGET_OBJECTS:${target_name}>")
    if(ARG_FRAMEWORK)
        target_link_libraries(cmn PRIVATE "-framework ${ARG_FRAMEWORK}")
    endif()
endfunction()

function(cmn_add_test_executable target_name)
    cmn_ensure_greatest()
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS;INCLUDES" ${ARGN})
    add_executable("${target_name}" ${ARG_SOURCES})
    cmn_configure_target("${target_name}")
    target_compile_definitions("${target_name}" PRIVATE CMN_TESTING=1 CFC_TESTING=1)
    target_link_libraries("${target_name}" PRIVATE cmn greatest ${ARG_LIBS})
    if(_CMN_STATIC_CAH_IN_DLL)
        # c-abstract-http is linked PRIVATE into cmn DLL on /MT builds; forward headers/defs if needed
        target_include_directories("${target_name}" PRIVATE
            "$<TARGET_PROPERTY:c-abstract-http,INTERFACE_INCLUDE_DIRECTORIES>"
        )
    endif()
    if(ARG_INCLUDES)
        target_include_directories("${target_name}" PRIVATE ${ARG_INCLUDES})
    endif()
    add_test(NAME "${target_name}" COMMAND "${target_name}")
endfunction()

function(cmn_add_example name)
    cmake_parse_arguments(ARG "PACKAGE" "ICON" "LIB_SOURCES;APP_SOURCES;TEST_SOURCES;LIBS" ${ARGN})
    if(NOT ARG_APP_SOURCES)
        set(ARG_APP_SOURCES "src/main.c")
    endif()
    if(NOT ARG_TEST_SOURCES)
        set(ARG_TEST_SOURCES "tests/test_main.c")
    endif()

    add_library("${name}_lib" STATIC ${ARG_LIB_SOURCES})
    cmn_configure_target("${name}_lib")
    target_include_directories("${name}_lib" PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries("${name}_lib" PUBLIC cmn ${ARG_LIBS})

    add_executable("${name}" ${ARG_APP_SOURCES})
    cmn_configure_target("${name}")
    target_link_libraries("${name}" PRIVATE "${name}_lib")

    if(ARG_PACKAGE)
        cmn_package_app("${name}" ICON "${ARG_ICON}")
    endif()

    if(CMN_ENABLE_TESTS OR (NOT CMN_IS_TOP_LEVEL AND BUILD_TESTING))
        enable_testing()
        cmn_add_test_executable("${name}_tests"
            SOURCES ${ARG_TEST_SOURCES}
            LIBS "${name}_lib"
        )
    endif()
endfunction()

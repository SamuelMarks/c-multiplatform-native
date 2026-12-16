cmake_minimum_required(VERSION 3.15...4.0)

foreach(_cmn_pol CMP0069 CMP0076 CMP0077 CMP0091 CMP0092 CMP0126 CMP0135 CMP0141 CMP0184)
    if(POLICY ${_cmn_pol})
        cmake_policy(SET ${_cmn_pol} NEW)
    endif()
endforeach()

# Cross-compilation host guards required before project() compiler detection
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin"
   AND (CMAKE_SYSTEM_NAME STREQUAL "Windows" OR CMAKE_SYSTEM_NAME STREQUAL "DOS"))
    set(CMAKE_OSX_ARCHITECTURES "")
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Windows" AND CMAKE_HOST_UNIX)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
endif()

project(cmn VERSION 0.1.0 LANGUAGES C)

if(DEFINED PROJECT_IS_TOP_LEVEL)
    set(CMN_IS_TOP_LEVEL "${PROJECT_IS_TOP_LEVEL}")
elseif(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(CMN_IS_TOP_LEVEL TRUE)
else()
    set(CMN_IS_TOP_LEVEL FALSE)
endif()

# ==============================================================================
# Build Variants & Toggles (CMake Options)
# ==============================================================================
if(CMAKE_SYSTEM_NAME STREQUAL "DOS" OR DOS)
    set(_cmn_default_charset "ANSI")
    set(_cmn_default_threading "Single-threaded")
else()
    set(_cmn_default_charset "UNICODE")
    set(_cmn_default_threading "Multi-threaded")
endif()

set(${PROJECT_NAME}_CRT_LINKAGE "Shared" CACHE STRING "CRT Linkage: Static (/MT, /MTd) vs Shared (/MD, /MDd)")
set_property(CACHE ${PROJECT_NAME}_CRT_LINKAGE PROPERTY STRINGS "Shared" "Static")

set(${PROJECT_NAME}_CHARSET "${_cmn_default_charset}" CACHE STRING "Charset: UNICODE vs ANSI")
set_property(CACHE ${PROJECT_NAME}_CHARSET PROPERTY STRINGS "UNICODE" "ANSI")

set(${PROJECT_NAME}_THREADING "${_cmn_default_threading}" CACHE STRING "Threading: Multi-threaded vs Single-threaded")
set_property(CACHE ${PROJECT_NAME}_THREADING PROPERTY STRINGS "Multi-threaded" "Single-threaded")

option(${PROJECT_NAME}_LTO "Enable Link-Time Optimization" OFF)
option(BUILD_SHARED_LIBS "Target type (Static vs Shared libraries)" OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "DOS" OR DOS)
    set(BUILD_SHARED_LIBS OFF)
endif()

set(${PROJECT_NAME}_MSVC_RTC "" CACHE STRING "MSVC Runtime Checks (/RTC1, /RTCs, /RTCu, OFF, or empty for default)")
set_property(CACHE ${PROJECT_NAME}_MSVC_RTC PROPERTY STRINGS "" "OFF" "/RTC1" "/RTCs" "/RTCu" "RTC1" "RTCs" "RTCu")

option(CMN_ENABLE_COVERAGE "Enable coverage reporting (GCC/Clang)" OFF)
option(CMN_ENABLE_ASAN "Enable AddressSanitizer (GCC/Clang)" OFF)
option(CMN_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

set(_cmn_default_testing "${CMN_IS_TOP_LEVEL}")
foreach(_test_alias
    C_MULTIPLATFORM_NATIVE_BUILD_TESTING
    C_MULTIPLATFORM_NATIVE_TESTING
    c_multiplatform_native_TESTING
    CMN_TESTING)
    if(DEFINED ${_test_alias})
        set(_cmn_default_testing "${${_test_alias}}")
    endif()
endforeach()

option(CMN_BUILD_TESTING "Build cmn test suite" ${_cmn_default_testing})
option(CMN_BUILD_EXAMPLES "Build cmn example applications" ${CMN_IS_TOP_LEVEL})
option(CMN_INSTALL "Generate install and packaging rules for cmn" OFF)
option(CMN_TESTING_HOOKS "Compile fault-injection and headless test hooks into cmn" ON)
option(CMN_USE_LOCAL_REPOS "Use sibling ../<repo> directories for FetchContent when present" ON)

# Consume optional CI cross-project variables cleanly to avoid unused-CLI warnings
foreach(_cmn_unused_var
    CDD_DEPS
    CDD_LTO
    CMAKE_CXX_COMPILER
    FETCHCONTENT_SOURCE_DIR_C_CI
    FETCHCONTENT_SOURCE_DIR_C-CI
    FETCHCONTENT_SOURCE_DIR_CDD_C
    FETCHCONTENT_SOURCE_DIR_CDD-C
    FETCHCONTENT_SOURCE_DIR_C_STR_SPAN
    FETCHCONTENT_SOURCE_DIR_C-STR-SPAN
    FETCHCONTENT_SOURCE_DIR_CFS
    FETCHCONTENT_SOURCE_DIR_C_FS
    FETCHCONTENT_SOURCE_DIR_C-FS
    FETCHCONTENT_SOURCE_DIR_PARSON
    FETCHCONTENT_SOURCE_DIR_AUTO_WIN_MSVC
    FETCHCONTENT_SOURCE_DIR_AUTO-WIN-MSVC)
    if(DEFINED ${_cmn_unused_var})
        set(_cmn_ignore "${${_cmn_unused_var}}")
    endif()
endforeach()
unset(_cmn_ignore)

# ==============================================================================
# Normalize Effective CRT, Charset, Threading & MSVC RTC Settings
# ==============================================================================
set(_cmn_effective_crt "${${PROJECT_NAME}_CRT_LINKAGE}")
if(DEFINED CDD_CRT_LINKAGE AND NOT "${CDD_CRT_LINKAGE}" STREQUAL "")
    set(_cmn_effective_crt "${CDD_CRT_LINKAGE}")
elseif(MSVC AND DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND NOT "${CMAKE_MSVC_RUNTIME_LIBRARY}" STREQUAL "")
    if(CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "DLL")
        set(_cmn_effective_crt "Shared")
    else()
        set(_cmn_effective_crt "Static")
    endif()
endif()
string(TOUPPER "${_cmn_effective_crt}" _CMN_CRT_UPPER)

set(_cmn_effective_charset "${${PROJECT_NAME}_CHARSET}")
if(DEFINED CDD_CHARSET AND NOT "${CDD_CHARSET}" STREQUAL "")
    set(_cmn_effective_charset "${CDD_CHARSET}")
endif()
string(TOUPPER "${_cmn_effective_charset}" _CMN_CHARSET_UPPER)

set(_cmn_effective_threading "${${PROJECT_NAME}_THREADING}")
if(DEFINED CDD_THREADING AND NOT "${CDD_THREADING}" STREQUAL "" AND NOT (CMAKE_SYSTEM_NAME STREQUAL "DOS" OR DOS))
    set(_cmn_effective_threading "${CDD_THREADING}")
endif()
string(TOUPPER "${_cmn_effective_threading}" _CMN_THREADING_UPPER)

set(_CMN_SINGLE_THREADED FALSE)
if(_CMN_THREADING_UPPER MATCHES "^(SINGLE-THREADED|SINGLETHREADED|SINGLE|OFF|FALSE|0)$")
    set(_CMN_SINGLE_THREADED TRUE)
    set(_cmn_effective_threading "Single-threaded")
else()
    set(_cmn_effective_threading "Multi-threaded")
endif()

set(_cmn_effective_rtc "${${PROJECT_NAME}_MSVC_RTC}")
if(DEFINED CDD_MSVC_RTC AND NOT "${CDD_MSVC_RTC}" STREQUAL "")
    set(_cmn_effective_rtc "${CDD_MSVC_RTC}")
endif()

if(CMN_IS_TOP_LEVEL AND CMN_BUILD_TESTING)
    include(CTest)
endif()

set(CMN_ENABLE_TESTS FALSE)
if(CMN_IS_TOP_LEVEL AND CMN_BUILD_TESTING AND BUILD_TESTING)
    set(CMN_ENABLE_TESTS TRUE)
endif()

# ==============================================================================
# Modular Target-Scoped Compiler, Dependency & Packaging Configuration
# ==============================================================================
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmn_compiler.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmn_dependencies.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmn_packaging.cmake")

add_subdirectory(src)
cmn_configure_install()

if(CMN_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(CMN_IS_TOP_LEVEL AND CMN_BUILD_EXAMPLES)
    foreach(_cmn_example simple_password_flow room_example hello_world screenshot_gen)
        add_subdirectory("examples/${_cmn_example}")
    endforeach()
endif()

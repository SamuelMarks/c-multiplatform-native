include_guard(GLOBAL)

# ==============================================================================
# Threading & Subproject Matrix Option Propagation (Single Source of Truth)
# ==============================================================================
if(NOT _CMN_SINGLE_THREADED AND NOT WIN32 AND NOT EMSCRIPTEN AND NOT _CMN_IS_DOS)
    set(THREADS_PREFER_PTHREAD_FLAG ON)
    find_package(Threads REQUIRED)
endif()

if(MSVC AND CMAKE_HOST_UNIX AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(TRY_SYS_LIB OFF CACHE BOOL "Disable host system packages under Wine cross-compile" FORCE)
    foreach(_host_pkg SQLite3 CURL ZLIB Brotli)
        set(CMAKE_DISABLE_FIND_PACKAGE_${_host_pkg} ON CACHE BOOL "" FORCE)
    endforeach()
endif()

if(_CMN_IS_MSVC_FRONTEND)
    if(_cmn_effective_crt STREQUAL "Static")
        set(_cmn_c_orm_crt "static")
        set(_cmn_dep_static_crt ON)
    else()
        set(_cmn_c_orm_crt "dynamic")
        set(_cmn_dep_static_crt OFF)
    endif()

    set(C_ORM_CRT_LINKAGE "${_cmn_c_orm_crt}" CACHE STRING "" FORCE)
    foreach(_crt_str_var
        CFC_CRT_LINKAGE
        CFS_CRT_LINKAGE
        C_ABSTRACT_HTTP_CRT_LINKAGE
        C89STRINGUTILS_CRT_LINKAGE)
        set(${_crt_str_var} "${_cmn_effective_crt}" CACHE STRING "" FORCE)
    endforeach()
    foreach(_crt_bool_var
        C_ABSTRACT_HTTP_STATIC_CRT
        GREATEST_USE_STATIC_CRT)
        set(${_crt_bool_var} ${_cmn_dep_static_crt} CACHE BOOL "" FORCE)
    endforeach()
else()
    set(CFC_CRT_LINKAGE "${_cmn_effective_crt}" CACHE STRING "" FORCE)
endif()

if(_CMN_SINGLE_THREADED)
    set(_cmn_c_orm_threading OFF)
else()
    set(_cmn_c_orm_threading ON)
endif()
set(C_ORM_THREADING ${_cmn_c_orm_threading} CACHE BOOL "" FORCE)
foreach(_thr_var CFC_THREADING CFS_THREADING C_ABSTRACT_HTTP_THREADING)
    set(${_thr_var} "${_cmn_effective_threading}" CACHE STRING "" FORCE)
endforeach()

foreach(_cs_var CFC_CHARSET CFS_CHARSET C_ORM_CHARSET)
    set(${_cs_var} "${_cmn_effective_charset}" CACHE STRING "" FORCE)
endforeach()

set(CFC_LTO ${_CMN_IPO_SUPPORTED} CACHE BOOL "" FORCE)
set(C_ORM_LTO ${_CMN_IPO_SUPPORTED} CACHE BOOL "" FORCE)
if(_CMN_RTC_OVERRIDE_ACTIVE)
    if("${_CMN_RTC_CLEAN}" STREQUAL "")
        foreach(_dep_rtc_var
            CFC_MSVC_RTC
            CFS_MSVC_RTC
            C89STRINGUTILS_MSVC_RTC
            C_ABSTRACT_HTTP_MSVC_RTC
            C_ORM_MSVC_RTC)
            set(${_dep_rtc_var} "OFF" CACHE STRING "" FORCE)
        endforeach()
        if(DEFINED CDD_MSVC_RTC)
            set(CDD_MSVC_RTC "OFF")
        endif()
    else()
        foreach(_dep_rtc_var
            CFC_MSVC_RTC
            CFS_MSVC_RTC
            C89STRINGUTILS_MSVC_RTC
            C_ABSTRACT_HTTP_MSVC_RTC)
            set(${_dep_rtc_var} "RTC${_CMN_RTC_CLEAN}" CACHE STRING "" FORCE)
        endforeach()
        set(C_ORM_MSVC_RTC "${_CMN_RTC_CLEAN}" CACHE STRING "" FORCE)
        if(DEFINED CDD_MSVC_RTC)
            set(CDD_MSVC_RTC "RTC${_CMN_RTC_CLEAN}")
        endif()
    endif()
else()
    set(CFC_MSVC_RTC "${_cmn_effective_rtc}" CACHE STRING "" FORCE)
endif()
set(CFC_ENABLE_ASAN "${CMN_ENABLE_ASAN}" CACHE BOOL "" FORCE)
set(CFC_ENABLE_UBSAN "${CMN_ENABLE_UBSAN}" CACHE BOOL "" FORCE)

# ==============================================================================
# FetchContent Resolution (Used Dependencies Only, Local ../<project> -> master)
# ==============================================================================
set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "Do not update FetchContent dependencies on every run")
include(FetchContent)

function(cmn_bind_local_dep dep_name project_dir marker_file)
    string(TOUPPER "${dep_name}" _dep_upper)
    set(_fc_var "FETCHCONTENT_SOURCE_DIR_${_dep_upper}")

    foreach(_alt IN LISTS ARGN)
        if(DEFINED FETCHCONTENT_SOURCE_DIR_${_alt}
           AND NOT "${FETCHCONTENT_SOURCE_DIR_${_alt}}" STREQUAL ""
           AND (NOT DEFINED ${_fc_var} OR "${${_fc_var}}" STREQUAL ""))
            set(${_fc_var} "${FETCHCONTENT_SOURCE_DIR_${_alt}}" CACHE PATH "Local ${dep_name} source directory" FORCE)
        endif()
    endforeach()

    if(DEFINED ${_fc_var} AND NOT "${${_fc_var}}" STREQUAL "")
        if(NOT EXISTS "${${_fc_var}}/${marker_file}")
            unset(${_fc_var} CACHE)
            unset(${_fc_var})
        endif()
    endif()

    if(CMN_USE_LOCAL_REPOS AND (NOT DEFINED ${_fc_var} OR "${${_fc_var}}" STREQUAL ""))
        set(_local_cand "${cmn_SOURCE_DIR}/../${project_dir}")
        if(EXISTS "${_local_cand}/${marker_file}")
            get_filename_component(_local_abs "${_local_cand}" ABSOLUTE)
            if(CYGWIN AND _local_abs MATCHES "^([a-zA-Z]):/(.*)")
                string(TOLOWER "${CMAKE_MATCH_1}" _drv)
                set(_local_abs "/cygdrive/${_drv}/${CMAKE_MATCH_2}")
            endif()
            set(${_fc_var} "${_local_abs}" CACHE PATH "Local ${dep_name} source directory" FORCE)
        endif()
    endif()

    if(DEFINED ${_fc_var} AND NOT "${${_fc_var}}" STREQUAL "")
        foreach(_alt IN LISTS ARGN)
            if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_${_alt} OR "${FETCHCONTENT_SOURCE_DIR_${_alt}}" STREQUAL "")
                set(FETCHCONTENT_SOURCE_DIR_${_alt} "${${_fc_var}}" CACHE PATH "Local ${dep_name} source directory" FORCE)
            endif()
        endforeach()
    endif()
endfunction()

macro(cmn_declare_dep dep_name project_dir git_repo)
    cmn_bind_local_dep("${dep_name}" "${project_dir}" "CMakeLists.txt" ${ARGN})
    FetchContent_Declare(
        ${dep_name}
        GIT_REPOSITORY "${git_repo}"
        GIT_TAG        master
    )
endmacro()

# Direct library dependencies of cmn:
# - c-frontend-core (include/cmn/*.h, src/*.c)
# - c89stringutils  (src/string_safe.c)
# - c-abstract-http (include/cmn/room.h, src/handle_map.c)
# - c-orm           (include/cmn/room.h, include/cmn/form.h, src/room.c, src/form.c)
cmn_declare_dep(c-frontend-core c-frontend-core "https://github.com/SamuelMarks/c-frontend-core.git" C_FRONTEND_CORE)
cmn_declare_dep(c89stringutils  c89stringutils  "https://github.com/offscale/c89stringutils.git")
cmn_declare_dep(c-abstract-http c-abstract-http "https://github.com/SamuelMarks/c-abstract-http.git" C_ABSTRACT_HTTP)
cmn_declare_dep(c-orm           c-orm           "https://github.com/SamuelMarks/c-orm.git"           C_ORM)

if(CMN_IS_TOP_LEVEL AND CMN_BUILD_EXAMPLES)
    # Used directly by examples/screenshot_gen
    cmn_declare_dep(cfs c-fs "https://github.com/SamuelMarks/c-fs.git" C_FS C-FS)
endif()

if(CMN_ENABLE_TESTS OR (CMN_IS_TOP_LEVEL AND CMN_BUILD_EXAMPLES))
    cmn_declare_dep(greatest greatest "https://github.com/SamuelMarks/greatest.git")
endif()

set(_CMN_STATIC_CAH_IN_DLL FALSE)
if(_CMN_IS_MSVC_FRONTEND AND BUILD_SHARED_LIBS
   AND (_cmn_effective_crt STREQUAL "Static" OR _CMN_MSVC_RUNTIME_LIBRARY MATCHES "^MultiThreaded(Debug)?$"))
    set(_CMN_STATIC_CAH_IN_DLL TRUE)
endif()

macro(cmn_push_subproject_off_state)
    set(_cmn_had_build_testing FALSE)
    if(DEFINED BUILD_TESTING)
        set(_cmn_had_build_testing TRUE)
        set(_cmn_saved_build_testing "${BUILD_TESTING}")
    endif()
    foreach(_sub_off_var
        BUILD_TESTING
        C89STRINGUTILS_BUILD_TESTING
        C89STRINGUTILS_INSTALL
        CFS_BUILD_TESTING
        CFS_INSTALL
        GREATEST_BUILD_TESTING
        C_ABSTRACT_HTTP_BUILD_TESTING
        C_ORM_BUILD_TESTING
        C_ORM_TESTING
        C_ORM_BUILD_TESTS
        C_ORM_BUILD_EXAMPLES
        C_ORM_BUILD_CLI
        C_ORM_INSTALL
        C_FRONTEND_CORE_BUILD_TESTING
        CFC_INSTALL)
        set(${_sub_off_var} OFF CACHE BOOL "" FORCE)
    endforeach()
endmacro()

macro(cmn_pop_subproject_off_state)
    unset(BUILD_TESTING)
    if(_cmn_had_build_testing)
        if(CMN_IS_TOP_LEVEL)
            set(BUILD_TESTING "${_cmn_saved_build_testing}" CACHE BOOL "Build cmn test suite" FORCE)
        else()
            set(BUILD_TESTING "${_cmn_saved_build_testing}")
        endif()
    else()
        unset(BUILD_TESTING CACHE)
    endif()
    unset(_cmn_had_build_testing)
    unset(_cmn_saved_build_testing)
endmacro()

cmn_push_subproject_off_state()

foreach(_dep_spec
    "c-frontend-core:c-frontend-core"
    "c89stringutils:c89stringutils"
    "c-abstract-http:c-abstract-http"
    "c-orm:c-orm")
    string(REPLACE ":" ";" _spec_parts "${_dep_spec}")
    list(GET _spec_parts 0 _dep_pkg)
    list(GET _spec_parts 1 _dep_target)
    if(NOT TARGET ${_dep_target})
        if("${_dep_pkg}" STREQUAL "c-abstract-http" AND _CMN_STATIC_CAH_IN_DLL)
            set(_cmn_saved_bsl "${BUILD_SHARED_LIBS}")
            set(BUILD_SHARED_LIBS OFF)
            FetchContent_MakeAvailable(${_dep_pkg})
            set(BUILD_SHARED_LIBS "${_cmn_saved_bsl}")
            unset(_cmn_saved_bsl)
        else()
            FetchContent_MakeAvailable(${_dep_pkg})
        endif()
    endif()
endforeach()

if(CMN_IS_TOP_LEVEL AND CMN_BUILD_EXAMPLES AND NOT TARGET cfs)
    FetchContent_MakeAvailable(cfs)
endif()

if(CMN_ENABLE_TESTS AND NOT TARGET greatest)
    FetchContent_MakeAvailable(greatest)
endif()

cmn_pop_subproject_off_state()

# ==============================================================================
# On-Demand Helpers for Standalone Example / Test Targets
# ==============================================================================
function(cmn_resolve_real_target out_var target_name)
    set("${out_var}" "" PARENT_SCOPE)
    if(NOT TARGET "${target_name}")
        return()
    endif()
    get_target_property(_aliased "${target_name}" ALIASED_TARGET)
    if(_aliased)
        set("${out_var}" "${_aliased}" PARENT_SCOPE)
    else()
        set("${out_var}" "${target_name}" PARENT_SCOPE)
    endif()
endfunction()

function(cmn_configure_dep_target target_name)
    cmn_resolve_real_target(_real_tgt "${target_name}")
    if(NOT _real_tgt)
        return()
    endif()
    get_target_property(_inc "${_real_tgt}" INTERFACE_INCLUDE_DIRECTORIES)
    if(_inc)
        set_target_properties("${_real_tgt}" PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_inc}")
    endif()
    get_target_property(_dep_imp "${_real_tgt}" IMPORTED)
    get_target_property(_dep_type "${_real_tgt}" TYPE)
    if(_dep_imp OR _dep_type STREQUAL "INTERFACE_LIBRARY")
        return()
    endif()

    if(_CMN_IS_WATCOM
       OR (DEFINED MSVC_VERSION AND MSVC_VERSION LESS_EQUAL 1900)
       OR NOT "c_std_90" IN_LIST CMAKE_C_COMPILE_FEATURES)
        set_property(TARGET "${_real_tgt}" PROPERTY C_STANDARD_REQUIRED OFF)
    endif()
    if(_CMN_IS_WATCOM OR (APPLE AND CMAKE_C_COMPILER_ID STREQUAL "GNU"))
        set_property(TARGET "${_real_tgt}" PROPERTY C_EXTENSIONS ON)
    endif()

    if(WIN32 AND CMN_IS_TOP_LEVEL)
        file(MAKE_DIRECTORY "${cmn_BINARY_DIR}/bin" "${cmn_BINARY_DIR}/lib")
        set_target_properties("${_real_tgt}" PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${cmn_BINARY_DIR}/bin"
            LIBRARY_OUTPUT_DIRECTORY "${cmn_BINARY_DIR}/lib"
            ARCHIVE_OUTPUT_DIRECTORY "${cmn_BINARY_DIR}/lib"
        )
    endif()

    if(_CMN_IS_MSVC_FRONTEND)
        if(NOT "${_CMN_MSVC_RUNTIME_LIBRARY}" STREQUAL "")
            set_property(TARGET "${_real_tgt}" PROPERTY MSVC_RUNTIME_LIBRARY "${_CMN_MSVC_RUNTIME_LIBRARY}")
        endif()
        if(POLICY CMP0141 AND NOT "${_CMN_MSVC_DEBUG_FORMAT}" STREQUAL "")
            set_property(TARGET "${_real_tgt}" PROPERTY MSVC_DEBUG_INFORMATION_FORMAT "${_CMN_MSVC_DEBUG_FORMAT}")
        endif()
        if(POLICY CMP0184 AND _CMN_RTC_OVERRIDE_ACTIVE)
            set_property(TARGET "${_real_tgt}" PROPERTY MSVC_RUNTIME_CHECKS "")
        endif()
        if(CMAKE_HOST_UNIX AND _dep_type MATCHES "^(SHARED_LIBRARY|MODULE_LIBRARY|EXECUTABLE)$")
            target_link_options("${_real_tgt}" PRIVATE "/MANIFEST:NO" "/INCREMENTAL:NO")
        endif()
    endif()
endfunction()

macro(cmn_ensure_cfs)
    if(NOT TARGET cfs)
        cmn_push_subproject_off_state()
        cmn_declare_dep(cfs c-fs "https://github.com/SamuelMarks/c-fs.git" C_FS C-FS)
        FetchContent_MakeAvailable(cfs)
        cmn_pop_subproject_off_state()
        cmn_configure_dep_target(cfs)
    endif()
endmacro()

macro(cmn_ensure_greatest)
    if(NOT TARGET greatest)
        cmn_push_subproject_off_state()
        cmn_declare_dep(greatest greatest "https://github.com/SamuelMarks/greatest.git")
        FetchContent_MakeAvailable(greatest)
        cmn_pop_subproject_off_state()
        cmn_configure_dep_target(greatest)
    endif()
endmacro()

# ==============================================================================
# Post-Fetch Dependency Target Alignment (Target Properties Only)
# ==============================================================================
cmn_resolve_real_target(_cmn_real_cfc c-frontend-core)
if(_cmn_real_cfc)
    if(DEFINED c-frontend-core_SOURCE_DIR)
        target_include_directories("${_cmn_real_cfc}" PUBLIC
            "$<BUILD_INTERFACE:${c-frontend-core_SOURCE_DIR}/include>"
        )
    endif()
    if(CMN_TESTING_HOOKS)
        target_compile_definitions("${_cmn_real_cfc}" PUBLIC CFC_TESTING=1)
    endif()
endif()

foreach(_sub_exe cdd-c cdd-c-transform c_orm_standalone_fixtures c_orm_legacy_cdd_db)
    if(TARGET ${_sub_exe})
        set_target_properties(${_sub_exe} PROPERTIES EXCLUDE_FROM_ALL TRUE)
    endif()
endforeach()

foreach(_dep_tgt
    cfs c_str_span c89stringutils greatest parson sqlite3 libcurl
    c-abstract-http c_cdd c_cdd_transform c-orm c-orm-async c-frontend-core)
    cmn_configure_dep_target(${_dep_tgt})
endforeach()

if(DEFINED cdd_c_SOURCE_DIR AND EXISTS "${cdd_c_SOURCE_DIR}/src/classes/parse/cdd_token.h")
    file(READ "${cdd_c_SOURCE_DIR}/src/classes/parse/cdd_token.h" _cmn_cdd_tok_hdr)
    if(NOT _cmn_cdd_tok_hdr MATCHES "CDD_TOKEN_UNKNOWN")
        foreach(_cdd_tgt c_cdd c_cdd_transform)
            if(TARGET ${_cdd_tgt})
                target_compile_definitions(${_cdd_tgt} PRIVATE "CDD_TOKEN_UNKNOWN=CDD_TOKEN_OTHER")
            endif()
        endforeach()
    endif()
    unset(_cmn_cdd_tok_hdr)
endif()

if(NOT _CMN_IS_MSVC_FRONTEND AND NOT _CMN_IS_WATCOM)
    if(TARGET sqlite3)
        target_compile_options(sqlite3 PRIVATE "-w")
        if(EMSCRIPTEN AND NOT _CMN_SINGLE_THREADED)
            target_compile_options(sqlite3 PRIVATE "-pthread")
        endif()
    endif()
    if(APPLE AND CMAKE_C_COMPILER_ID STREQUAL "GNU" AND TARGET c-abstract-http)
        set_target_properties(c-abstract-http PROPERTIES C_EXTENSIONS ON)
        get_target_property(_cah_copts c-abstract-http COMPILE_OPTIONS)
        if(_cah_copts)
            list(REMOVE_ITEM _cah_copts "-Werror" "-pedantic" "-Wundef")
            set_target_properties(c-abstract-http PROPERTIES COMPILE_OPTIONS "${_cah_copts}")
        endif()
    endif()
endif()

# Strip upstream -Werror / -Wcast-qual / /WX from dependency INTERFACE flag targets
foreach(_flag_tgt
    cfs_build_flags
    cah_build_flags
    cah_lib_flags
    c_cdd_internal_flags
    c_cdd_compiler_flags
    cdd_c_compiler_flags
    c_str_span_compiler_flags
    c89stringutils_compiler_flags
    c_orm_compiler_flags
    c_orm_build_flags)
    if(TARGET ${_flag_tgt})
        get_target_property(_iface_opts ${_flag_tgt} INTERFACE_COMPILE_OPTIONS)
        if(_iface_opts)
            list(REMOVE_ITEM _iface_opts
                "-Wcast-qual" "-Werror" "/WX"
                "$<$<BOOL:TRUE>:-Werror>" "$<$<BOOL:FALSE>:-Werror>"
                "$<$<BOOL:TRUE>:/WX>" "$<$<BOOL:FALSE>:/WX>"
            )
            foreach(_strip_tok "-Werror;" ";-Werror" ";-Wcast-qual" "-Wcast-qual;" ";-WX" ";/WX")
                string(REPLACE "${_strip_tok}" "" _iface_opts "${_iface_opts}")
            endforeach()
            if(EMSCRIPTEN)
                list(REMOVE_ITEM _iface_opts "-pedantic" "-Wpedantic")
                string(REPLACE ";-Wpedantic" "" _iface_opts "${_iface_opts}")
                string(REPLACE ";-pedantic" "" _iface_opts "${_iface_opts}")
            endif()
            set_target_properties(${_flag_tgt} PROPERTIES INTERFACE_COMPILE_OPTIONS "${_iface_opts}")
        endif()
    endif()
endforeach()

cmake_minimum_required(VERSION 3.15...4.0)
project(screenshot_gen LANGUAGES C)

if(NOT TARGET cmn)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/cmn_example_bootstrap.cmake")
        include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/cmn_example_bootstrap.cmake")
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../c-multiplatform-native/cmake/cmn_example_bootstrap.cmake")
        include("${CMAKE_CURRENT_SOURCE_DIR}/../c-multiplatform-native/cmake/cmn_example_bootstrap.cmake")
    else()
        include(FetchContent)
        set(CMN_BUILD_TESTING OFF CACHE BOOL "" FORCE)
        set(CMN_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(
            cmn
            GIT_REPOSITORY https://github.com/SamuelMarks/c-multiplatform-native.git
            GIT_TAG        master
        )
        FetchContent_MakeAvailable(cmn)
    endif()
endif()

cmn_ensure_cfs()

cmn_add_example(screenshot_gen
    LIB_SOURCES
        src/screenshot_gen.c
        src/screenshot_legacy_scenes.c
        src/screenshot_scenes_controls.c
        src/screenshot_scenes_views.c
    LIBS cfs
)

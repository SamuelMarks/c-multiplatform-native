cmake_minimum_required(VERSION 3.15...4.0)
project(simple_password_flow LANGUAGES C)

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

cmn_add_example(simple_password_flow
    PACKAGE
    LIB_SOURCES
        src/app_state.c
        src/login_view.c
        src/welcome_view.c
    TEST_SOURCES
        tests/test_main.c
        src/main.c
)

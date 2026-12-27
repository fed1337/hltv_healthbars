cmake_minimum_required(VERSION 3.20)
project(hltv_healthbars LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "hltv_healthbars is a Win32/x86 DLL. Configure from an x86 toolchain, for example a Visual Studio x86 Native Tools prompt.")
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(HLSDK_DIR ${CMAKE_SOURCE_DIR}/external/hlsdk)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SRC_FILES
        ${CMAKE_SOURCE_DIR}/src/*.cpp
        ${CMAKE_SOURCE_DIR}/external/lodepng/*.cpp
)

add_library(hltv_healthbars SHARED ${SRC_FILES})

target_precompile_headers(hltv_healthbars PRIVATE
        src/pch.h
)

target_compile_definitions(hltv_healthbars PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        WINVER=0x0601
        _WIN32_WINNT=0x0601
)

target_include_directories(hltv_healthbars PRIVATE
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/external/lodepng
        ${HLSDK_DIR}
        ${HLSDK_DIR}/cl_dll
        ${HLSDK_DIR}/common
        ${HLSDK_DIR}/devtools
        ${HLSDK_DIR}/dlls
        ${HLSDK_DIR}/dmc
        ${HLSDK_DIR}/engine
        ${HLSDK_DIR}/external
        ${HLSDK_DIR}/game
        ${HLSDK_DIR}/game_shared
        ${HLSDK_DIR}/lib
        ${HLSDK_DIR}/pm_shared
        ${HLSDK_DIR}/utils
        ${HLSDK_DIR}/public
)

target_link_libraries(hltv_healthbars
        user32
        gdi32
        winmm
)

add_custom_target(build
        DEPENDS hltv_healthbars
)

add_custom_target(format
        COMMAND ${CMAKE_COMMAND}
        -DSRC_DIR=${CMAKE_SOURCE_DIR}/src
        -P ${CMAKE_SOURCE_DIR}/cmake/clang_format.cmake
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Checking clang-format"
        VERBATIM
)

add_custom_target(tidy
        COMMAND ${CMAKE_COMMAND}
        -DSRC_DIR=${CMAKE_SOURCE_DIR}/src
        -DBINARY_DIR=${CMAKE_BINARY_DIR}
        -P ${CMAKE_SOURCE_DIR}/cmake/clang_tidy.cmake
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running clang-tidy"
        VERBATIM
)

add_custom_target(check
        DEPENDS format tidy
)

add_custom_target(fix
        COMMAND ${CMAKE_COMMAND}
        -DSRC_DIR=${CMAKE_SOURCE_DIR}/src
        -DFIX=ON
        -P ${CMAKE_SOURCE_DIR}/cmake/clang_format.cmake
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Applying clang-format fixes"
        VERBATIM
)

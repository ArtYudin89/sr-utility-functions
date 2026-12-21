cmake_minimum_required(VERSION 3.20)
project(UtilityFunctions LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "UtilityFunctions.dll must be built as 32-bit x86 Windows binary (-A Win32).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(UtilityFunctions SHARED
    src/dllmain.cpp
    src/pch.cpp
    src/src/DateTime.cpp
    src/src/Tests.cpp
    src/UtilityFunctions.def
)

target_include_directories(UtilityFunctions PRIVATE src)

target_compile_definitions(UtilityFunctions PRIVATE
    WIN32
    _WINDOWS
    _USRDLL
    _CRT_SECURE_NO_WARNINGS
    _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
)

target_compile_options(UtilityFunctions PRIVATE
    /utf-8
    /EHs
    $<$<CONFIG:Release>:/O2>
)

target_link_libraries(UtilityFunctions PRIVATE
    shell32
    user32
    kernel32
)

add_executable(test_dll tests/test_dll.cpp)
target_compile_options(test_dll PRIVATE /utf-8 /EHsc)
target_compile_definitions(test_dll PRIVATE _CRT_SECURE_NO_WARNINGS)
add_dependencies(test_dll UtilityFunctions)

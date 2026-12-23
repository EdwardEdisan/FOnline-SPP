cmake_minimum_required(VERSION 3.25)
project(SPP LANGUAGES C CXX)
option(SPP_X64_TOOLS "Build the x64 OpenGL client and mapper, server, script compiler and extensions" OFF)
if(SPP_X64_TOOLS)
    if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "Use an x64 MSVC developer prompt for the script tools")
    endif()
elseif(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Run from an x86 MSVC developer prompt")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
# Keep the release CRT and STL layout used by the bundled Win32 libraries.
if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _ITERATOR_DEBUG_LEVEL=0)
endif()
set(SPP_MODERN_DEPS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(SPP_X64_TOOLS)

    add_subdirectory(foclassic EXCLUDE_FROM_ALL)
    add_subdirectory(PReloaded/Server/extensions EXCLUDE_FROM_ALL)
    add_executable(ClientMediaX64 EXCLUDE_FROM_ALL tests/ClientMediaX64.cpp)
    target_link_libraries(ClientMediaX64 PRIVATE assimp spp_test_encoder vorbisfile)
    add_executable(AngelScriptX64 tests/AngelScriptX64.cpp)
    target_link_libraries(AngelScriptX64 PRIVATE angelscript)
    target_include_directories(Server PRIVATE tests)
    target_include_directories(Utils PRIVATE tests)
    foreach(tool Shared ScriptBindDummy ASCompiler Server ClientGL MapperGL)
        target_compile_definitions(${tool} PRIVATE SPP_X64_TOOLS)
    endforeach()
    add_custom_target(x64-tools ALL DEPENDS ClientGL MapperGL Server ASCompiler PReloadedDLLs AngelScriptX64)
    add_custom_target(stage-x64-mapper
        COMMAND ${CMAKE_COMMAND} "-Dexe=$<TARGET_FILE:MapperGL>"
            "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Ddest=${CMAKE_BINARY_DIR}/mapper-test"
            -P "${CMAKE_SOURCE_DIR}/tests/StageMapperX64.cmake"
        DEPENDS MapperGL PReloadedDLLs VERBATIM)
    add_custom_target(stage-x64-client
        COMMAND ${CMAKE_COMMAND} "-Dexe=$<TARGET_FILE:ClientGL>"
            "-Ddest=${CMAKE_BINARY_DIR}/client-test"
            -P "${CMAKE_SOURCE_DIR}/tests/StageClientX64.cmake"
        DEPENDS ClientGL VERBATIM)
    add_custom_target(stage-x64-server
        COMMAND ${CMAKE_COMMAND} "-Dexe=$<TARGET_FILE:Server>"
            "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Ddest=${CMAKE_BINARY_DIR}/server-test"
            -P "${CMAKE_SOURCE_DIR}/tests/StageServerX64.cmake"
        DEPENDS Server PReloadedDLLs VERBATIM)
    add_custom_target(check-x64-tools
        COMMAND AngelScriptX64
        COMMAND ${CMAKE_COMMAND} -E tar xf "${CMAKE_SOURCE_DIR}/PReloaded/Client/data/base.zip" sound/music/junkyard.ogg
        COMMAND ClientMediaX64 "${CMAKE_BINARY_DIR}/sound/music/junkyard.ogg"
        COMMAND ${CMAKE_COMMAND}
            "-DCOMPILER=$<TARGET_FILE:ASCompiler>"
            "-DLIB_DIR=$<TARGET_FILE_DIR:Utils>"
            "-DSCRIPTS=${CMAKE_SOURCE_DIR}/PReloaded/Server/scripts"
            "-DOUTPUT=${CMAKE_BINARY_DIR}/script-check"
            -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptsX64.cmake"
        DEPENDS x64-tools ClientMediaX64 VERBATIM)
    add_custom_target(x64-probe DEPENDS AngelScriptX64 angelscript-preprocessor
        acm glew sha2 pthread distorm theora il vorbisfile portaudio_static
        png_static zlib spp_fltk spp_jpeg)
    return()
endif()
add_subdirectory(foclassic)
add_subdirectory(PReloaded/Server/extensions)
# Only the legacy DX9 error helper needs the MSVC stdio compatibility library.
foreach(app ClientDX MapperDX)
    target_link_libraries(${app} legacy_stdio_definitions)
endforeach()

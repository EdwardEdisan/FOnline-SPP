cmake_minimum_required(VERSION 3.25)
project(SPP LANGUAGES C CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "SPP requires an x64 MSVC developer prompt. Win32 is archived at f0d1381.")
endif()
option(SPP_ASAN "Instrument the engine and script extensions with MSVC AddressSanitizer" OFF)
if(SPP_ASAN)
    get_filename_component(msvc_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set(asan_runtime "${msvc_bin}/clang_rt.asan_dynamic-x86_64.dll")
    if(NOT EXISTS "${asan_runtime}")
        message(FATAL_ERROR "Install the MSVC AddressSanitizer component in Visual Studio Installer")
    endif()
    set(stage_options "-DASAN_RUNTIME=${asan_runtime}")
    # Static libraries from external projects use the non-instrumented STL.
    add_compile_definitions(_DISABLE_VECTOR_ANNOTATION _DISABLE_STRING_ANNOTATION)
endif()
# ASan's static CRT interceptors can point into an unloaded script DLL.
if(SPP_ASAN)
    set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
else()
    set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
endif()
# Keep the same CRT and STL layout across the engine and script extensions.
if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _ITERATOR_DEBUG_LEVEL=0)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_subdirectory(foclassic EXCLUDE_FROM_ALL)
add_subdirectory(PReloaded/Server/extensions EXCLUDE_FROM_ALL)
add_executable(ServerPngX64 EXCLUDE_FROM_ALL tests/ServerPngX64.c foclassic/Source/ServerPng.c)
target_link_libraries(ServerPngX64 PRIVATE png_static)
target_compile_options(ServerPngX64 PRIVATE /W4)
add_executable(ClientMediaX64 EXCLUDE_FROM_ALL tests/ClientMediaX64.cpp)
target_link_libraries(ClientMediaX64 PRIVATE assimp spp_test_encoder vorbisfile)
add_executable(FileHandleX64 EXCLUDE_FROM_ALL tests/FileHandleX64.cpp)
target_include_directories(FileHandleX64 PRIVATE "${CMAKE_BINARY_DIR}/foclassic/CMake/include")
target_link_libraries(FileHandleX64 PRIVATE Shared)
add_executable(AngelScriptX64 tests/AngelScriptX64.cpp)
target_link_libraries(AngelScriptX64 PRIVATE angelscript)
add_executable(PreprocessorX64 tests/PreprocessorX64.cpp)
target_link_libraries(PreprocessorX64 PRIVATE angelscript-preprocessor)
foreach(target Server ClientGL MapperGL ASCompiler)
    target_include_directories(${target} PRIVATE tests)
endforeach()
foreach(tool Shared ScriptBindDummy ASCompiler Server ClientGL MapperGL)
    target_compile_definitions(${tool} PRIVATE SPP_X64_TOOLS)
    target_compile_options(${tool} PRIVATE "$<$<COMPILE_LANGUAGE:C,CXX>:/W4;/diagnostics:column>")
endforeach()
if(SPP_ASAN)
    add_executable(ExtensionUnloadX64 EXCLUDE_FROM_ALL tests/ExtensionUnloadX64.cpp)
    add_custom_target(check-asan-unload
        COMMAND ExtensionUnloadX64 "$<TARGET_FILE:MapperUtils>" 2242
        DEPENDS ExtensionUnloadX64 MapperUtils VERBATIM)
    target_compile_options(assimp PRIVATE /fsanitize=address /Zi)
    target_compile_options(il PRIVATE /fsanitize=address /Zi)
    get_property(extensions DIRECTORY PReloaded/Server/extensions PROPERTY BUILDSYSTEM_TARGETS)
    list(REMOVE_ITEM extensions PReloadedDLLs)
    foreach(target Shared ScriptBindDummy ASCompiler Server ClientGL MapperGL angelscript angelscript-preprocessor
                   FileHandleX64 AngelScriptX64 PreprocessorX64 ClientMediaX64 ServerPngX64 ExtensionUnloadX64 ${extensions})
        target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:C,CXX>:/fsanitize=address;/Zi>")
        get_target_property(kind ${target} TYPE)
        if(NOT kind STREQUAL "STATIC_LIBRARY")
            target_link_options(${target} PRIVATE /INCREMENTAL:NO /DEBUG:FULL)
        endif()
    endforeach()
    foreach(target angelscript angelscript-preprocessor AngelScriptX64 PreprocessorX64 ClientMediaX64 ExtensionUnloadX64 ${extensions})
        target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:C,CXX>:/W4>")
    endforeach()
endif()
add_custom_target(x64-tools ALL DEPENDS ClientGL MapperGL Server ASCompiler PReloadedDLLs AngelScriptX64)
set_property(SOURCE foclassic/Source/MainClient.cpp foclassic/Source/MainMapper.cpp
    foclassic/Source/SpriteManager.cpp
    TARGET_DIRECTORY ClientGL APPEND PROPERTY COMPILE_DEFINITIONS SPP_GRAPHICS_TESTS)
add_custom_target(check-graphics-resources
    COMMAND ClientGL --CheckGraphicsResources
    COMMAND MapperGL --CheckGraphicsResources
    DEPENDS ClientGL MapperGL VERBATIM)
add_custom_target(stage-x64-mapper
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:MapperGL>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Ddest=${CMAKE_BINARY_DIR}/mapper-test"
        -P "${CMAKE_SOURCE_DIR}/tests/StageMapperX64.cmake"
    DEPENDS MapperGL PReloadedDLLs VERBATIM)
add_custom_target(stage-x64-client
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:ClientGL>"
        "-Ddest=${CMAKE_BINARY_DIR}/client-test"
        -P "${CMAKE_SOURCE_DIR}/tests/StageClientX64.cmake"
    DEPENDS ClientGL VERBATIM)
add_custom_target(stage-x64-server
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Ddest=${CMAKE_BINARY_DIR}/server-test"
        -P "${CMAKE_SOURCE_DIR}/tests/StageServerX64.cmake"
    DEPENDS Server PReloadedDLLs VERBATIM)
add_custom_target(check-world-memory
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Dbuild=${CMAKE_BINARY_DIR}" -DWORLD_MEMORY=ON
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptMemoryX64.cmake"
    DEPENDS Server PReloadedDLLs VERBATIM)
add_custom_target(check-script-restart
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Dbuild=${CMAKE_BINARY_DIR}"
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptRestart.cmake"
    DEPENDS Server PReloadedDLLs VERBATIM)
add_custom_target(check-script-memory
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Dbuild=${CMAKE_BINARY_DIR}"
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptMemoryX64.cmake"
    DEPENDS Server PReloadedDLLs VERBATIM)
add_custom_target(check-x64-buffers
    COMMAND Server --CheckBuffers
    DEPENDS Server VERBATIM)
add_custom_target(check-x64-tools
    COMMAND FileHandleX64
    COMMAND ServerPngX64
    COMMAND AngelScriptX64
    COMMAND PreprocessorX64
    COMMAND ${CMAKE_COMMAND} -E tar xf "${CMAKE_SOURCE_DIR}/PReloaded/Client/data/base.zip" sound/music/junkyard.ogg
    COMMAND ClientMediaX64 "${CMAKE_BINARY_DIR}/sound/music/junkyard.ogg"
    COMMAND ${CMAKE_COMMAND} ${stage_options}
        "-DCOMPILER=$<TARGET_FILE:ASCompiler>"
        "-DLIB_DIR=$<TARGET_FILE_DIR:Utils>"
        "-DSCRIPTS=${CMAKE_SOURCE_DIR}/PReloaded/Server/scripts"
        "-DOUTPUT=${CMAKE_BINARY_DIR}/script-check"
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptsX64.cmake"
    DEPENDS x64-tools check-x64-buffers check-graphics-resources ClientMediaX64 ServerPngX64 VERBATIM)
if(SPP_ASAN)
    add_dependencies(check-x64-tools check-asan-unload)
endif()
add_custom_target(x64-probe DEPENDS AngelScriptX64 angelscript-preprocessor
    acm glew sha2 pthread theora il vorbisfile portaudio_static
    png_static zlib spp_fltk spp_jpeg)

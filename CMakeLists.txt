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

add_subdirectory(cmake/Engine EXCLUDE_FROM_ALL)
add_subdirectory(Source/Extensions EXCLUDE_FROM_ALL)
include(cmake/TestPrograms.cmake)

foreach(target Server ClientGL MapperGL ASCompiler)
    target_include_directories(${target} PRIVATE tests)
endforeach()
foreach(tool Shared ScriptBindDummy ASCompiler Server ClientGL MapperGL)
    target_compile_definitions(${tool} PRIVATE SPP_X64_TOOLS)
    target_compile_options(${tool} PRIVATE "$<$<COMPILE_LANGUAGE:C,CXX>:/W4;/diagnostics:column>")
endforeach()
set_property(SOURCE Source/Client/MainClient.cpp Source/Mapper/MainMapper.cpp
    Source/Engine/Graphics/SpriteManager.cpp
    TARGET_DIRECTORY ClientGL APPEND PROPERTY COMPILE_DEFINITIONS SPP_GRAPHICS_TESTS)

if(SPP_ASAN)
    include(cmake/AddressSanitizer.cmake)
endif()

set(session_dir "${CMAKE_CURRENT_SOURCE_DIR}/Tools/SessionManager")
set(session_exe "${CMAKE_CURRENT_BINARY_DIR}/Source/Engine/SessionManager.exe")
add_custom_command(OUTPUT "${session_exe}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/Source/Engine"
    COMMAND "$ENV{WINDIR}/Microsoft.NET/Framework64/v4.0.30319/csc.exe"
        /nologo /target:winexe /platform:x64 /optimize+ /reference:System.Web.Extensions.dll
        "/out:$<SHELL_PATH:${session_exe}>" Session.cs Menu.cs
    WORKING_DIRECTORY "${session_dir}"
    DEPENDS "${session_dir}/Session.cs" "${session_dir}/Menu.cs"
    VERBATIM)
add_custom_target(SessionManager DEPENDS "${session_exe}")
set(native_game "${CMAKE_CURRENT_BINARY_DIR}/Source/Engine/FOnline.exe")
add_custom_command(OUTPUT "${native_game}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:ClientGL>" "${native_game}"
    DEPENDS ClientGL VERBATIM)
add_custom_target(NativeGame DEPENDS "${native_game}")
add_custom_target(x64-tools ALL DEPENDS NativeGame SessionManager ClientGL MapperGL Server ASCompiler ScriptExtensions AngelScriptX64)
include(cmake/StageTargets.cmake)
include(cmake/CheckTargets.cmake)

add_custom_target(check-graphics-resources
    COMMAND ClientGL --CheckGraphicsResources
    COMMAND MapperGL --CheckGraphicsResources
    DEPENDS ClientGL MapperGL VERBATIM)

add_custom_target(check-world-memory
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Dbuild=${CMAKE_BINARY_DIR}" -DWORLD_MEMORY=ON
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptMemoryX64.cmake"
    DEPENDS Server ScriptExtensions VERBATIM)
add_custom_target(check-script-restart
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Dbuild=${CMAKE_BINARY_DIR}"
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptRestart.cmake"
    DEPENDS Server ScriptExtensions VERBATIM)
add_custom_target(check-script-memory
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Dbuild=${CMAKE_BINARY_DIR}"
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptMemoryX64.cmake"
    DEPENDS Server ScriptExtensions VERBATIM)
add_custom_target(check-x64-buffers
    COMMAND Server --CheckBuffers
    DEPENDS Server VERBATIM)
add_custom_target(check-x64-tools
    COMMAND FileHandleX64
    COMMAND ServerPngX64
    COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/tests/TestFOCmd.ps1" -Exe "$<TARGET_FILE:FOCmd>"
    COMMAND AngelScriptX64
    COMMAND PreprocessorX64
    COMMAND ${CMAKE_COMMAND} -E tar xf "${CMAKE_SOURCE_DIR}/Content/assets/base.zip" sound/music/junkyard.ogg
    COMMAND ClientMediaX64 "${CMAKE_BINARY_DIR}/sound/music/junkyard.ogg"
    COMMAND ${CMAKE_COMMAND} ${stage_options}
        "-DCOMPILER=$<TARGET_FILE:ASCompiler>"
        "-DLIB_DIR=$<TARGET_FILE_DIR:Utils>"
        "-DOUTPUT=${CMAKE_BINARY_DIR}/script-check"
        -P "${CMAKE_SOURCE_DIR}/tests/CheckScriptsX64.cmake"
    DEPENDS x64-tools FOCmd check-x64-buffers check-graphics-resources ClientMediaX64 ServerPngX64 VERBATIM)
if(SPP_ASAN)
    add_dependencies(check-x64-tools check-asan-unload)
endif()
add_custom_target(x64-probe DEPENDS AngelScriptX64 angelscript-preprocessor
    acm glew sha2 pthread theora il vorbisfile portaudio_static
    png_static zlib spp_fltk spp_jpeg)

add_custom_target(stage-x64-mapper
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:MapperGL>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Ddest=${CMAKE_BINARY_DIR}/mapper-test"
        -P "${CMAKE_SOURCE_DIR}/tests/StageMapperX64.cmake"
    DEPENDS MapperGL ScriptExtensions VERBATIM)
add_custom_target(stage-x64-client
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:ClientGL>"
        "-Ddest=${CMAKE_BINARY_DIR}/client-test"
        -P "${CMAKE_SOURCE_DIR}/tests/StageClientX64.cmake"
    DEPENDS ClientGL VERBATIM)
add_custom_target(stage-x64-server
    COMMAND ${CMAKE_COMMAND} ${stage_options} "-Dexe=$<TARGET_FILE:Server>"
        "-Dlibs=$<TARGET_FILE_DIR:Utils>" "-Ddest=${CMAKE_BINARY_DIR}/server-test"
        -P "${CMAKE_SOURCE_DIR}/tests/StageServerX64.cmake"
    DEPENDS Server ScriptExtensions VERBATIM)

function(stage_game profile)
    set(diagnostic_dir "${dest}")
    if(profile STREQUAL "Mapper")
        set(diagnostic_dir "${dest}/Mapper")
    endif()
    set(args -Profile "${profile}" -Dest "${dest}")
    if(NOT profile STREQUAL "Client")
        list(APPEND args -LibDir "${libs}")
    endif()
    # Keep test-only ports and sanitizer dependencies out of runtime.
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/StageDiagnostics.cmake")
    if(DEFINED stability_port)
        set(test_port "${stability_port}")
    endif()
    execute_process(COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../cmake/StageGame.ps1"
        ${args} -Port "${test_port}" COMMAND_ERROR_IS_FATAL ANY)
    file(COPY "${exe}" DESTINATION "${diagnostic_dir}")
endfunction()

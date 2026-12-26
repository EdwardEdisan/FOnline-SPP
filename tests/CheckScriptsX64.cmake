cmake_minimum_required(VERSION 3.25)
# Keep generated IntelliSense files and DLLs away from the live game.
set(work "${OUTPUT}/scripts")
set(exe "${COMPILER}")
set(diagnostic_dir "${work}")
include("${CMAKE_CURRENT_LIST_DIR}/StageDiagnostics.cmake")
file(MAKE_DIRECTORY "${work}/scripts/_solution")
file(REMOVE "${work}/scripts/_solution/intellisense.h")
execute_process(COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_LIST_DIR}/../cmake/ScriptSources.ps1" -CompilerDirectory "${work}"
    COMMAND_ERROR_IS_FATAL ANY)
file(COPY "${COMPILER}" DESTINATION "${work}")
foreach(lib IN ITEMS Utils client_utils parameters client_parameters check_look
                     online_stats MapperUtils IntellisenseCreator)
    file(COPY "${LIB_DIR}/${lib}64.dll" DESTINATION "${work}")
endforeach()
function(check_script role script expected)
    file(COPY "${CMAKE_CURRENT_LIST_DIR}/${script}.fos" DESTINATION "${work}")
    execute_process(COMMAND "${work}/ASCompiler.exe" --${role} "${script}.fos" --Run Verify --GC
        WORKING_DIRECTORY "${work}" OUTPUT_VARIABLE output ERROR_VARIABLE errors RESULT_VARIABLE result)
    if(NOT result STREQUAL "0" OR NOT output MATCHES "${expected}" OR
       NOT output MATCHES "Execution finished" OR output MATCHES "external reference")
        message(FATAL_ERROR "${script} failed (${result})\n${output}\n${errors}")
    endif()
    message(STATUS "${expected}")
endfunction()
check_script(Server AngelScriptCompatibility "AS compatibility passed")
check_script(Server WorldSaveRetention "World save retention passed")
check_script(Client CarTracker "CarTracker checks passed")
foreach(role IN ITEMS Server Client Mapper)
    set(log "${OUTPUT}/${role}.log")
    execute_process(COMMAND "${work}/ASCompiler.exe" --ScriptsCfg "--${role}" --ListImports --ListFunctions
        WORKING_DIRECTORY "${work}" OUTPUT_FILE "${log}" ERROR_FILE "${log}"
        RESULT_VARIABLE result)
    file(STRINGS "${log}" passed REGEX "^Success$")
    list(LENGTH passed count)
    if(NOT result STREQUAL "0" OR count EQUAL 0)
        message(FATAL_ERROR "${role} script check failed (${result}). See ${log}")
    endif()
    file(STRINGS "${log}" warnings REGEX "(^| : )WARNING : ")
    list(LENGTH warnings warning_count)
    if(warning_count GREATER 0)
        list(GET warnings 0 first_warning)
        message(FATAL_ERROR "${role} emitted ${warning_count} script warning(s). See ${log}\n${first_warning}")
    endif()
    message(STATUS "${role} scripts compiled: ${count}")
endforeach()
if(NOT EXISTS "${work}/scripts/_solution/intellisense.h")
    message(FATAL_ERROR "ASCompiler did not generate the server IntelliSense header")
endif()
execute_process(COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_LIST_DIR}/TestScriptCycles.ps1" -LogDirectory "${OUTPUT}"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_LIST_DIR}/TestScriptBindings.ps1" -LogDirectory "${OUTPUT}"
    COMMAND_ERROR_IS_FATAL ANY)

cmake_minimum_required(VERSION 3.25)
# Keep generated IntelliSense files and DLLs away from the live game.
set(work "${OUTPUT}/scripts")
set(exe "${COMPILER}")
set(diagnostic_dir "${work}")
include("${CMAKE_CURRENT_LIST_DIR}/StageDiagnostics.cmake")
file(MAKE_DIRECTORY "${work}/scripts/_solution")
file(COPY "${SCRIPTS}/" DESTINATION "${work}"
    FILES_MATCHING PATTERN "*.fos" PATTERN "*.cfg" PATTERN "*.header" PATTERN "*.h")
file(COPY "${COMPILER}" DESTINATION "${work}")
foreach(lib IN ITEMS Utils client_utils parameters client_parameters check_look
                     online_stats MapperUtils IntellisenseCreator)
    file(COPY "${LIB_DIR}/${lib}64.dll" DESTINATION "${work}")
endforeach()
file(COPY "${CMAKE_CURRENT_LIST_DIR}/AngelScriptCompatibility.fos" DESTINATION "${work}")
execute_process(COMMAND "${work}/ASCompiler.exe" --Server AngelScriptCompatibility.fos --Run Verify --GC
    WORKING_DIRECTORY "${work}" OUTPUT_VARIABLE output ERROR_VARIABLE errors RESULT_VARIABLE result)
if(NOT result STREQUAL "0" OR NOT output MATCHES "AS compatibility passed" OR
   NOT output MATCHES "Execution finished" OR output MATCHES "external reference")
    message(FATAL_ERROR "AngelScript compatibility check failed (${result})\n${output}\n${errors}")
endif()
foreach(role IN ITEMS Server Client Mapper)
    set(log "${OUTPUT}/${role}.log")
    execute_process(COMMAND "${work}/ASCompiler.exe" --ScriptsCfg "--${role}"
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

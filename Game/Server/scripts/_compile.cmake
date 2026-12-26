set( usage "USAGE: cmake -P _compile.cmake [client/mapper/server]" )

if( "${CMAKE_ARGV3}" STREQUAL "" )
	message( FATAL_ERROR ${usage} )
endif()

set( target "${CMAKE_ARGV3}" )

if( NOT "${target}" MATCHES "^(client|mapper|server)$" )
	message( FATAL_ERROR ${usage} )
endif()

# The role wrappers prepare the combined tree and check all roles.
execute_process(COMMAND cmd.exe /c "_compile_${target}.bat"
    WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
    COMMAND_ERROR_IS_FATAL ANY)

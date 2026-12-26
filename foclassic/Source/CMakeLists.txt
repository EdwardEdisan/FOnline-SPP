add_subdirectory( AngelScript )
add_subdirectory( Libs )

PdbSetup( angelscript )
PdbSetup( angelscript-preprocessor )

message( STATUS "Configuring engine..." )

add_subdirectory( Shared )

include( cmake/Platform.cmake )
add_subdirectory( Cmd )

set( FOCLASSIC_LIBS     angelscript angelscript-preprocessor Shared )
set( FOCLASSIC_INCLUDES ${FOCLASSIC_INCLUDE_DIR} ${CMAKE_CURRENT_LIST_DIR} "${CORE_SOURCE_DIR}" "${SCRIPTING_SOURCE_DIR}" )

# These files import std before Windows SDK headers declaring RPC byte.
set_source_files_properties("${SCRIPTING_SOURCE_DIR}/ScriptBind.cpp" "${SCRIPTING_SOURCE_DIR}/ScriptPragmas.cpp" PROPERTIES COMPILE_DEFINITIONS "_HAS_STD_BYTE=0")

find_package( OpenGL REQUIRED )
set( GL_LIBS fltkgl glew OpenGL::GL OpenGL::GLU )

include( cmake/CommonSources.cmake )
include( cmake/EngineTarget.cmake )

include( cmake/ScriptBindDummy.cmake )
include( cmake/ClientGL.cmake )
include( cmake/MapperGL.cmake )
include( cmake/Server.cmake )
include( cmake/ASCompiler.cmake )

source_group( " "           REGULAR_EXPRESSION "\.([Cc]|[Cc][Pp][Pp]|[Hh][Pp][Pp]|[Hh])$" )
source_group( "AngelScript" REGULAR_EXPRESSION "${SOURCE_DIR}/AngelScript" )
source_group( "CMake"       REGULAR_EXPRESSION "[Cc][Mm][Aa][Kk][Ee]" )
source_group( "Shared"      REGULAR_EXPRESSION "${SOURCE_DIR}/Shared" )
source_group( "Misc"
	FILES
		"${FOCLASSIC_ROOT_DIR}/Resources/VersionInfo.rc"
)

message( STATUS "Configuring engine... OK" )

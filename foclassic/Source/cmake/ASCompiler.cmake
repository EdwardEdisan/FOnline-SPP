set( ASCOMPILER_SOURCE_DIR "${FOCLASSIC_ROOT_DIR}/../Source/ASCompiler" )
set( ASCOMPILER_LIBS ${FOCLASSIC_LIBS} ScriptBindDummy )

add_executable( ASCompiler "" )
target_sources( ASCompiler
	PRIVATE
		App.cpp
		"${ASCOMPILER_SOURCE_DIR}/ASCompiler.h"
		IniParser.cpp
		IniParser.h
		Log.cpp
		Log.h
		"${ASCOMPILER_SOURCE_DIR}/MainASCompiler.cpp"
		ScriptPragmas.cpp
		ScriptPragmas.h
		ScriptUtils.cpp
		ScriptUtils.h
)
target_compile_definitions( ASCompiler PRIVATE FOCLASSIC_SCRIPT_COMPILER )
target_include_directories( ASCompiler PRIVATE ${FOCLASSIC_INCLUDES} "${ASCOMPILER_SOURCE_DIR}" )
target_link_libraries( ASCompiler ${ASCOMPILER_LIBS} )

set_property( TARGET ASCompiler PROPERTY RELEASE_SUBDIRECTORY "Tools" )

set( ASCOMPILER_SOURCE_DIR "${FOCLASSIC_ROOT_DIR}/../Source/ASCompiler" )
set( ASCOMPILER_LIBS ${FOCLASSIC_LIBS} ScriptBindDummy )

add_executable( ASCompiler "" )
target_sources( ASCompiler
	PRIVATE
		"${CORE_SOURCE_DIR}/App.cpp"
		"${ASCOMPILER_SOURCE_DIR}/ASCompiler.h"
		"${CORE_SOURCE_DIR}/IniParser.cpp"
		"${CORE_SOURCE_DIR}/IniParser.h"
		"${CORE_SOURCE_DIR}/Log.cpp"
		"${CORE_SOURCE_DIR}/Log.h"
		"${ASCOMPILER_SOURCE_DIR}/MainASCompiler.cpp"
		"${SCRIPTING_SOURCE_DIR}/ScriptPragmas.cpp"
		"${SCRIPTING_SOURCE_DIR}/ScriptPragmas.h"
		"${SCRIPTING_SOURCE_DIR}/ScriptUtils.cpp"
		"${SCRIPTING_SOURCE_DIR}/ScriptUtils.h"
)
target_compile_definitions( ASCompiler PRIVATE FOCLASSIC_SCRIPT_COMPILER )
target_include_directories( ASCompiler PRIVATE ${FOCLASSIC_INCLUDES} "${ASCOMPILER_SOURCE_DIR}" )
target_link_libraries( ASCompiler ${ASCOMPILER_LIBS} )

configure_engine_target( ASCompiler )
set_property( TARGET ASCompiler PROPERTY FOLDER "${FOCLASSIC_FOLDER_PREFIX}/Tools" )
copy_engine_program( ASCompiler "${RELEASE_DIR}/Tools" ${FOCLASSIC_COPY_ASCOMPILER_DIR} )

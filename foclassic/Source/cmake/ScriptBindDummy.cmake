add_library( ScriptBindDummy STATIC "" )
target_sources( ScriptBindDummy
	PUBLIC
		"${SCRIPTING_SOURCE_DIR}/ScriptBind.h"
		"${SCRIPTING_SOURCE_DIR}/ScriptUtils.h"
	PRIVATE
		"${SCRIPTING_SOURCE_DIR}/ScriptBind.cpp"
		"${SCRIPTING_SOURCE_DIR}/ScriptUtils.cpp"
)
target_compile_definitions( ScriptBindDummy PRIVATE FOCLASSIC_SCRIPT_COMPILER )
target_include_directories( ScriptBindDummy PRIVATE ${FOCLASSIC_INCLUDES} )
target_link_libraries( ScriptBindDummy angelscript-preprocessor Shared )
configure_engine_target( ScriptBindDummy )
set_property( TARGET ScriptBindDummy PROPERTY FOLDER "${FOCLASSIC_FOLDER_PREFIX}/Libs.Internal" )

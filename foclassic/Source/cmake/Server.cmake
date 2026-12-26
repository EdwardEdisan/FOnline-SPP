set( SERVER_SOURCE_DIR "${FOCLASSIC_ROOT_DIR}/../Source/Server" )
set( SERVER_LIBS     ${FOCLASSIC_LIBS} ScriptBindDummy fltk png_static )

add_executable( Server WIN32 "" )
target_sources( Server
	PRIVATE
		${CLIENT_MAPPER_SERVER_SOURCES}
		${CLIENT_SERVER_SOURCES}
		${MAPPER_SERVER_SOURCES}
		"${SERVER_SOURCE_DIR}/AI.cpp"
		AI.h
		"${SERVER_SOURCE_DIR}/Critter.cpp"
		"${SERVER_SOURCE_DIR}/Critter.h"
		"${SERVER_SOURCE_DIR}/Debugger.cpp"
		Debugger.h
		"${SERVER_SOURCE_DIR}/Dialogs.cpp"
		"${SERVER_SOURCE_DIR}/Dialogs.h"
		FlexRect.h
		"${SERVER_SOURCE_DIR}/Jobs.cpp"
		"${SERVER_SOURCE_DIR}/Jobs.h"
		"${SERVER_SOURCE_DIR}/LogFile.cpp"
		LogFile.h
		"${SERVER_SOURCE_DIR}/MainServer.cpp"
		"${SERVER_SOURCE_DIR}/Map.cpp"
		"${SERVER_SOURCE_DIR}/Map.h"
		"${SERVER_SOURCE_DIR}/MapManager.cpp"
		"${SERVER_SOURCE_DIR}/MapManager.h"
		"${SERVER_SOURCE_DIR}/Server.cpp"
		"${SERVER_SOURCE_DIR}/Server.h"
		"${SERVER_SOURCE_DIR}/ServerClient.cpp"
		"${SERVER_SOURCE_DIR}/ServerItem.cpp"
		"${SERVER_SOURCE_DIR}/ServerNpc.cpp"
		"${SERVER_SOURCE_DIR}/ServerScript.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptClient.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptCritter.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptCritterEvents.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptData.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptExternal.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptImages.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptItems.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptLocations.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptMap.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptMapEvents.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptMapQueries.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptMessages.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptMovement.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptNpc.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptSettings.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptSort.h"
		"${SERVER_SOURCE_DIR}/ServerScriptTime.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptUtils.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptVisibility.cpp"
		"${SERVER_SOURCE_DIR}/ServerScriptWorld.cpp"
		"${SERVER_SOURCE_DIR}/ServerPng.c"
		"${SERVER_SOURCE_DIR}/ThreadSync.cpp"
		ThreadSync.h
		"${SERVER_SOURCE_DIR}/Vars.cpp"
		"${SERVER_SOURCE_DIR}/Vars.h"
		"${SERVER_SOURCE_DIR}/Scores.h"
		"${SERVER_SOURCE_DIR}/ScriptMemoryAudit.h"
		"${SERVER_SOURCE_DIR}/WorldMemoryAudit.h"
		"${SERVER_SOURCE_DIR}/WorldStorage.h"
		Version.h
)
target_compile_definitions( Server PRIVATE FOCLASSIC_SERVER SCRIPT_MULTITHREADING )
target_include_directories( Server PRIVATE ${FOCLASSIC_INCLUDES} "${NETWORK_SOURCE_DIR}" "${WORLD_SOURCE_DIR}" "${SERVER_SOURCE_DIR}" )
target_link_libraries( Server ${SERVER_LIBS} )
if( MSVC )
	# see https://docs.microsoft.com/en-us/cpp/build/reference/largeaddressaware-handle-large-addresses
	set_property( TARGET Server APPEND_STRING PROPERTY LINK_FLAGS "/LARGEADDRESSAWARE " )
endif()

configure_engine_target( Server PlatformServer )
copy_engine_program( Server "${RELEASE_DIR}" ${FOCLASSIC_COPY_SERVER_DIR} )

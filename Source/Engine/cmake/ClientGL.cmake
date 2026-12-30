set( CLIENT_SOURCE_DIR "${CMAKE_SOURCE_DIR}/Source/Client" )
set( CLIENT_LIBS     ${FOCLASSIC_LIBS} acm assimp fltk il jpeg png_static ogg portaudio vorbisfile )
list( APPEND CLIENT_GL_LIBS  ${CLIENT_LIBS} theora ${GL_LIBS} )

set( CLIENT_SOURCES
	"${CLIENT_SOURCE_DIR}/Client.cpp"
	"${CLIENT_SOURCE_DIR}/Client.h"
	"${CLIENT_SOURCE_DIR}/ClientActions.cpp"
	"${CLIENT_SOURCE_DIR}/ClientAnimations.cpp"
	"${CLIENT_SOURCE_DIR}/ClientCritters.cpp"
	"${CLIENT_SOURCE_DIR}/ClientEffects.cpp"
	"${CLIENT_SOURCE_DIR}/ClientKeyboard.cpp"
	"${CLIENT_SOURCE_DIR}/ClientMedia.cpp"
	"${CLIENT_SOURCE_DIR}/ClientMouse.cpp"
	"${CLIENT_SOURCE_DIR}/ClientRegistration.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScriptCritters.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScriptError.h"
	"${CLIENT_SOURCE_DIR}/ClientScriptGraphics.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScriptInterface.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScriptItems.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScriptMap.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScriptMessages.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScriptUtils.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScripts.cpp"
	"${CLIENT_SOURCE_DIR}/ClientScroll.cpp"
	"${CLIENT_SOURCE_DIR}/ClientText.cpp"
	"${CLIENT_SOURCE_DIR}/ClientWindow.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetBuffer.h"
	"${CLIENT_SOURCE_DIR}/ClientNetCritters.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetData.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetEffects.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetItems.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetMaps.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetMessages.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetReceive.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetSend.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetSession.cpp"
	"${CLIENT_SOURCE_DIR}/ClientNetTransport.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterface.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceAim.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceCharacter.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceConsole.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceContainers.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceContextMenu.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceCraft.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceCursor.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceDialog.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceElevator.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceGame.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceHud.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceInit.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceInventory.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceLocalMap.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceMenu.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfacePipBoy.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfacePrompts.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceWorldmap.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterface_MessBox.cpp"
	"${CLIENT_SOURCE_DIR}/Defence.h"
	"${CLIENT_SOURCE_DIR}/FontManager.cpp"
	"${CLIENT_SOURCE_DIR}/FontManager.h"
	"${CLIENT_SOURCE_DIR}/MainClient.cpp"
	"${CLIENT_SOURCE_DIR}/LocalSession.cpp"
	"${CLIENT_SOURCE_DIR}/LocalSession.h"
	"${CLIENT_SOURCE_DIR}/WorldMenu.cpp"
	"${CLIENT_SOURCE_DIR}/QuestManager.cpp"
	"${CLIENT_SOURCE_DIR}/QuestManager.h"
	"${CLIENT_SOURCE_DIR}/ResourceClient.h"
	"${CLIENT_SOURCE_DIR}/SoundManager.cpp"
	"${CLIENT_SOURCE_DIR}/SoundManager.h"
	Version.h
)

add_executable( ClientGL WIN32 "" )
target_sources( ClientGL
	PRIVATE
		${CLIENT_MAPPER_SERVER_SOURCES}
		${CLIENT_MAPPER_SOURCES}
		${CLIENT_SERVER_SOURCES}
		${CLIENT_SOURCES}
)
target_compile_definitions( ClientGL PRIVATE FOCLASSIC_CLIENT )
target_include_directories( ClientGL PRIVATE ${FOCLASSIC_INCLUDES} "${GRAPHICS_SOURCE_DIR}" "${INPUT_SOURCE_DIR}" "${RESOURCES_SOURCE_DIR}" "${WORLD_SOURCE_DIR}" "${NETWORK_SOURCE_DIR}" "${CLIENT_SOURCE_DIR}" )
target_link_libraries( ClientGL windowsapp ${CLIENT_GL_LIBS} )

configure_engine_target( ClientGL PlatformClient )
copy_engine_program( ClientGL "${RELEASE_DIR}" ${FOCLASSIC_COPY_CLIENT_DIR} )

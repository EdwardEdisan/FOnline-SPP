set( CLIENT_SOURCE_DIR "${FOCLASSIC_ROOT_DIR}/../Source/Client" )
set( CLIENT_LIBS     ${FOCLASSIC_LIBS} acm assimp fltk il jpeg png_static ogg portaudio vorbisfile )
list( APPEND CLIENT_GL_LIBS  ${CLIENT_LIBS} theora ${GL_LIBS} )

set( CLIENT_SOURCES
	"${CLIENT_SOURCE_DIR}/Client.cpp"
	"${CLIENT_SOURCE_DIR}/Client.h"
	"${CLIENT_SOURCE_DIR}/ClientInterface.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterface_MessBox.cpp"
	"${CLIENT_SOURCE_DIR}/ClientInterfaceDialog.cpp"
	"${CLIENT_SOURCE_DIR}/Defence.h"
	"${CLIENT_SOURCE_DIR}/FontManager.cpp"
	"${CLIENT_SOURCE_DIR}/FontManager.h"
	"${CLIENT_SOURCE_DIR}/MainClient.cpp"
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
target_link_libraries( ClientGL ${CLIENT_GL_LIBS} )

set( MAPPER_SOURCE_DIR "${FOCLASSIC_ROOT_DIR}/../Source/Mapper" )
set( MAPPER_LIBS     ${FOCLASSIC_LIBS} assimp fltk il jpeg png_static )
list( APPEND MAPPER_GL_LIBS  ${MAPPER_LIBS}        ${GL_LIBS} )

set( MAPPER_SOURCES
	FlexRect.h
	"${MAPPER_SOURCE_DIR}/MainMapper.cpp"
	"${MAPPER_SOURCE_DIR}/Mapper.cpp"
	"${MAPPER_SOURCE_DIR}/Mapper.h"
	"${MAPPER_SOURCE_DIR}/MapperAnimations.cpp"
	"${MAPPER_SOURCE_DIR}/MapperConsole.cpp"
	"${MAPPER_SOURCE_DIR}/MapperInterface.cpp"
	"${MAPPER_SOURCE_DIR}/MapperInterfaceInput.cpp"
	"${MAPPER_SOURCE_DIR}/MapperKeyboard.cpp"
	"${MAPPER_SOURCE_DIR}/MapperMouse.cpp"
	"${MAPPER_SOURCE_DIR}/MapperObjects.cpp"
	"${MAPPER_SOURCE_DIR}/MapperProperties.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScriptError.h"
	"${MAPPER_SOURCE_DIR}/MapperScriptGeometry.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScriptGraphics.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScriptMaps.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScriptMessages.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScriptObjects.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScriptTabs.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScriptUtils.cpp"
	"${MAPPER_SOURCE_DIR}/MapperScripts.cpp"
	"${MAPPER_SOURCE_DIR}/MapperSelection.cpp"
	"${MAPPER_SOURCE_DIR}/MapperTabs.cpp"
	"${MAPPER_SOURCE_DIR}/ResourceMapper.h"
	Version.h
)

add_executable( MapperGL WIN32 "" )
target_sources( MapperGL
	PRIVATE
		${CLIENT_MAPPER_SERVER_SOURCES}
		${CLIENT_MAPPER_SOURCES}
		${MAPPER_SERVER_SOURCES}
		${MAPPER_SOURCES}
)
target_compile_definitions( MapperGL PRIVATE FOCLASSIC_MAPPER )
target_include_directories( MapperGL PRIVATE ${FOCLASSIC_INCLUDES} "${GRAPHICS_SOURCE_DIR}" "${INPUT_SOURCE_DIR}" "${RESOURCES_SOURCE_DIR}" "${WORLD_SOURCE_DIR}" "${MAPPER_SOURCE_DIR}" )
target_link_libraries( MapperGL ${MAPPER_GL_LIBS} )

configure_engine_target( MapperGL PlatformMapper )
copy_engine_program( MapperGL "${RELEASE_DIR}" ${FOCLASSIC_COPY_MAPPER_DIR} )

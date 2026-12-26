##
## process subdirectories
##

add_subdirectory( AngelScript )
add_subdirectory( Libs )

PdbSetup( angelscript )
PdbSetup( angelscript-preprocessor )

message( STATUS "Configuring engine..." )

add_subdirectory( Shared )

##
## configure pratform libraries
##

if( UNIX )
	set( PLATFORM_LIBS dl rt )
elseif( WIN32 )
	set( PLATFORM_LIBS
		dbghelp # Debugger.cpp Exception.cpp
		psapi # Exception.cpp
		ws2_32 # pthreads?
	)
endif()

if( UNIX )
	find_package( X11 REQUIRED )
	set( PLATFORM_CLIENT_LIBS ${X11_LIBRARIES} Xrender Xft Xi Xinerama fontconfig )
	set( PLATFORM_MAPPER_LIBS ${PLATFORM_CLIENT_LIBS} )
	set( PLATFORM_SERVER_LIBS ${X11_LIBRARIES} Xft Xinerama fontconfig )
elseif( WIN32 )

	set( PLATFORM_CLIENT_LIBS Iphlpapi )
endif()

add_library( Platform INTERFACE )
target_link_libraries( Platform INTERFACE ${PLATFORM_LIBS} )

add_library( PlatformClient INTERFACE )
target_link_libraries( PlatformClient INTERFACE ${PLATFORM_CLIENT_LIBS} )

add_library( PlatformMapper INTERFACE )
target_link_libraries( PlatformMapper INTERFACE ${PLATFORM_MAPPER_LIBS} )

add_library( PlatformServer INTERFACE )
target_link_libraries( PlatformServer INTERFACE ${PLATFORM_SERVER_LIBS} )

##
## Cmd tool
##

add_subdirectory( Cmd )

##
## configure applications libraries
##

set( FOCLASSIC_LIBS     angelscript angelscript-preprocessor Shared )
set( FOCLASSIC_INCLUDES ${FOCLASSIC_INCLUDE_DIR} ${CMAKE_CURRENT_LIST_DIR} )

# These files import std before Windows SDK headers declaring RPC byte.
set_source_files_properties(ScriptBind.cpp ScriptPragmas.cpp PROPERTIES COMPILE_DEFINITIONS "_HAS_STD_BYTE=0")

find_package( OpenGL REQUIRED )
set( GL_LIBS fltkgl glew OpenGL::GL OpenGL::GLU )

include( cmake/CommonSources.cmake )

##
## ScriptBindDummy
##

add_library( ScriptBindDummy STATIC "" )
target_sources( ScriptBindDummy
	PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/ScriptBind.h
		${CMAKE_CURRENT_LIST_DIR}/ScriptUtils.h
	PRIVATE
		ScriptBind.cpp
		ScriptUtils.cpp
)
target_compile_definitions( ScriptBindDummy PRIVATE FOCLASSIC_SCRIPT_COMPILER )
target_include_directories( ScriptBindDummy PRIVATE ${FOCLASSIC_INCLUDES} )
target_link_libraries( ScriptBindDummy angelscript-preprocessor Shared )

include( cmake/ClientGL.cmake )
include( cmake/MapperGL.cmake )
include( cmake/Server.cmake )
include( cmake/ASCompiler.cmake )

##
## finalize configuration
##

if( UNIX )
	set( arrow "-\\>" )
elseif( WIN32 )
	set( arrow "to" )
endif()

get_property( FOCLASSIC_APPS DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY BUILDSYSTEM_TARGETS )
foreach( target IN LISTS FOCLASSIC_APPS )

	if( "${target}" MATCHES "^Platform" )
		continue()
	endif()

	##
	## shared configuration
	##

	# configure .pdb files creation
	PdbSetup( ${target} )

	# released sources/headers should be aware of engine compilation
	target_compile_definitions( ${target} PRIVATE FOCLASSIC_ENGINE )

	# linux-specific configuration
	if( UNIX )
		if( CMAKE_CXX_STANDARD LESS 17 )
			set_property( TARGET ${target} APPEND_STRING PROPERTY COMPILE_FLAGS "-Wno-invalid-offsetof " )
		endif()
	# windows-specific configuration
	elseif( WIN32 )
		# n/c
		target_compile_definitions( ${target} PRIVATE WINVER=0x0501 ) # Windows XP
		target_compile_definitions( ${target} PRIVATE WIN32_LEAN_AND_MEAN )

		if( MSVC )
			# see https://docs.microsoft.com/en-us/cpp/build/reference/opt-optimizations
			set_property( TARGET ${target} APPEND_STRING PROPERTY LINK_FLAGS "/OPT:REF " )
		endif()

		# include version informations
		target_sources( ${target} PRIVATE ${FOCLASSIC_ROOT_DIR}/Resources/VersionInfo.rc )
	endif()

	##
	## add platform libraries
	##

	target_link_libraries( ${target} Platform )
	if( "${target}" MATCHES "^ClientGL$" )
		target_link_libraries( ${target} PlatformClient )
	elseif( "${target}" MATCHES "^MapperGL$" )
		target_link_libraries( ${target} PlatformMapper )
	elseif( "${target}" STREQUAL "Server" )
		target_link_libraries( ${target} PlatformServer )
	endif()

	##
	## prepare for release
	## copy binaries to custom directory (optional)
	##

	set( dir "${RELEASE_DIR}" )
	get_property( subdir TARGET ${target} PROPERTY RELEASE_SUBDIRECTORY )
	if( subdir )
		set( dir "${RELEASE_DIR}/${subdir}" )
	endif()

	set( copy_to "${dir}" )
	if( "${target}" STREQUAL "ScriptBindDummy" )
		unset( copy_to )
	endif()

	if( "${target}" MATCHES "^ClientGL$" )
		list( APPEND copy_to ${FOCLASSIC_COPY_CLIENT_DIR} )
	elseif( "${target}" MATCHES "^MapperGL$" )
		list( APPEND copy_to ${FOCLASSIC_COPY_MAPPER_DIR} )
	elseif( "${target}" MATCHES "^Server$" )
		list( APPEND copy_to ${FOCLASSIC_COPY_SERVER_DIR} )
	elseif( "${target}" MATCHES "^ASCompiler$" )
		list( APPEND copy_to ${FOCLASSIC_COPY_ASCOMPILER_DIR} )
	endif()

	foreach( copy_dir IN LISTS copy_to )
		# copy executables
		add_custom_command( TARGET ${target}
			POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E echo "${target} ${arrow} $<SHELL_PATH:${copy_dir}/$<TARGET_FILE_NAME:${target}>>"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:${target}> ${copy_dir}/$<TARGET_FILE_NAME:${target}>
		)

		if( MSVC )
			# copy .pdb files
			add_custom_command( TARGET ${target}
				POST_BUILD
					COMMAND ${CMAKE_COMMAND} -E echo "${target} ${arrow} $<SHELL_PATH:${copy_dir}/$<TARGET_PDB_FILE_NAME:${target}>>"
					COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_PDB_FILE_DIR:${target}>/$<TARGET_PDB_FILE_NAME:${target}>.PUBLIC ${copy_dir}/$<TARGET_PDB_FILE_NAME:${target}>
			)
		endif()
	endforeach()

	##
	## prettify IDE
	##

	if( "${target}" STREQUAL "ASCompiler")
		set_property( TARGET ${target} PROPERTY FOLDER "${FOCLASSIC_FOLDER_PREFIX}/Tools" )
	elseif( "${target}" STREQUAL "ScriptBindDummy")
		set_property( TARGET ${target} PROPERTY FOLDER "${FOCLASSIC_FOLDER_PREFIX}/Libs.Internal" )
	else()
		set_property( TARGET ${target} PROPERTY FOLDER "${FOCLASSIC_FOLDER_PREFIX}" )
	endif()

	##

	message( STATUS "Configured ${target}" )

endforeach()

##
##
##


##
## prettify IDE
##

source_group( " "           REGULAR_EXPRESSION "\.([Cc]|[Cc][Pp][Pp]|[Hh][Pp][Pp]|[Hh])$" )
source_group( "AngelScript" REGULAR_EXPRESSION "${SOURCE_DIR}/AngelScript" )
source_group( "CMake"       REGULAR_EXPRESSION "[Cc][Mm][Aa][Kk][Ee]" )
source_group( "Shared"      REGULAR_EXPRESSION "${SOURCE_DIR}/Shared" )
source_group( "Misc"
	FILES
		"${FOCLASSIC_ROOT_DIR}/Resources/VersionInfo.rc"
)

message( STATUS "Configuring engine... OK" )

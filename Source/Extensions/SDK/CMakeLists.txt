##
## configuration
##

# directories
set( RELEASE_EXTENSIONS_DIR "${RELEASE_DIR}/Extensions" )

# special files
set( EXTENSIONS_HEADER_FILE "${CMAKE_CURRENT_LIST_DIR}/FOClassic.h" )

# create cmake functions file
# this must be done before any extension configuration
file( TIMESTAMP "${FOCLASSIC_CMAKE_DIR}/FOClassic.cmake" EXTENSIONS_CONTENT_TIMESTAMP "%d.%m.%Y" )
configure_file( "${FOCLASSIC_CMAKE_DIR}/FOClassic.cmake" "${RELEASE_CMAKE_DIR}/FOClassic.cmake" @ONLY NEWLINE_STYLE LF )

# create extensions header
# this must be done before any extension configuration
file( TIMESTAMP "${EXTENSIONS_HEADER_FILE}" EXTENSIONS_CONTENT_TIMESTAMP "%d.%m.%Y" )
configure_file( "${EXTENSIONS_HEADER_FILE}" "${RELEASE_HEADERS_DIR}/FOClassic.h" @ONLY NEWLINE_STYLE LF )

# create angelscript headers
# this must be done before any extension configuration
foreach( header IN ITEMS angelscript )
	configure_file( "${AS_DIR}/${header}.h" "${RELEASE_DIR}/Headers/AngelScript/${header}.h" @ONLY NEWLINE_STYLE LF )
endforeach()
foreach( header IN ITEMS scriptany scriptarray scriptdictionary scriptfile scriptmath scriptstring )
	configure_file( "${AS_ADDONS_DIR}/${header}.h" "${RELEASE_DIR}/Headers/AngelScript/${header}.h" @ONLY NEWLINE_STYLE LF )
endforeach()

# additional extensions headers
foreach( header IN ITEMS CommandLine.h Ini.h )
	file( TIMESTAMP "${SHARED_DIR}/${header}" EXTENSIONS_CONTENT_TIMESTAMP "%d.%m.%Y" )
	configure_file( "${SHARED_DIR}/${header}" "${RELEASE_HEADERS_DIR}/${header}" @ONLY NEWLINE_STYLE LF )
endforeach()

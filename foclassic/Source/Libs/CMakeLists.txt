message( STATUS "Configuring libraries..." )

add_subdirectory(acm)
add_subdirectory(angelscript-preprocessor)
add_subdirectory(sha2)
include("${CMAKE_SOURCE_DIR}/cmake/Dependencies.cmake")

set_property( TARGET acm angelscript-preprocessor glew sha2 zlib PROPERTY FOLDER "${FOCLASSIC_FOLDER_PREFIX}/Libs" )

message( STATUS "Configuring libraries... OK" )

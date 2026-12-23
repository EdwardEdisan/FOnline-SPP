if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(dx_arch x64)
else()
    set(dx_arch x86)
endif()

add_library( dx9 INTERFACE )
target_include_directories( dx9 INTERFACE ${CMAKE_CURRENT_SOURCE_DIR} )

if( WIN32 )
	target_link_libraries( dx9
		INTERFACE
			${CMAKE_CURRENT_SOURCE_DIR}/${dx_arch}/d3d9.lib
			${CMAKE_CURRENT_SOURCE_DIR}/${dx_arch}/d3dx9.lib
			${CMAKE_CURRENT_SOURCE_DIR}/${dx_arch}/d3dxof.lib
			${CMAKE_CURRENT_SOURCE_DIR}/${dx_arch}/DxErr.lib
			${CMAKE_CURRENT_SOURCE_DIR}/${dx_arch}/dxguid.lib
	)
endif()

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

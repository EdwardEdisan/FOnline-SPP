function( configure_engine_target target )
	PdbSetup( ${target} )
	target_compile_definitions( ${target} PRIVATE FOCLASSIC_ENGINE )
	if( UNIX AND CMAKE_CXX_STANDARD LESS 17 )
		set_property( TARGET ${target} APPEND_STRING PROPERTY COMPILE_FLAGS "-Wno-invalid-offsetof " )
	elseif( WIN32 )
		target_compile_definitions( ${target} PRIVATE WINVER=0x0501 WIN32_LEAN_AND_MEAN )
		if( MSVC )
			set_property( TARGET ${target} APPEND_STRING PROPERTY LINK_FLAGS "/OPT:REF " )
		endif()
		target_sources( ${target} PRIVATE "${FOCLASSIC_ROOT_DIR}/Resources/VersionInfo.rc" )
	endif()
	target_link_libraries( ${target} Platform ${ARGN} )
	set_property( TARGET ${target} PROPERTY FOLDER "${FOCLASSIC_FOLDER_PREFIX}" )
	message( STATUS "Configured ${target}" )
endfunction()

function( copy_engine_program target release_dir )
	if( UNIX )
		set( arrow "-\>" )
	else()
		set( arrow "to" )
	endif()
	set( copy_to "${release_dir}" ${ARGN} )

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
endfunction()

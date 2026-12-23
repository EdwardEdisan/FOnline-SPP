# Test executables also run outside the MSVC command prompt.
set(test_port 2239)
if(ASAN_RUNTIME)
    set(test_port 2242)
    get_filename_component(exe_dir "${exe}" DIRECTORY)
    get_filename_component(exe_name "${exe}" NAME_WE)
    file(COPY "${ASAN_RUNTIME}" "${exe_dir}/${exe_name}.pdb" DESTINATION "${diagnostic_dir}")
endif()

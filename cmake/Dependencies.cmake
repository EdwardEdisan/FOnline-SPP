include(FetchContent)
include(ExternalProject)
# repo records provenance only. The input must always be a local file.
function(spp_source name repo ref sha)
    set(archive "${CMAKE_SOURCE_DIR}/third_party/sources/${name}-${ref}.tar.gz")
    if(NOT EXISTS "${archive}")
        message(FATAL_ERROR "Missing ${archive}. Restore the archive from Git. No network fallback.")
    endif()
    file(SHA256 "${archive}" actual)
    string(TOUPPER "${actual}" actual)
    if(NOT actual STREQUAL sha)
        message(FATAL_ERROR "Unexpected SHA256 for ${archive}. Expected ${sha}, got ${actual}")
    endif()
    FetchContent_Declare(${name} URL "${archive}" URL_HASH SHA256=${sha}
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR no-auto-configure)
    FetchContent_MakeAvailable(${name})
    set(${name}_src "${${name}_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

spp_source(fltk fltk/fltk release-1.3.11 2378A965971EAA7325DECC7B48DEEF9AB666C7FDB4C244FCD95FCE0ECDDDC6C3)
spp_source(libpng pnggroup/libpng v1.6.59 2540302A1844AD2B2B501977ABECFA850F265F97B78F065A712AB4074A89F5B5)
spp_source(portaudio PortAudio/portaudio v19.7.0 5AF29BA58BBDBB7BBCEFAAECC77EC8FC413F0DB6F4C4E286C40C3E1B83174FA0)
spp_source(libjpeg-turbo libjpeg-turbo/libjpeg-turbo 3.1.3 3A13A5BA767DC8264BC40B185E41368A80D5D5F945944D1DBAA4B2FB0099F4E5)

# Upstream release tarball includes the generated OpenGL and WGL bindings.
spp_source(glew nigels-com/glew 2.3.1 B64790F94B926ACD7E8F84C5D6000A86CB43967BD1E688B03089079799C9E889)
add_library(glew STATIC "${glew_src}/src/glew.c")
target_include_directories(glew PUBLIC "${glew_src}/include")
target_compile_definitions(glew PUBLIC GLEW_STATIC)

set(deps "${CMAKE_BINARY_DIR}/deps")
# Text.cpp uses FLTK's Unicode case table, which is not a public header.
configure_file("${fltk_src}/src/xutf8/headers/case.h" "${deps}/case/FL/case.h" COPYONLY)
set(SPP_CASE_HEADERS "${deps}/case" PARENT_SCOPE)
set(common -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
    -DCMAKE_MSVC_RUNTIME_LIBRARY=${CMAKE_MSVC_RUNTIME_LIBRARY})
ExternalProject_Add(spp_jpeg SOURCE_DIR "${libjpeg-turbo_src}" BINARY_DIR "${deps}/jpeg"
    CMAKE_ARGS ${common} -DENABLE_SHARED=OFF -DWITH_SIMD=OFF -DWITH_TURBOJPEG=OFF
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target jpeg-static --parallel 4
    BUILD_BYPRODUCTS "${deps}/jpeg/jpeg-static.lib" INSTALL_COMMAND "")
add_library(jpeg INTERFACE)
add_dependencies(jpeg spp_jpeg)
target_link_libraries(jpeg INTERFACE "${deps}/jpeg/jpeg-static.lib")

# MSVC provides both functions in math.h. Remove FLTK 1.3's duplicate definitions.
set(math_header "${fltk_src}/FL/math.h")
file(READ "${math_header}" math_code)
if(math_code MATCHES "inline double copysign")
    string(REGEX REPLACE "inline double (rint|copysign)[^\n]*" "" math_code "${math_code}")
    file(WRITE "${math_header}" "${math_code}")
endif()
# FLTK 1.3.11 registers a static IDropTarget. Its last COM Release must
# not delete the singleton when OleUninitialize runs at application exit.
set(drop_file "${fltk_src}/src/fl_dnd_win32.cxx")
file(READ "${drop_file}" drop_code)
set(old_release "    nTemp = --m_cRefCount;\n    if(nTemp==0)\n      delete this;\n    return nTemp;\n  }\n  HRESULT STDMETHODCALLTYPE DragEnter")
set(new_release "    nTemp = --m_cRefCount;\n    return nTemp; // static flDropTarget\n  }\n  HRESULT STDMETHODCALLTYPE DragEnter")
string(FIND "${drop_code}" "${old_release}" drop_at)
if(NOT drop_at EQUAL -1)
    string(REPLACE "${old_release}" "${new_release}" drop_code "${drop_code}")
    file(WRITE "${drop_file}" "${drop_code}")
elseif(NOT drop_code MATCHES "return nTemp; // static flDropTarget")
    message(FATAL_ERROR "Unexpected FLTK drop target implementation")
endif()
ExternalProject_Add(spp_fltk SOURCE_DIR "${fltk_src}" BINARY_DIR "${deps}/fltk"
    CMAKE_ARGS ${common} -DFLTK_MSVC_RUNTIME_DLL=${SPP_ASAN} -DFLTK_BUILD_TEST=OFF -DOPTION_USE_SYSTEM_ZLIB=OFF
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target fltk fltk_gl --parallel 4
    BUILD_BYPRODUCTS "${deps}/fltk/lib/fltk.lib" "${deps}/fltk/lib/fltk_gl.lib" INSTALL_COMMAND "")
ExternalProject_Add_StepDependencies(spp_fltk build "${drop_file}")
add_library(fltk INTERFACE)
add_dependencies(fltk spp_fltk)
target_include_directories(fltk INTERFACE "${deps}/fltk" "${fltk_src}")
target_link_libraries(fltk INTERFACE "${deps}/fltk/lib/fltk.lib" comctl32)
add_library(fltkgl INTERFACE)
target_link_libraries(fltkgl INTERFACE "${deps}/fltk/lib/fltk_gl.lib" fltk)

# PortAudio initializes every compiled host, including unused MME devices.
# Keep Windows on shared WASAPI for both enumeration and playback.
if(WIN32)
    set(PA_USE_WMME OFF CACHE BOOL "PortAudio MME" FORCE)
    set(PA_USE_DS OFF CACHE BOOL "PortAudio DirectSound" FORCE)
    set(PA_USE_ASIO OFF CACHE BOOL "PortAudio ASIO" FORCE)
    set(PA_USE_WDMKS OFF CACHE BOOL "PortAudio WDM/KS" FORCE)
    set(PA_USE_WDMKS_DEVICE_INFO OFF CACHE BOOL "PortAudio WDM/KS device info" FORCE)
    set(PA_USE_WASAPI ON CACHE BOOL "PortAudio WASAPI" FORCE)
endif()
set(PA_BUILD_SHARED OFF CACHE BOOL "")
set(PA_DISABLE_INSTALL ON CACHE BOOL "")
add_subdirectory("${portaudio_src}" "${deps}/portaudio" EXCLUDE_FROM_ALL)
add_library(portaudio ALIAS portaudio_static)

spp_source(ogg xiph/ogg v1.3.6 95B643DA661155D79DB9DE2FCA55DAED3A8D491039829DEF246AACB3D9201C81)
spp_source(vorbis xiph/vorbis v1.3.7 270C76933D0934E42C5EE0A54A36280E2D87AF1DE3CC3E584806357E237AFD13)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
add_subdirectory("${ogg_src}" "${deps}/ogg" EXCLUDE_FROM_ALL)
file(WRITE "${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/ogg-config.cmake" "set(Ogg_FOUND TRUE)\n")
# Guard the two optional APIs in Vorbis 1.3.7 (CVE-2026-137078/137079).
set(vf "${vorbis_src}/lib/vorbisfile.c")
file(READ "${vf}" code)
if(NOT code MATCHES "SPP_VORBIS_GUARDS")
    string(REPLACE "return((double)time_total+(double)(vf->pcm_offset-pcm_total)/vf->vi[link].rate);"
        "if(link < 0) return OV_EINVAL; /* SPP_VORBIS_GUARDS */\n  return((double)time_total+(double)(vf->pcm_offset-pcm_total)/vf->vi[link].rate);" code "${code}")
    string(REPLACE "if(samples==0){\n      for(i=0;i<vi->channels;i++)\n        memset(lappcm[i]+lapcount,0,sizeof(**pcm)*lapsize-lapcount);"
        "if(samples<=0){\n      for(i=0;i<vi->channels;i++)\n        memset(lappcm[i]+lapcount,0,sizeof(**pcm)*(lapsize-lapcount));" code "${code}")
    if(NOT code MATCHES "SPP_VORBIS_GUARDS" OR NOT code MATCHES "if[(]samples<=0[)]")
        message(FATAL_ERROR "Vorbis guards did not apply")
    endif()
    file(WRITE "${vf}" "${code}")
endif()
add_subdirectory("${vorbis_src}" "${deps}/vorbis" EXCLUDE_FROM_ALL)

spp_source(zlib madler/zlib v1.3.2 B99A0B86C0BA9360EC7E78C4F1E43B1CBDF1E6936C8FA0F6835C0CD694A495A1)
set(ZLIB_BUILD_SHARED OFF CACHE BOOL "")
set(ZLIB_BUILD_TESTING OFF CACHE BOOL "")
set(ZLIB_INSTALL OFF CACHE BOOL "")
add_subdirectory("${zlib_src}" "${deps}/zlib" EXCLUDE_FROM_ALL)
# SPP uses memory compression, never the gzFile API (CVE-2026-85091).
get_target_property(z_sources zlibstatic SOURCES)
list(FILTER z_sources EXCLUDE REGEX "(^|/)gz(close|lib|read|write)[.]c$")
set_property(TARGET zlibstatic PROPERTY SOURCES "${z_sources}")
# Isolate FOClassic MiniZip from the old zlib.h in its source directory.
foreach(file ioapi.c ioapi.h unzip.c unzip.h)
    configure_file("zlib/${file}" "${deps}/minizip/${file}" COPYONLY)
endforeach()
add_library(zlib STATIC "${deps}/minizip/ioapi.c" "${deps}/minizip/unzip.c")
target_include_directories(zlib PUBLIC "${deps}/minizip")
target_link_libraries(zlib PUBLIC zlibstatic)
add_library(ZLIB::ZLIB ALIAS zlib)
file(WRITE "${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/zlib-config.cmake" "set(ZLIB_FOUND TRUE)\n")
set(PNG_SHARED OFF CACHE BOOL "")
set(PNG_TESTS OFF CACHE BOOL "")
set(PNG_TOOLS OFF CACHE BOOL "")
add_subdirectory("${libpng_src}" "${deps}/png" EXCLUDE_FROM_ALL)


spp_source(pthreads sourceware 2-9-1 E6ACA7AEA8DE33D9C8580BCB3A0EA3EC0A7ACE4BA3F4E263AC7C7B66BC95FB4D)
add_library(pthread STATIC "${pthreads_src}/pthread.c")
target_include_directories(pthread PUBLIC "${pthreads_src}")
target_compile_definitions(pthread PUBLIC PTW32_STATIC_LIB PRIVATE PTW32_BUILD)

spp_source(theora xiph/theora v1.2.0 E0C35771B425C32A052FFB358A2AED14219340AB850B48DC85B01939C0513A31)
add_library(theora STATIC)
foreach(unit apiwrapper bitpack decapiwrapper decinfo decode dequant fragment huffdec idct info internal quant state)
    target_sources(theora PRIVATE "${theora_src}/lib/${unit}.c")
endforeach()
target_include_directories(theora PUBLIC "${theora_src}/include" "${theora_src}/include/theora")
target_link_libraries(theora PUBLIC ogg)

spp_source(devil DentonW/DevIL v1.8.0 52129F247B26FCB5554643C9E6BBEE75C4B9717735FDBF3C6EBFF08CEE38AD37)
set(il_root "${devil_src}/DevIL")
foreach(fmt EXR JP2 LCMS MNG TIF WDP)
    set(IL_NO_${fmt} 1)
endforeach()
# No GIF loading in SPP (CVE-2017-20286). DevIL's template undefines this flag.
file(READ "${il_root}/src-IL/include/config.h.cmake.in" il_config)
string(REPLACE "#undef IL_NO_GIF" "#define IL_NO_GIF 1" il_config "${il_config}")
file(CONFIGURE OUTPUT "${deps}/il/config.h" CONTENT "${il_config}")
file(GLOB il_files "${il_root}/src-IL/src/*.cpp")
add_library(il STATIC ${il_files})
target_compile_definitions(il PUBLIC IL_STATIC_LIB PRIVATE JPEGSTATIC)
target_include_directories(il PUBLIC "${il_root}/include/IL" PRIVATE "${il_root}/include"
    "${il_root}/src-IL/include" "${deps}/il" "${deps}/jpeg" "${libjpeg-turbo_src}/src")
target_link_libraries(il PRIVATE png_static jpeg)

spp_source(distorm gdabah/distorm 3.5.2 EF858F430D16156DEA2EDC910750CABF2A21154B24CFA7EDF714A8EA8799F1D9)
file(GLOB distorm_files "${distorm_src}/src/*.c")
add_library(distorm STATIC ${distorm_files})
target_compile_definitions(distorm PRIVATE DISTORM_STATIC SUPPORT_64BIT_OFFSET)
target_include_directories(distorm PUBLIC "${distorm_src}/include" "${LIBS_DIR}/distorm.bin")

if(SPP_X64_TOOLS)
    # The encoder is used only for a synthetic frame in the codec test.
    add_library(spp_test_encoder STATIC EXCLUDE_FROM_ALL)
    foreach(unit analyze fdct encfrag encapiwrapper encinfo encode enquant huffenc mathops mcenc rate tokenize)
        target_sources(spp_test_encoder PRIVATE "${theora_src}/lib/${unit}.c")
    endforeach()
    target_link_libraries(spp_test_encoder PUBLIC theora)
    # Only DirectX .x meshes are referenced by the shipped FO3D descriptors.
    spp_source(assimp assimp/assimp v6.0.6-spp C419B5A77ADB072BA31CC3437DF43930B120C9855A27F8B01B04DD69D15C2370)
    set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "")
    set(ASSIMP_BUILD_X_IMPORTER ON CACHE BOOL "")
    set(ASSIMP_NO_EXPORT ON CACHE BOOL "")
    set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "")
    set(ASSIMP_INSTALL OFF CACHE BOOL "")
    set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "")
    set(ASSIMP_IGNORE_GIT_HASH ON CACHE BOOL "")
    set(ASSIMP_BUILD_MINIZIP ON CACHE BOOL "")
    # Reuse the pinned zlib target, avoiding both system lookup and bundled zlib.
    set(ZLIB_FOUND TRUE)
    set(ZLIB_LIBRARIES zlibstatic)
    set(ZLIB_INCLUDE_DIR "${zlib_src}" "${deps}/zlib")
    set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "")
    add_subdirectory("${assimp_src}" "${deps}/assimp" EXCLUDE_FROM_ALL)
    # Assimp sets its own C++17 default instead of inheriting the project standard.
    target_compile_features(assimp PRIVATE cxx_std_20)
    # Assimp forces /D_DEBUG even when the project selects the release CRT.
    target_compile_options(assimp PRIVATE "$<$<CONFIG:Debug>:/U_DEBUG>")
endif()

#pragma once

#include <filesystem>
#include <fstream>
#include "Defines.h"

// Cheap preflight only. The server still validates the full simulation on load.
inline bool HasWorldSaveHeader( const std::filesystem::path& path )
{
    std::error_code error;
    if( std::filesystem::file_size( path, error ) < 16 || error ) return false;
    std::ifstream in( path, std::ios::binary );
    unsigned char header[6] {};
    unsigned short end = 0;
    in.read( reinterpret_cast<char*>( header ), sizeof(header) );
    in.seekg( -2, std::ios::end );
    in.read( reinterpret_cast<char*>( &end ), sizeof(end) );
    BINARY_SIGNATURE( signature, BINARY_TYPE_WORLDSAVE, WORLD_SAVE_LAST );
    return in && BINARY_SIGNATURE_VALID( signature, header ) && end == BINARY_SIGNATURE_VERSION( header ) &&
           end >= WORLD_SAVE_V1 && end <= WORLD_SAVE_LAST;
}

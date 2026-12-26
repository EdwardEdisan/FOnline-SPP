#pragma once

#include "FileSystem.h"
#include <memory>

struct FileCloser
{
    void operator()( void* file ) const noexcept { FileClose( file ); }
};

using FileHandle = std::unique_ptr<void, FileCloser>;

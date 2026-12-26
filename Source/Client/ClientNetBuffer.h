#pragma once

#include "Log.h"

// Check buffer for error
#define CHECK_IN_BUFF_ERROR                          \
    if( Bin.IsError() )                              \
    {                                                \
        WriteLogF( _FUNC_, " - Wrong MSG data.\n" ); \
        return;                                      \
    }

#pragma once

// The engine and its DLLs exchange AngelScript interfaces directly.
static_assert( ANGELSCRIPT_VERSION == 22701, "Review the engine and extension SDKs together when upgrading AngelScript" );
static_assert( sizeof(asPWORD) == 8 && sizeof(void*) == 8 );
static_assert( sizeof(asDWORD) == 4 && sizeof(asQWORD) == 8 );
static_assert( sizeof(float) == 4 && sizeof(double) == 8 );

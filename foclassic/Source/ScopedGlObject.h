#pragma once

#include "GraphicStructures.h"
#include <utility>

// Temporary ownership during initialization, while the GL context is current.
// On success the existing renderer caches take over until explicit shutdown.
template<auto Destroy>
struct ScopedGlObject
{
    GLuint id = 0;

    ScopedGlObject() = default;
    ScopedGlObject( const ScopedGlObject& ) = delete;
    ScopedGlObject& operator=( const ScopedGlObject& ) = delete;
    ~ScopedGlObject() { reset(); }

    GLuint release() { return std::exchange( id, 0u ); }
    void reset()
    {
        if( id )
            Destroy( release() );
    }
};

using ScopedShader = ScopedGlObject<[]( GLuint id ) { glDeleteShader( id ); }>;
using ScopedProgram = ScopedGlObject<[]( GLuint id ) { glDeleteProgram( id ); }>;
using ScopedBuffer = ScopedGlObject<[]( GLuint id ) { glDeleteBuffers( 1, &id ); }>;
using ScopedVertexArray = ScopedGlObject<[]( GLuint id ) { glDeleteVertexArrays( 1, &id ); }>;

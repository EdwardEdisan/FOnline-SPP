#pragma once
#include "GraphicLoader.h"
#include "ResourceManager.h"
#include <cstring>

// Isolated process before window creation. GLEW calls record ownership transfers
// without requiring an OpenGL driver or touching the user's resource files.
struct GraphicsResourcesX64
{
    static inline unsigned deleted[10]{};

    static void __stdcall Record( GLuint id )
    {
        ++deleted[id < 10 ? id : 0];
    }
    static void __stdcall RecordMany( GLsizei count, const GLuint* ids )
    {
        for( GLsizei i = 0; i < count; ++i )
            Record( ids[i] );
    }
    static void __stdcall Unbind( GLuint id )
    {
        if( id )
            Record( 0 );
    }

    static bool Run()
    {
        GameOpt.OpenGLDebug = false;
        __GLEW_ARB_framebuffer_object = GL_TRUE;
        glDeleteBuffers = RecordMany;
        glDeleteVertexArrays = RecordMany;
        glDeleteFramebuffers = RecordMany;
        glDeleteRenderbuffers = RecordMany;
        glUseProgram = Unbind;
        glDeleteProgram = Record;

        for( unsigned pass = 1; pass <= 2; ++pass )
        {
            SprMngr.vaMain = 1;
            SprMngr.vbMain = 2;
            SprMngr.ibMain = 3;
            RenderTarget target{};
            target.FBO = 4;
            target.DepthStencilBuffer = 5;
            target.TargetTexture = new Texture();
            auto* cached = new Texture();
            cached->Name = new char[8]{};
            cached->Data = new uint8[16]{};
            GraphicLoader::loadedTextures.push_back( cached );
            auto* root = new Frame();
            auto* child = new Frame();
            root->Children.push_back( child );
            auto& mesh = child->Mesh.emplace_back();
            mesh.VAO = 6;
            mesh.VBO = 7;
            mesh.IBO = 8;
            GraphicLoader::loadedModels.push_back( root );
            auto* effect = new Effect{};
            effect->Program = 9;
            GraphicLoader::loadedEffects.push_back( effect );
            Effect::GenericDefault = effect;
            Effect::Generic = new Effect( *effect );
            ResMngr.loadedAnims.emplace( 1, LoadedAnim( RES_ITEMS, new AnyFrames() ) );
            ResMngr.critterFrames.emplace( 2, new AnyFrames() );
            ResMngr.FreeResources( RES_ITEMS );
            if( !ResMngr.loadedAnims.empty() || ResMngr.critterFrames.size() != 1 )
                return false;
            for( int repeat = 0; repeat < 2; ++repeat )
            {
                ResMngr.Finish();
                SprMngr.FreeBuffers();
                SprMngr.DeleteRenderTarget( target );
                GraphicLoader::FreeTexture( nullptr );
                GraphicLoader::FreeModels();
                GraphicLoader::FreeEffects();
            }
            if( target.TargetTexture || !GraphicLoader::loadedTextures.empty() )
                return false;
            if( deleted[0] || Effect::Generic || Effect::GenericDefault || !ResMngr.critterFrames.empty() )
                return false;
            for( unsigned i = 1; i < 10; ++i )
                if( deleted[i] != pass )
                    return false;
        }
        return true;
    }
};

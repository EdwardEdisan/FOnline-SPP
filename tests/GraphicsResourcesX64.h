#pragma once
#include "GraphicLoader.h"
#include "ResourceManager.h"
#include "ScopedGlObject.h"
#include "SpriteFileCache.h"
#include <cstring>
#include <memory>
#include <zlib.h>

// Run() uses GLEW stand-ins before window creation. CheckSpriteReadback()
// exercises the normal SPR loader with the renderer running.
struct GraphicsResourcesX64
{
    static bool CheckSpriteReadback()
    {
        // One direction, one frame and one opaque pixel in the first layer.
        FileManager file;
        file.SetStr( "<sprite>" );
        file.SetPosOutBuf( 25 );
        file.SetLEUInt( 1 ); // sequences
        file.SetLEUInt( 1 ); // frame numbers
        file.SetLEUShort( 0 );
        file.SetLEUInt( 0 );
        file.SetLEUInt( 4 );
        file.SetStr( "idle" );
        file.SetLEUShort( 0 );
        const uint animation = file.GetOutBufLen();
        file.SetStr( "<spranim>" );
        file.SetPosOutBuf( animation + 12 );
        const uint images = animation + 12 + 4 * sizeof(uint) + 4 * sizeof(uint);
        file.SetLEUInt( images );
        file.SetLEUInt( 0 ); // collection name length
        file.SetLEUInt( 1 );
        file.SetLEUInt( 1 );
        file.SetPosOutBuf( images ); // empty bounding box
        file.SetStr( "<spranim_img>" );
        file.SetPosOutBuf( images + 14 );
        file.SetLEUShort( 0x31 );
        file.SetLEUInt( 1 ); // first palette
        file.SetLEUInt( 0x123456 );
        for( int i = 0; i < 3; ++i )
            file.SetLEUInt( 0 );
        file.SetUChar( 1 ); // layer present
        file.SetLEUInt( 0 );
        file.SetLEUInt( 0 );
        file.SetStr( "<zar>" );
        file.SetUChar( 0 );
        file.SetLEUShort( 0x34 );
        file.SetLEUInt( 1 ); // width
        file.SetLEUInt( 1 ); // height
        file.SetUChar( 0 );
        file.SetLEUInt( 2 );
        file.SetUChar( 5 ); // one literal palette index
        file.SetUChar( 0 );
        const uint payload = images + 16;
        const uint rawSize = file.GetOutBufLen() - payload;
        uLongf packedSize = compressBound( rawSize );
        std::vector<uint8> packed( packedSize );
        if( compress( packed.data(), &packedSize, file.GetOutBuf() + payload, rawSize ) != Z_OK )
            return false;
        FileManager compressed;
        compressed.SetData( file.GetOutBuf(), payload - 2 );
        compressed.SetLEUShort( 0x32 );
        compressed.SetLEUInt( rawSize );
        compressed.SetData( packed.data(), packedSize );

        for( FileManager* source : { &file, &compressed } )
        {
            source->SwitchToRead();
            SprMngr.spriteFiles.Store( "cache-test.spr", PATH_DATA, std::move( *source ) );
            for( const char* name : { "cache-test.spr", "CACHE-TEST$idle.spr" } )
            {
                std::unique_ptr<AnyFrames> anim( SprMngr.LoadAnimationSpr( name, PATH_DATA, 0 ) );
                if( !anim || anim->CntFrm != 1 || SprMngr.GetPixColor( anim->Ind[0], 0, 0, false ) != 0xff123456 )
                    return false;
            }
        }
        // The same file must be backed by surfaces with independent lifetimes.
        Str::AddNameHash( "cache-test.spr" );
        const uint hash = Str::GetHash( "cache-test.spr" );
        const int previous = SprMngr.SurfType;
        auto* item = ResMngr.GetItemAnim( hash );
        auto* iface = ResMngr.GetIfaceAnim( hash );
        if( !item || !iface || item == iface || item != ResMngr.GetItemAnim( hash ) ||
            iface != ResMngr.GetIfaceAnim( hash ) || previous != SprMngr.SurfType )
            return false;
        const auto* itemSprite = SprMngr.GetSpriteInfo( item->Ind[0] );
        const auto* ifaceSprite = SprMngr.GetSpriteInfo( iface->Ind[0] );
        return itemSprite && ifaceSprite && itemSprite->Surf && ifaceSprite->Surf &&
               itemSprite->Surf->Type == RES_ITEMS && ifaceSprite->Surf->Type == RES_IFACE;
    }

    static bool CheckAnimations()
    {
        using Key = ResourceManager::AnimationKey;
        using Critter = ResourceManager::CritterKey;
        auto& cache = ResMngr.loadedAnims;
        // These first two lookups used to share the same name + direction.
        cache.emplace( Key{ 100, 1, RES_ITEMS }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 101, 0, RES_ITEMS }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 100, 1, RES_SCRIPT }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 100, 0, RES_IFACE }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 100, 0, RES_IFACE_EXT }, std::make_unique<AnyFrames>() );
        auto* item = ResMngr.GetItemAnim( 100, 1 );
        auto* script = ResMngr.GetAnim( 100, 1, RES_SCRIPT );
        if( !item || !script || item == script || item == ResMngr.GetItemAnim( 101 ) ||
            ResMngr.GetIfaceAnim( 100 ) == ResMngr.GetInvAnim( 100 ) )
            return false;
        ResMngr.FreeResources( RES_ITEMS );
        ResMngr.FreeResources( RES_ITEMS );
        if( cache.size() != 3 || script != ResMngr.GetAnim( 100, 1, RES_SCRIPT ) )
            return false;

        ResourceManager::Frames source( SprMngr.CreateAnimation( 2, 150 ) );
        ResourceManager::Frames extra( SprMngr.CreateAnimation( 1, 75 ) );
        source->Ind[0] = 7;
        source->Ind[1] = 9;
        source->NextX[0] = 4;
        source->NextY[0] = -3;
        source->NextX[1] = 5;
        source->NextY[1] = 1;
        extra->Ind[0] = 11;
        extra->NextX[0] = 3;
        auto first = ResourceManager::BuildFrames( *source, nullptr, 1 );
        auto last = ResourceManager::BuildFrames( *source, nullptr, 2 );
        auto copy = ResourceManager::BuildFrames( *source, nullptr, 0 );
        auto merged = ResourceManager::BuildFrames( *source, extra.get(), 0 );
        if( first->CntFrm != 1 || first->Ind[0] != 7 || first->NextY[0] != -3 ||
            last->CntFrm != 1 || last->Ind[0] != 9 || last->NextX[0] != 9 || last->NextY[0] != -2 ||
            copy->CntFrm != 2 || copy->Ind == source->Ind || copy->NextX[1] != 5 ||
            merged->CntFrm != 3 || merged->Ticks != 225 || merged->Ind[2] != 11 ||
            merged->NextX[2] != -6 || merged->NextY[2] != 2 || extra->NextX[0] != 3 )
            return false;
        ResMngr.critterFrames.emplace( Critter{ 1, 2, 3, 0, true }, std::move( source ) );
        ResMngr.critterFrames.emplace( Critter{ 1, 2, 3, 0, false }, std::move( merged ) );
        ResMngr.FreeResources( RES_IFACE );
        if( cache.size() != 2 || ResMngr.critterFrames.size() != 2 || !ResMngr.GetInvAnim( 100 ) )
            return false;
        ResMngr.FreeResources( RES_CRITTERS );
        ResMngr.FreeResources( RES_IFACE_EXT );
        ResMngr.FreeResources( RES_SCRIPT );
        return cache.empty() && ResMngr.critterFrames.empty();
    }

    static bool CheckSpriteCache()
    {
        auto& cache = SprMngr.spriteFiles;
        std::vector<uint8> spriteBytes( 1'000'001, 42 );
        auto store = [&]( const std::string& name, int path, uint length )
        {
            FileManager file;
            if( !file.LoadStream( spriteBytes.data(), length ) )
                return false;
            const auto* original = file.GetBuf();
            auto& saved = cache.Store( name.c_str(), path, std::move( file ) );
            return !file.IsLoaded() && saved.GetBuf() == original;
        };
        if( !store( "small.spr", 1, 1'000'000 ) )
            return false;
        auto* small = cache.Open( "SMALL.SPR", 1 );
        if( !small || small->GetUChar() != 42 || cache.Find( "small.spr", 2 ) ||
            cache.Open( "small.spr", 1 ) != small || small->GetCurPos() != 0 )
            return false;
        for( int i = 0; i < 10; ++i )
            if( !store( std::to_string( i ), 2, 1'000'001 ) )
                return false;
        // A hit does not promote the oldest large file.
        if( !cache.Open( "0", 2 ) || !store( "10", 2, 1'000'001 ) ||
            cache.Find( "0", 2 ) || !cache.Find( "1", 2 ) || cache.large.size() != 10 ||
            cache.Find( "small.spr", 1 ) != small )
            return false;
        if( !store( "other.spr", 1, 32 ) || cache.Find( "small.spr", 1 ) ||
            cache.Open( "", -1 ) || !cache.Find( "other.spr", 1 ) || !cache.Find( "10", 2 ) )
            return false;
        SprMngr.Finish();
        SprMngr.Finish();
        return cache.large.empty() && !cache.small;
    }

    static inline unsigned deleted[16]{};

    static void __stdcall Record( GLuint id )
    {
        ++deleted[id < 16 ? id : 0];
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

    static inline GLuint nextId, failAt;
    static inline GLint bytes;
    static void __stdcall Generate( GLsizei, GLuint* id )
    {
        *id = nextId == failAt ? 0 : nextId;
        ++nextId;
    }
    static void __stdcall Bind( GLenum, GLuint ) {}
    static void __stdcall Upload( GLenum, GLsizeiptr size, const void*, GLenum )
    {
        bytes = failAt == 0 ? 0 : static_cast<GLint>( size );
    }
    static void __stdcall Size( GLenum, GLenum, GLint* result ) { *result = bytes; }

    static bool CheckInitialization()
    {
        __GLEW_ARB_vertex_array_object = GL_TRUE;
        glGenBuffers = Generate;
        glGenVertexArrays = Generate;
        glBindBuffer = Bind;
        glBufferData = Upload;
        glGetBufferParameteriv = Size;
        SprMngr.flushSprCnt = 2;
        SprMngr.vbMain = 2;
        SprMngr.ibMain = 3;
        SprMngr.vaMain = 1;
        // Fail vertex allocation, index creation and VAO creation in turn.
        for( GLuint failure : { 0u, 11u, 12u } )
        {
            nextId = 10;
            failAt = failure;
            if( SprMngr.InitBuffers() || SprMngr.vbMain != 2 || SprMngr.ibMain != 3 ||
                SprMngr.vaMain != 1 || deleted[1] || deleted[2] || deleted[3] )
                return false;
        }
        glDeleteShader = Record;
        {
            ScopedShader vertex, fragment;
            vertex.id = 13;
            fragment.id = 14;
            ScopedProgram program;
            program.id = 15;
            program.reset();
        }
        return deleted[10] == 3 && deleted[11] == 1 && !deleted[12] &&
               deleted[13] == 1 && deleted[14] == 1 && deleted[15] == 1;
    }

    static inline GLuint boundFbo;
    static void __stdcall BindTarget( GLenum, GLuint id ) { boundFbo = id; }

    static bool CheckMeshAndTargets()
    {
        std::memset( deleted, 0, sizeof(deleted) );
        MeshSubset mesh{};
        mesh.Vertices.resize( 3 );
        mesh.Indicies = { 0, 1, 2 };
        for( GLuint failure : { 0u, 11u, 12u } )
        {
            nextId = 10;
            failAt = failure;
            if( GraphicLoader::UploadMesh( mesh ) || mesh.VAO || mesh.VBO || mesh.IBO )
                return false;
        }
        if( deleted[10] != 3 || deleted[11] != 1 || deleted[12] || deleted[0] )
            return false;

        // Keep one completed mesh while the next upload fails. Destroy the
        // partially populated hierarchy through the model loader's deleter.
        __GLEW_ARB_vertex_array_object = GL_FALSE;
        nextId = 10;
        failAt = 13;
        {
            std::unique_ptr<Frame, decltype(&GraphicLoader::Free)> root( new Frame(), GraphicLoader::Free );
            root->Children.resize( 2 );
            root->Children[0] = new Frame();
            auto& meshes = root->Children[0]->Mesh;
            meshes.assign( 2, mesh );
            if( !GraphicLoader::UploadMesh( meshes[0] ) || GraphicLoader::UploadMesh( meshes[1] ) ||
                deleted[10] != 3 || deleted[11] != 1 || deleted[12] != 1 )
                return false;
        }
        if( deleted[10] != 4 || deleted[11] != 2 || deleted[12] != 1 || deleted[0] )
            return false;
        __GLEW_ARB_vertex_array_object = GL_TRUE;
        std::memset( deleted, 0, sizeof(deleted) );
        glGenFramebuffers = glGenFramebuffersEXT = Generate;
        glGenRenderbuffers = glGenRenderbuffersEXT = Generate;
        glBindFramebuffer = glBindFramebufferEXT = BindTarget;
        glDeleteFramebuffersEXT = glDeleteRenderbuffersEXT = RecordMany;
        RenderTarget prior{};
        prior.FBO = 4;
        for( unsigned pass = 1; pass <= 2; ++pass )
        {
            __GLEW_ARB_framebuffer_object = pass == 1;
            __GLEW_EXT_framebuffer_object = pass == 2;
            nextId = 12;
            failAt = 13;
            boundFbo = 0;
            RenderTarget target{};
            SprMngr.rtStack.push_back( &prior );
            const bool created = SprMngr.CreateRenderTarget( target, true, false, 16, 16 );
            SprMngr.rtStack.pop_back();
            if( created || target.FBO || target.TargetTexture || target.DepthStencilBuffer ||
                boundFbo != prior.FBO || deleted[12] != pass || deleted[13] || deleted[0] )
                return false;
            target.FBO = 14;
            target.DepthStencilBuffer = 15;
            SprMngr.DeleteRenderTarget( target );
            SprMngr.DeleteRenderTarget( target );
            if( deleted[14] != pass || deleted[15] != pass )
                return false;
        }
        __GLEW_ARB_framebuffer_object = GL_TRUE;
        __GLEW_EXT_framebuffer_object = GL_FALSE;
        return true;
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
        if( !CheckSpriteCache() || !CheckAnimations() || !CheckInitialization() || !CheckMeshAndTargets() )
            return false;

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
            ResMngr.loadedAnims.emplace( ResourceManager::AnimationKey{ 1, 0, RES_ITEMS }, std::make_unique<AnyFrames>() );
            ResMngr.critterFrames.emplace( ResourceManager::CritterKey{ 2, 1, 1, 0, true }, std::make_unique<AnyFrames>() );
            ResMngr.splash = std::make_unique<AnyFrames>();
            SprMngr.sprData.resize( 2 );
            auto* sprite = new SpriteInfo();
            SprMngr.sprData[1] = sprite;
            sprite->Surf = new Surface();
            sprite->Anim3d = new Animation3d();
            sprite->Anim3d->SetSprId( 1 );
            ResMngr.critter3d.emplace_back( sprite->Anim3d );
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
            if( target.TargetTexture || !GraphicLoader::loadedTextures.empty() ||
                SprMngr.sprData[1] || !ResMngr.critter3d.empty() )
                return false;
            if( deleted[0] || Effect::Generic || Effect::GenericDefault || !ResMngr.critterFrames.empty() || ResMngr.splash )
                return false;
            for( unsigned i = 1; i < 10; ++i )
                if( deleted[i] != pass )
                    return false;
        }
        return true;
    }
};

#include "Core.h"

#include "CritterType.h"
#include <algorithm>
#include "DataFile.h"
#include "FileManager.h"
#include "GameOptions.h"
#include "Log.h"
#include "Random.h"
#include "ResourceManager.h"
#include "Script.h"

using namespace std;

ResourceManager ResMngr;

namespace
{
    constexpr uint FirstFrame = 0x01;
    constexpr uint LastFrame = 0x02;

    struct SurfaceTypeScope
    {
        int previous;
        explicit SurfaceTypeScope( int type ) : previous( SprMngr.SurfType ) { SprMngr.SurfType = type; }
        ~SurfaceTypeScope() { SprMngr.SurfType = previous; }
    };
}

void ResourceManager::Refresh()
{
    // Folders, unpacked data
    static bool folders_done = false;
    if( !folders_done )
    {
        // All names
        StrVec file_names;
        FileManager::GetFolderFileNames( FileManager::GetPath( PATH_DATA ), true, NULL, file_names );
        for( auto it = file_names.begin(), end = file_names.end(); it != end; ++it )
            Str::AddNameHash( (*it).c_str() );

        // Splashes
        StrVec splashes;
        FileManager::GetFolderFileNames( FileManager::GetPath( PATH_ART_SPLASH ), true, "rix", splashes );
        FileManager::GetFolderFileNames( FileManager::GetPath( PATH_ART_SPLASH ), true, "png", splashes );
        FileManager::GetFolderFileNames( FileManager::GetPath( PATH_ART_SPLASH ), true, "jpg", splashes );
        for( auto it = splashes.begin(), end = splashes.end(); it != end; ++it )
            if( std::find( splashNames.begin(), splashNames.end(), *it ) == splashNames.end() )
                splashNames.push_back( *it );

        // Sound names
        StrVec sounds;
        FileManager::GetFolderFileNames( FileManager::GetPath( PATH_SND_SFX ), true, "wav", sounds );
        FileManager::GetFolderFileNames( FileManager::GetPath( PATH_SND_SFX ), true, "acm", sounds );
        FileManager::GetFolderFileNames( FileManager::GetPath( PATH_SND_SFX ), true, "ogg", sounds );
        char fname[MAX_FOPATH];
        char name[MAX_FOPATH];
        for( auto it = sounds.begin(), end = sounds.end(); it != end; ++it )
        {
            FileManager::ExtractFileName( (*it).c_str(), fname );
            Str::Copy( name, fname );
            Str::Upper( name );
            char* ext = (char*)FileManager::GetExtension( name );
            if( !ext )
                continue;
            *(--ext) = 0;
            if( name[0] )
                soundNames.insert( PAIR( string( name ), string( fname ) ) );
        }

        folders_done = true;
    }

    // Dat files, packed data
    DataFileVec& pfiles = FileManager::GetDataFiles();
    for( auto it = pfiles.begin(), end = pfiles.end(); it != end; ++it )
    {
        DataFile* pfile = *it;
        if( std::find( processedDats.begin(), processedDats.end(), pfile ) == processedDats.end() )
        {
            // All names
            StrVec file_names;
            pfile->GetFileNames( FileManager::GetPath( PATH_DATA ), true, NULL, file_names );
            for( auto entryIt = file_names.begin(), entryEnd = file_names.end(); entryIt != entryEnd; ++entryIt )
                Str::AddNameHash( (*entryIt).c_str() );

            // Splashes
            StrVec splashes;
            pfile->GetFileNames( FileManager::GetPath( PATH_ART_SPLASH ), true, "rix", splashes );
            pfile->GetFileNames( FileManager::GetPath( PATH_ART_SPLASH ), true, "png", splashes );
            pfile->GetFileNames( FileManager::GetPath( PATH_ART_SPLASH ), true, "jpg", splashes );
            for( auto entryIt = splashes.begin(), entryEnd = splashes.end(); entryIt != entryEnd; ++entryIt )
                if( std::find( splashNames.begin(), splashNames.end(), *entryIt ) == splashNames.end() )
                    splashNames.push_back( *entryIt );

            // Sound names
            StrVec sounds;
            pfile->GetFileNames( FileManager::GetPath( PATH_SND_SFX ), true, "wav", sounds );
            pfile->GetFileNames( FileManager::GetPath( PATH_SND_SFX ), true, "acm", sounds );
            pfile->GetFileNames( FileManager::GetPath( PATH_SND_SFX ), true, "ogg", sounds );
            char fname[MAX_FOPATH];
            char name[MAX_FOPATH];
            for( auto entryIt = sounds.begin(), entryEnd = sounds.end(); entryIt != entryEnd; ++entryIt )
            {
                FileManager::ExtractFileName( (*entryIt).c_str(), fname );
                Str::Copy( name, fname );
                Str::Upper( name );
                char* ext = (char*)FileManager::GetExtension( name );
                if( !ext )
                    continue;
                *(--ext) = 0;
                if( name[0] )
                    soundNames.insert( PAIR( string( name ), string( fname ) ) );
            }

            processedDats.push_back( pfile );
        }
    }
}

void ResourceManager::Finish()
{
    WriteLog( "Resource manager finish...\n" );
    loadedAnims.clear();
    critterFrames.clear();
    critter3d.clear();
    processedDats.clear();
    namesHash.clear();
    splash.reset();
    splashNames.clear();
    soundNames.clear();
    WriteLog( "Resource manager finish complete.\n" );
}

void ResourceManager::FreeResources( int type )
{
    if( type != RES_IFACE && type != RES_IFACE_EXT && type != RES_ITEMS &&
        type != RES_SCRIPT && type != RES_CRITTERS )
        return;

    std::erase_if( loadedAnims, [type]( const auto& entry ) { return entry.first.resource == type; } );
    if( type == RES_CRITTERS )
        critterFrames.clear();
    SprMngr.FreeSurfaces( type );
    if( type == RES_CRITTERS )
        SprMngr.ClearSpriteContours();
}

AnyFrames* ResourceManager::GetAnim( uint name_hash, int dir, int res_type )
{
    const AnimationKey key{ name_hash, dir, res_type };
    auto it = loadedAnims.find( key );
    if( it != loadedAnims.end() )
        return it->second.get();

    const char* fname = Str::GetName( name_hash );
    if( !fname )
        return nullptr;

    SurfaceTypeScope surface( res_type );
    Frames anim( SprMngr.LoadAnimation( fname, PATH_DATA, ANIM_DIR( dir ) | ANIM_FRM_ANIM_PIX ) );
    return loadedAnims.try_emplace( key, std::move( anim ) ).first->second.get();
}

AnyFrames* ResourceManager::GetCrit2dAnim( uint crtype, uint anim1, uint anim2, int dir )
{
    // Check for 3d
    uint anim_type = CritType::GetAnimType( crtype );
    if( anim_type == ANIM_TYPE_3D )
        return NULL;

    // Process dir
    dir = CLAMP( dir, 0, DIRS_COUNT - 1 );
    if( !CritType::IsCanRotate( crtype ) )
        dir = 0;

    // Make animation id
    const CritterKey id{ crtype, anim1, anim2, dir, false };

    // Check already loaded
    auto it = critterFrames.find( id );
    if( it != critterFrames.end() )
        return it->second.get();

    // Process loading
    uint       crtype_base = crtype, anim1_base = anim1, anim2_base = anim2;
    Frames anim;
    while( true )
    {
        // Load
        if( anim_type == ANIM_TYPE_FALLOUT )
        {
            // Hardcoded
            anim = LoadFalloutAnim( crtype, anim1, anim2, dir );
        }
        else
        {
            // Script specific
            uint pass_base = 0;
            #ifdef FOCLASSIC_CLIENT
            while( Script::PrepareContext( ClientFunctions.CritterAnimation, _FUNC_, "Anim" ) )
            #else // FOCLASSIC_MAPPER
            while( Script::PrepareContext( MapperFunctions.CritterAnimation, _FUNC_, "Anim" ) )
            #endif
            {
                uint pass = pass_base;
                uint flags = 0;
                int ox = 0, oy = 0;
                Script::SetArgUInt( anim_type );
                Script::SetArgUInt( crtype );
                Script::SetArgUInt( anim1 );
                Script::SetArgUInt( anim2 );
                Script::SetArgAddress( &pass );
                Script::SetArgAddress( &flags );
                Script::SetArgAddress( &ox );
                Script::SetArgAddress( &oy );
                if( Script::RunPrepared() )
                {
                    ScriptString* str = (ScriptString*)Script::GetReturnedObject();
                    if( str && str->length() )
                    {
                        SurfaceTypeScope surface( RES_CRITTERS );
                        anim.reset( SprMngr.LoadAnimation( str->c_str(), PATH_DATA, ANIM_DIR( dir ) ) );
                        if( !anim )
                            anim.reset( SprMngr.LoadAnimation( str->c_str(), PATH_DATA, ANIM_DIR( 0 ) ) );
                        if( anim && (flags & (FirstFrame | LastFrame)) )
                            anim = BuildFrames( *anim, nullptr, (flags & FirstFrame) ? FirstFrame : LastFrame );
                    }

                    // If pass changed and animation not loaded than try again
                    if( !anim && pass != pass_base )
                    {
                        pass_base = pass;
                        continue;
                    }

                    // Done
                    break;
                }
            }
        }

        // Find substitute animation
        #ifdef FOCLASSIC_CLIENT
        if( !anim && Script::PrepareContext( ClientFunctions.CritterAnimationSubstitute, _FUNC_, "Anim" ) )
        #else // FOCLASSIC_MAPPER
        if( !anim && Script::PrepareContext( MapperFunctions.CritterAnimationSubstitute, _FUNC_, "Anim" ) )
        #endif
        {
            uint crtype_ = crtype, anim1_ = anim1, anim2_ = anim2;
            Script::SetArgUInt( anim_type );
            Script::SetArgUInt( crtype_base );
            Script::SetArgUInt( anim1_base );
            Script::SetArgUInt( anim2_base );
            Script::SetArgAddress( &crtype );
            Script::SetArgAddress( &anim1 );
            Script::SetArgAddress( &anim2 );
            if( Script::RunPrepared() && Script::GetReturnedBool() &&
                (crtype_ != crtype || anim1 != anim1_ || anim2 != anim2_) )
                continue;
        }

        // Exit from loop
        break;
    }

    // Store resulted animation indices
    if( anim )
    {
        anim->Anim1 = anim1;
        anim->Anim2 = anim2;
    }

    // Store
    return critterFrames.try_emplace( id, std::move( anim ) ).first->second.get();
}

ResourceManager::Frames ResourceManager::LoadFalloutAnim( uint crtype, uint anim1, uint anim2, int dir )
{
    // Convert from common to fallout specific
    #ifdef FOCLASSIC_CLIENT
    if( Script::PrepareContext( ClientFunctions.CritterAnimationFallout, _FUNC_, "Anim" ) )
    #else // FOCLASSIC_MAPPER
    if( Script::PrepareContext( MapperFunctions.CritterAnimationFallout, _FUNC_, "Anim" ) )
    #endif
    {
        uint anim1ex = 0, anim2ex = 0, flags = 0;
        Script::SetArgUInt( crtype );
        Script::SetArgAddress( &anim1 );
        Script::SetArgAddress( &anim2 );
        Script::SetArgAddress( &anim1ex );
        Script::SetArgAddress( &anim2ex );
        Script::SetArgAddress( &flags );
        if( Script::RunPrepared() && Script::GetReturnedBool() )
        {
            // Load
            AnyFrames* anim = LoadFalloutAnimSpr( crtype, anim1, anim2, dir );
            if( !anim )
                return nullptr;

            AnyFrames* extra = nullptr;
            if( anim1ex && anim2ex )
            {
                extra = LoadFalloutAnimSpr( crtype, anim1ex, anim2ex, dir );
                if( !extra )
                    return nullptr;
            }
            return BuildFrames( *anim, extra, flags );
        }
    }
    return nullptr;
}

// Source sequences remain in the cache. The result owns its frame indices
// and offsets, but references the same sprites on the renderer's surfaces.
ResourceManager::Frames ResourceManager::BuildFrames( const AnyFrames& source, const AnyFrames* extra, uint flags )
{
    if( !source.CntFrm || (extra && !extra->CntFrm) )
        return nullptr;
    const bool single = !extra && (flags & (FirstFrame | LastFrame));
    auto result = std::make_unique<AnyFrames>();
    result->CntFrm = single ? 1 : source.CntFrm + (extra ? extra->CntFrm : 0);
    result->Ticks = source.Ticks + (extra ? extra->Ticks : 0);
    result->Ind = new uint[result->CntFrm];
    result->NextX = new short[result->CntFrm];
    result->NextY = new short[result->CntFrm];

    auto copy = [&]( const AnyFrames& from, uint begin, uint count, uint dest )
    {
        std::copy_n( from.Ind + begin, count, result->Ind + dest );
        std::copy_n( from.NextX + begin, count, result->NextX + dest );
        std::copy_n( from.NextY + begin, count, result->NextY + dest );
    };
    if( single )
    {
        copy( source, flags & FirstFrame ? 0 : source.CntFrm - 1, 1, 0 );
        if( flags & LastFrame )
        {
            for( uint i = 0; i + 1 < source.CntFrm; ++i )
            {
                result->NextX[0] += source.NextX[i];
                result->NextY[0] += source.NextY[i];
            }
        }
    }
    else
    {
        copy( source, 0, source.CntFrm, 0 );
        if( extra )
        {
            copy( *extra, 0, extra->CntFrm, source.CntFrm );
            for( uint i = 0; i < source.CntFrm; ++i )
            {
                result->NextX[source.CntFrm] -= source.NextX[i];
                result->NextY[source.CntFrm] -= source.NextY[i];
            }
        }
    }
    return result;
}

AnyFrames* ResourceManager::LoadFalloutAnimSpr( uint crtype, uint anim1, uint anim2, int dir )
{
    const CritterKey key{ crtype, anim1, anim2, dir, true };
    auto it = critterFrames.find( key );
    if( it != critterFrames.end() )
        return it->second.get();

    // Load file
    static char frm_ind[] = "_ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    char spr_name[MAX_FOPATH];
    Frames pending;
    {
        SurfaceTypeScope surface( RES_CRITTERS );
        const char* name = CritType::GetName( crtype );
        Str::Format( spr_name, "%s%c%c.fofrm", name, frm_ind[anim1], frm_ind[anim2] );
        pending.reset( SprMngr.LoadAnimation( spr_name, PATH_ART_CRITTERS, ANIM_DIR( dir ) ) );
        if( !pending )
        {
            Str::Format( spr_name, "%s%c%c.frm", name, frm_ind[anim1], frm_ind[anim2] );
            pending.reset( SprMngr.LoadAnimation( spr_name, PATH_ART_CRITTERS, ANIM_DIR( dir ) ) );
        }
        if( !pending )
        {
            Str::Format( spr_name, "%s%c%c.fr%u", name, frm_ind[anim1], frm_ind[anim2], dir );
            pending.reset( SprMngr.LoadAnimation( spr_name, PATH_ART_CRITTERS, ANIM_DIR( 0 ) ) );
        }
    }

    // Publish before resolving offsets: those lookups can request this sequence again.
    auto [entry, inserted] = critterFrames.try_emplace( key, std::move( pending ) );
    auto* frames = entry->second.get();
    if( !inserted || !frames )
        return frames;

// ////////////////////////////////////////////////////////////////////////
    #define LOADSPR_ADDOFFS( a1, a2 )                                        \
        do {                                                                 \
            AnyFrames* stay_frm = LoadFalloutAnimSpr( crtype, a1, a2, dir ); \
            if( !stay_frm )                                                  \
                break;                                                       \
            AnyFrames* frm = frames;                                         \
            SpriteInfo* stay_si = SprMngr.GetSpriteInfo( stay_frm->Ind[0] ); \
            if( !stay_si )                                                   \
                break;                                                       \
            for( uint i = 0; i < frm->CntFrm; i++ )                          \
            {                                                                \
                SpriteInfo* si = SprMngr.GetSpriteInfo( frm->Ind[i] );       \
                if( !si )                                                    \
                    continue;                                                \
                si->OffsX += stay_si->OffsX;                                 \
                si->OffsY += stay_si->OffsY;                                 \
            }                                                                \
        } while( 0 )
    #define LOADSPR_ADDOFFS_NEXT( a1, a2 )                                   \
        do {                                                                 \
            AnyFrames* stay_frm = LoadFalloutAnimSpr( crtype, a1, a2, dir ); \
            if( !stay_frm )                                                  \
                break;                                                       \
            AnyFrames* frm = frames;                                         \
            SpriteInfo* stay_si = SprMngr.GetSpriteInfo( stay_frm->Ind[0] ); \
            if( !stay_si )                                                   \
                break;                                                       \
            short ox = 0;                                                    \
            short oy = 0;                                                    \
            for( uint i = 0; i < stay_frm->CntFrm; i++ )                     \
            {                                                                \
                ox += stay_frm->NextX[i];                                    \
                oy += stay_frm->NextY[i];                                    \
            }                                                                \
            for( uint i = 0; i < frm->CntFrm; i++ )                          \
            {                                                                \
                SpriteInfo* si = SprMngr.GetSpriteInfo( frm->Ind[i] );       \
                if( !si )                                                    \
                    continue;                                                \
                si->OffsX = PrepPoint::Pixel( static_cast<int64>( si->OffsX ) + ox );                                             \
                si->OffsY = PrepPoint::Pixel( static_cast<int64>( si->OffsY ) + oy );                                             \
            }                                                                \
        } while( 0 )
// ////////////////////////////////////////////////////////////////////////
    // Fallout animations
    #define ANIM1_FALLOUT_UNARMED               (1)
    #define ANIM1_FALLOUT_DEAD                  (2)
    #define ANIM1_FALLOUT_KNOCKOUT              (3)
    #define ANIM1_FALLOUT_KNIFE                 (4)
    #define ANIM1_FALLOUT_CLUB                  (5)
    #define ANIM1_FALLOUT_HAMMER                (6)
    #define ANIM1_FALLOUT_SPEAR                 (7)
    #define ANIM1_FALLOUT_PISTOL                (8)
    #define ANIM1_FALLOUT_UZI                   (9)
    #define ANIM1_FALLOUT_SHOOTGUN              (10)
    #define ANIM1_FALLOUT_RIFLE                 (11)
    #define ANIM1_FALLOUT_MINIGUN               (12)
    #define ANIM1_FALLOUT_ROCKET_LAUNCHER       (13)
    #define ANIM1_FALLOUT_AIM                   (14)
    #define ANIM2_FALLOUT_STAY                  (1)
    #define ANIM2_FALLOUT_WALK                  (2)
    #define ANIM2_FALLOUT_SHOW                  (3)
    #define ANIM2_FALLOUT_HIDE                  (4)
    #define ANIM2_FALLOUT_DODGE_WEAPON          (5)
    #define ANIM2_FALLOUT_THRUST                (6)
    #define ANIM2_FALLOUT_SWING                 (7)
    #define ANIM2_FALLOUT_PREPARE_WEAPON        (8)
    #define ANIM2_FALLOUT_TURNOFF_WEAPON        (9)
    #define ANIM2_FALLOUT_SHOOT                 (10)
    #define ANIM2_FALLOUT_BURST                 (11)
    #define ANIM2_FALLOUT_FLAME                 (12)
    #define ANIM2_FALLOUT_THROW_WEAPON          (13)
    #define ANIM2_FALLOUT_DAMAGE_FRONT          (15)
    #define ANIM2_FALLOUT_DAMAGE_BACK           (16)
    #define ANIM2_FALLOUT_KNOCK_FRONT           (1)    // Only with ANIM1_FALLOUT_DEAD
    #define ANIM2_FALLOUT_KNOCK_BACK            (2)
    #define ANIM2_FALLOUT_STANDUP_BACK          (8)    // Only with ANIM1_FALLOUT_KNOCKOUT
    #define ANIM2_FALLOUT_STANDUP_FRONT         (10)
    #define ANIM2_FALLOUT_PICKUP                (11)   // Only with ANIM1_FALLOUT_UNARMED
    #define ANIM2_FALLOUT_USE                   (12)
    #define ANIM2_FALLOUT_DODGE_EMPTY           (14)
    #define ANIM2_FALLOUT_PUNCH                 (17)
    #define ANIM2_FALLOUT_KICK                  (18)
    #define ANIM2_FALLOUT_THROW_EMPTY           (19)
    #define ANIM2_FALLOUT_RUN                   (20)
    #define ANIM2_FALLOUT_DEAD_FRONT            (1)   // Only with ANIM1_FALLOUT_DEAD
    #define ANIM2_FALLOUT_DEAD_BACK             (2)
    #define ANIM2_FALLOUT_DEAD_BLOODY_SINGLE    (4)
    #define ANIM2_FALLOUT_DEAD_BURN             (5)
    #define ANIM2_FALLOUT_DEAD_BLOODY_BURST     (6)
    #define ANIM2_FALLOUT_DEAD_BURST            (7)
    #define ANIM2_FALLOUT_DEAD_PULSE            (8)
    #define ANIM2_FALLOUT_DEAD_LASER            (9)
    #define ANIM2_FALLOUT_DEAD_BURN2            (10)
    #define ANIM2_FALLOUT_DEAD_PULSE_DUST       (11)
    #define ANIM2_FALLOUT_DEAD_EXPLODE          (12)
    #define ANIM2_FALLOUT_DEAD_FUSED            (13)
    #define ANIM2_FALLOUT_DEAD_BURN_RUN         (14)
    #define ANIM2_FALLOUT_DEAD_FRONT2           (15)
    #define ANIM2_FALLOUT_DEAD_BACK2            (16)
// ////////////////////////////////////////////////////////////////////////

    if( anim1 == ANIM1_FALLOUT_AIM )
        return frames;                              // Aim, 'N'

    // Empty offsets
    if( anim1 == ANIM1_FALLOUT_UNARMED )
    {
        if( anim2 == ANIM2_FALLOUT_STAY || anim2 == ANIM2_FALLOUT_WALK || anim2 == ANIM2_FALLOUT_RUN )
            return frames;
        LOADSPR_ADDOFFS( ANIM1_FALLOUT_UNARMED, ANIM2_FALLOUT_STAY );
    }

    // Weapon offsets
    if( anim1 >= ANIM1_FALLOUT_KNIFE && anim1 <= ANIM1_FALLOUT_ROCKET_LAUNCHER )
    {
        if( anim2 == ANIM2_FALLOUT_SHOW )
            LOADSPR_ADDOFFS( ANIM1_FALLOUT_UNARMED, ANIM2_FALLOUT_STAY );
        else if( anim2 == ANIM2_FALLOUT_WALK )
            return frames;
        else if( anim2 == ANIM2_FALLOUT_STAY )
        {
            LOADSPR_ADDOFFS( ANIM1_FALLOUT_UNARMED, ANIM2_FALLOUT_STAY );
            LOADSPR_ADDOFFS_NEXT( anim1, ANIM2_FALLOUT_SHOW );
        }
        else if( anim2 == ANIM2_FALLOUT_SHOOT || anim2 == ANIM2_FALLOUT_BURST || anim2 == ANIM2_FALLOUT_FLAME )
        {
            LOADSPR_ADDOFFS( anim1, ANIM2_FALLOUT_PREPARE_WEAPON );
            LOADSPR_ADDOFFS_NEXT( anim1, ANIM2_FALLOUT_PREPARE_WEAPON );
        }
        else if( anim2 == ANIM2_FALLOUT_TURNOFF_WEAPON )
        {
            if( anim1 == ANIM1_FALLOUT_MINIGUN )
            {
                LOADSPR_ADDOFFS( anim1, ANIM2_FALLOUT_BURST );
                LOADSPR_ADDOFFS_NEXT( anim1, ANIM2_FALLOUT_BURST );
            }
            else
            {
                LOADSPR_ADDOFFS( anim1, ANIM2_FALLOUT_SHOOT );
                LOADSPR_ADDOFFS_NEXT( anim1, ANIM2_FALLOUT_SHOOT );
            }
        }
        else
            LOADSPR_ADDOFFS( anim1, ANIM2_FALLOUT_STAY );
    }

    // Dead & Ko offsets
    if( anim1 == ANIM1_FALLOUT_DEAD )
    {
        if( anim2 == ANIM2_FALLOUT_DEAD_FRONT2 )
        {
            LOADSPR_ADDOFFS( ANIM1_FALLOUT_DEAD, ANIM2_FALLOUT_DEAD_FRONT );
            LOADSPR_ADDOFFS_NEXT( ANIM1_FALLOUT_DEAD, ANIM2_FALLOUT_DEAD_FRONT );
        }
        else if( anim2 == ANIM2_FALLOUT_DEAD_BACK2 )
        {
            LOADSPR_ADDOFFS( ANIM1_FALLOUT_DEAD, ANIM2_FALLOUT_DEAD_BACK );
            LOADSPR_ADDOFFS_NEXT( ANIM1_FALLOUT_DEAD, ANIM2_FALLOUT_DEAD_BACK );
        }
        else
        {
            LOADSPR_ADDOFFS( ANIM1_FALLOUT_UNARMED, ANIM2_FALLOUT_STAY );
        }
    }

    // Ko rise offsets
    if( anim1 == ANIM1_FALLOUT_KNOCKOUT )
    {
        uint8 anim2_ = ANIM2_FALLOUT_KNOCK_FRONT;
        if( anim2 == ANIM2_FALLOUT_STANDUP_BACK )
            anim2_ = ANIM2_FALLOUT_KNOCK_BACK;
        LOADSPR_ADDOFFS( ANIM1_FALLOUT_DEAD, anim2_ );
        LOADSPR_ADDOFFS_NEXT( ANIM1_FALLOUT_DEAD, anim2_ );
    }

    return frames;
}

Animation3d* ResourceManager::GetCrit3dAnim( uint crtype, uint anim1, uint anim2, int dir, int* layers3d /* = NULL */ )
{
    if( CritType::GetAnimType( crtype ) != ANIM_TYPE_3D )
        return NULL;

    if( !CritType::IsCanRotate( crtype ) )
        dir = 0;

    if( crtype < critter3d.size() && critter3d[crtype] )
    {
        critter3d[crtype]->SetAnimation( anim1, anim2, layers3d, ANIMATION_STAY | ANIMATION_NO_SMOOTH );
        critter3d[crtype]->SetDir( dir );
        return critter3d[crtype].get();
    }

    char name[MAX_FOPATH];
    Str::Format( name, "%s.fo3d", CritType::GetName( crtype ) );
    Critter3d anim3d( SprMngr.LoadPure3dAnimation( name, PATH_ART_CRITTERS ) );
    if( !anim3d )
        return NULL;

    if( crtype >= critter3d.size() )
        critter3d.resize( crtype + 1 );

    anim3d->SetAnimation( anim1, anim2, layers3d, ANIMATION_STAY | ANIMATION_NO_SMOOTH );
    anim3d->SetDir( dir );
    critter3d[crtype] = std::move( anim3d );
    return critter3d[crtype].get();
}

uint ResourceManager::GetCritSprId( uint crtype, uint anim1, uint anim2, int dir, int* layers3d /* = NULL */ )
{
    uint spr_id = 0;
    if( CritType::GetAnimType( crtype ) != ANIM_TYPE_3D )
    {
        AnyFrames* anim = GetCrit2dAnim( crtype, anim1, anim2, dir );
        spr_id = (anim ? anim->GetSprId( 0 ) : 0);
    }
    else
    {
        Animation3d* anim = GetCrit3dAnim( crtype, anim1, anim2, dir, layers3d );
        spr_id = (anim ? anim->GetSprId() : 0);
    }
    return spr_id;
}

AnyFrames* ResourceManager::GetRandomSplash()
{
    if( splashNames.empty() )
        return 0;
    int rnd = Random( 0, (int)splashNames.size() - 1 );
    SurfaceTypeScope surface( RES_SPLASH );
    splash.reset( SprMngr.ReloadAnimation( splash.release(), splashNames[rnd].c_str(), PATH_DATA ) );
    return splash.get();
}

#ifndef __RESOURCE_MANAGER__
#define __RESOURCE_MANAGER__

#include <compare>
#include <map>
#include <memory>
#include <vector>
#include "Defines.h"
#include "SpriteManager.h"
#include "FileManager.h"

#define RES_NONE                            (0)
#define RES_IFACE                           (1)
#define RES_CRITTERS                        (2)
#define RES_ITEMS                           (3)
#define RES_SCRIPT                          (4)
#define RES_SPLASH                          (5)
#define RES_GLOBAL_MAP                      (6)
#define RES_IFACE_EXT                       (7)

class SpriteManager;
struct SpriteInfo;
struct AnyFrames;

class ResourceManager
{
    friend struct GraphicsResourcesX64;

    struct AnimationKey
    {
        uint name;
        int direction;
        int resource;
        auto operator<=>( const AnimationKey& ) const = default;
    };
    struct CritterKey
    {
        uint type, anim1, anim2;
        int direction;
        bool falloutSource;
        auto operator<=>( const CritterKey& ) const = default;
    };
    struct Release3d
    {
        void operator()( Animation3d* anim ) const { SprMngr.FreePure3dAnimation( anim ); }
    };
    using Frames = std::unique_ptr<AnyFrames>;
    using Critter3d = std::unique_ptr<Animation3d, Release3d>;

    PtrVec processedDats;
    UIntStrMap namesHash;
    std::map<AnimationKey, Frames> loadedAnims;
    std::map<CritterKey, Frames> critterFrames;
    std::vector<Critter3d> critter3d;
    Frames splash;
    StrVec         splashNames;
    StrMap         soundNames;

    void       AddNamesHash( StrVec& names );
    static Frames BuildFrames( const AnyFrames& source, const AnyFrames* extra, uint flags );
    Frames LoadFalloutAnim( uint crtype, uint anim1, uint anim2, int dir );
    AnyFrames* LoadFalloutAnimSpr( uint crtype, uint anim1, uint anim2, int dir );

public:
    void Refresh();
    void Finish();
    void FreeResources( int type );

    AnyFrames* GetAnim( uint name_hash, int dir, int res_type );
    AnyFrames* GetIfaceAnim( uint name_hash )         { return GetAnim( name_hash, 0, RES_IFACE ); }
    AnyFrames* GetInvAnim( uint name_hash )           { return GetAnim( name_hash, 0, RES_IFACE_EXT ); }
    AnyFrames* GetSkDxAnim( uint name_hash )          { return GetAnim( name_hash, 0, RES_IFACE_EXT ); }
    AnyFrames* GetItemAnim( uint name_hash )          { return GetAnim( name_hash, 0, RES_ITEMS ); }
    AnyFrames* GetItemAnim( uint name_hash, int dir ) { return GetAnim( name_hash, dir, RES_ITEMS ); }

    AnyFrames*   GetCrit2dAnim( uint crtype, uint anim1, uint anim2, int dir );
    Animation3d* GetCrit3dAnim( uint crtype, uint anim1, uint anim2, int dir, int* layers3d = NULL );
    uint         GetCritSprId( uint crtype, uint anim1, uint anim2, int dir, int* layers3d = NULL );

    AnyFrames* GetRandomSplash();

    StrMap& GetSoundNames() { return soundNames; }
};

extern ResourceManager ResMngr;


#define SKILLDEX_PARAM( index )             (index)
#define SKILLDEX_PERKS                      (1000)
#define SKILLDEX_KILLS                      (1001)
#define SKILLDEX_KARMA                      (1002)
#define SKILLDEX_TRAITS                     (1003)
#define SKILLDEX_REPUTATION                 (1004)
#define SKILLDEX_SKILLS                     (1005)
#define SKILLDEX_NEXT_LEVEL                 (1006)
#define SKILLDEX_DRUG_ADDICT                (1007)
#define SKILLDEX_ALCOHOL_ADDICT             (1008)
#define SKILLDEX_REPUTATION_RATIO( val )    (2100 + ( (val) >= GameOpt.ReputationLoved ? 0 : ( (val) >= GameOpt.ReputationLiked ? 1 : ( (val) >= GameOpt.ReputationAccepted ? 2 : ( (val) >= GameOpt.ReputationNeutral ? 3 : ( (val) >= GameOpt.ReputationAntipathy ? 4 : ( (val) >= GameOpt.ReputationHated ? 5 : 6 ) ) ) ) ) ) )

#endif // __RESOURCE_MANAGER__

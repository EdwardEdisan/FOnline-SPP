static void BindProtoItems( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // ProtoItem
    //

    RegisterObjectProperty( engine, "ProtoItem", "const uint16 ProtoId", focOFFSET( ProtoItem, ProtoId ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Type", focOFFSET( ProtoItem, Type ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint PicMap", focOFFSET( ProtoItem, PicMap ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint PicInv", focOFFSET( ProtoItem, PicInv ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Flags", focOFFSET( ProtoItem, Flags ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Stackable", focOFFSET( ProtoItem, Stackable ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Deteriorable", focOFFSET( ProtoItem, Deteriorable ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool GroundLevel", focOFFSET( ProtoItem, GroundLevel ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Corner", focOFFSET( ProtoItem, Corner ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Dir", focOFFSET( ProtoItem, Dir ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 Slot", focOFFSET( ProtoItem, Slot ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weight", focOFFSET( ProtoItem, Weight ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Volume", focOFFSET( ProtoItem, Volume ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Cost", focOFFSET( ProtoItem, Cost ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint StartCount", focOFFSET( ProtoItem, StartCount ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 SoundId", focOFFSET( ProtoItem, SoundId ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 Material", focOFFSET( ProtoItem, Material ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 LightFlags", focOFFSET( ProtoItem, LightFlags ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 LightDistance", focOFFSET( ProtoItem, LightDistance ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int8 LightIntensity", focOFFSET( ProtoItem, LightIntensity ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint LightColor", focOFFSET( ProtoItem, LightColor ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool DisableEgg", focOFFSET( ProtoItem, DisableEgg ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 AnimWaitBase", focOFFSET( ProtoItem, AnimWaitBase ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 AnimWaitRndMin", focOFFSET( ProtoItem, AnimWaitRndMin ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 AnimWaitRndMax", focOFFSET( ProtoItem, AnimWaitRndMax ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 AnimStay_0", focOFFSET( ProtoItem, AnimStay[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 AnimStay_1", focOFFSET( ProtoItem, AnimStay[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 AnimShow_0", focOFFSET( ProtoItem, AnimShow[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 AnimShow_1", focOFFSET( ProtoItem, AnimShow[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 AnimHide_0", focOFFSET( ProtoItem, AnimHide[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 AnimHide_1", focOFFSET( ProtoItem, AnimHide[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int16 OffsetX", focOFFSET( ProtoItem, OffsetX ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int16 OffsetY", focOFFSET( ProtoItem, OffsetY ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 SpriteCut", focOFFSET( ProtoItem, SpriteCut ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int8 DrawOrderOffsetHexY", focOFFSET( ProtoItem, DrawOrderOffsetHexY ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 RadioChannel", focOFFSET( ProtoItem, RadioChannel ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 RadioFlags", focOFFSET( ProtoItem, RadioFlags ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 RadioBroadcastSend", focOFFSET( ProtoItem, RadioBroadcastSend ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 RadioBroadcastRecv", focOFFSET( ProtoItem, RadioBroadcastRecv ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 IndicatorStart", focOFFSET( ProtoItem, IndicatorStart ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 IndicatorMax", focOFFSET( ProtoItem, IndicatorMax ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint HolodiskNum", focOFFSET( ProtoItem, HolodiskNum ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_0", focOFFSET( ProtoItem, StartValue[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_1", focOFFSET( ProtoItem, StartValue[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_2", focOFFSET( ProtoItem, StartValue[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_3", focOFFSET( ProtoItem, StartValue[3] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_4", focOFFSET( ProtoItem, StartValue[4] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_5", focOFFSET( ProtoItem, StartValue[5] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_6", focOFFSET( ProtoItem, StartValue[6] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_7", focOFFSET( ProtoItem, StartValue[7] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_8", focOFFSET( ProtoItem, StartValue[8] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int StartValue_9", focOFFSET( ProtoItem, StartValue[9] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 BlockLines", focOFFSET( ProtoItem, BlockLines ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 ChildPid_0", focOFFSET( ProtoItem, ChildPid[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 ChildPid_1", focOFFSET( ProtoItem, ChildPid[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 ChildPid_2", focOFFSET( ProtoItem, ChildPid[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 ChildPid_3", focOFFSET( ProtoItem, ChildPid[3] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 ChildPid_4", focOFFSET( ProtoItem, ChildPid[4] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 ChildLines_0", focOFFSET( ProtoItem, ChildLines[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 ChildLines_1", focOFFSET( ProtoItem, ChildLines[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 ChildLines_2", focOFFSET( ProtoItem, ChildLines[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 ChildLines_3", focOFFSET( ProtoItem, ChildLines[3] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 ChildLines_4", focOFFSET( ProtoItem, ChildLines[4] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Weapon_IsUnarmed", focOFFSET( ProtoItem, Weapon_IsUnarmed ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_UnarmedTree", focOFFSET( ProtoItem, Weapon_UnarmedTree ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_UnarmedPriority", focOFFSET( ProtoItem, Weapon_UnarmedPriority ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_UnarmedMinAgility", focOFFSET( ProtoItem, Weapon_UnarmedMinAgility ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_UnarmedMinUnarmed", focOFFSET( ProtoItem, Weapon_UnarmedMinUnarmed ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_UnarmedMinLevel", focOFFSET( ProtoItem, Weapon_UnarmedMinLevel ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_Anim1", focOFFSET( ProtoItem, Weapon_Anim1 ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_MaxAmmoCount", focOFFSET( ProtoItem, Weapon_MaxAmmoCount ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_Caliber", focOFFSET( ProtoItem, Weapon_Caliber ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 Weapon_DefaultAmmoPid", focOFFSET( ProtoItem, Weapon_DefaultAmmoPid ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_MinStrength", focOFFSET( ProtoItem, Weapon_MinStrength ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_Perk", focOFFSET( ProtoItem, Weapon_Perk ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_ActiveUses", focOFFSET( ProtoItem, Weapon_ActiveUses ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_Skill_0", focOFFSET( ProtoItem, Weapon_Skill[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_Skill_1", focOFFSET( ProtoItem, Weapon_Skill[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Weapon_Skill_2", focOFFSET( ProtoItem, Weapon_Skill[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_PicUse_0", focOFFSET( ProtoItem, Weapon_PicUse[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_PicUse_1", focOFFSET( ProtoItem, Weapon_PicUse[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_PicUse_2", focOFFSET( ProtoItem, Weapon_PicUse[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_MaxDist_0", focOFFSET( ProtoItem, Weapon_MaxDist[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_MaxDist_1", focOFFSET( ProtoItem, Weapon_MaxDist[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_MaxDist_2", focOFFSET( ProtoItem, Weapon_MaxDist[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_Round_0", focOFFSET( ProtoItem, Weapon_Round[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_Round_1", focOFFSET( ProtoItem, Weapon_Round[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_Round_2", focOFFSET( ProtoItem, Weapon_Round[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_ApCost_0", focOFFSET( ProtoItem, Weapon_ApCost[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_ApCost_1", focOFFSET( ProtoItem, Weapon_ApCost[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Weapon_ApCost_2", focOFFSET( ProtoItem, Weapon_ApCost[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Weapon_Aim_0", focOFFSET( ProtoItem, Weapon_Aim[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Weapon_Aim_1", focOFFSET( ProtoItem, Weapon_Aim[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Weapon_Aim_2", focOFFSET( ProtoItem, Weapon_Aim[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 Weapon_SoundId_0", focOFFSET( ProtoItem, Weapon_SoundId[0] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 Weapon_SoundId_1", focOFFSET( ProtoItem, Weapon_SoundId[1] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint8 Weapon_SoundId_2", focOFFSET( ProtoItem, Weapon_SoundId[2] ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Ammo_Caliber", focOFFSET( ProtoItem, Ammo_Caliber ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Door_NoBlockMove", focOFFSET( ProtoItem, Door_NoBlockMove ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Door_NoBlockShoot", focOFFSET( ProtoItem, Door_NoBlockShoot ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Door_NoBlockLight", focOFFSET( ProtoItem, Door_NoBlockLight ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Container_Volume", focOFFSET( ProtoItem, Container_Volume ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Container_Changeble", focOFFSET( ProtoItem, Container_Changeble ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Container_CannotPickUp", focOFFSET( ProtoItem, Container_CannotPickUp ) );
    RegisterObjectProperty( engine, "ProtoItem", "const bool Container_MagicHandsGrnd", focOFFSET( ProtoItem, Container_MagicHandsGrnd ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint16 Locker_Condition", focOFFSET( ProtoItem, Locker_Condition ) );
    RegisterObjectProperty( engine, "ProtoItem", "const int Grid_Type", focOFFSET( ProtoItem, Grid_Type ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_Speed", focOFFSET( ProtoItem, Car_Speed ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_Passability", focOFFSET( ProtoItem, Car_Passability ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_DeteriorationRate", focOFFSET( ProtoItem, Car_DeteriorationRate ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_CrittersCapacity", focOFFSET( ProtoItem, Car_CrittersCapacity ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_TankVolume", focOFFSET( ProtoItem, Car_TankVolume ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_MaxDeterioration", focOFFSET( ProtoItem, Car_MaxDeterioration ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_FuelConsumption", focOFFSET( ProtoItem, Car_FuelConsumption ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_Entrance", focOFFSET( ProtoItem, Car_Entrance ) );
    RegisterObjectProperty( engine, "ProtoItem", "const uint Car_MovementType", focOFFSET( ProtoItem, Car_MovementType ) );

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectMethod( engine, "ProtoItem", "string@ GetScriptName() const", focFUNCTION( BIND_CLASS ProtoItem_GetScriptName ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

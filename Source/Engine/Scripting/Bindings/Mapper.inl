static void BindMapper( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // MapperMap
    //

    #if defined (BIND_DUMMY) || defined (BIND_MAPPER)
    if( app == APP_TYPE_MAPPER )
    {
        RegisterGlobalFunction( engine, "MapperMap@+ LoadMap(string& fileName, int pathType)", focFUNCTION( BIND_CLASS Global_LoadMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void UnloadMap(MapperMap@+ map)", focFUNCTION( BIND_CLASS Global_UnloadMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SaveMap(MapperMap@+ map, string& fileName, int pathType)", focFUNCTION( BIND_CLASS Global_SaveMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool ShowMap(MapperMap@+ map)", focFUNCTION( BIND_CLASS Global_ShowMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetLoadedMaps(MapperMap@[]@+ maps)", focFUNCTION( BIND_CLASS Global_GetLoadedMaps ), asCALL_CDECL );

        RegisterObjectProperty( engine, "MapperMap", "const uint16 Width", focOFFSET( ProtoMap, Header.MaxHexX ) );
        RegisterObjectProperty( engine, "MapperMap", "const uint16 Height", focOFFSET( ProtoMap, Header.MaxHexY ) );
        RegisterObjectProperty( engine, "MapperMap", "const int WorkHexX", focOFFSET( ProtoMap, Header.WorkHexX ) );
        RegisterObjectProperty( engine, "MapperMap", "const int WorkHexY", focOFFSET( ProtoMap, Header.WorkHexY ) );
        RegisterObjectProperty( engine, "MapperMap", "int Time", focOFFSET( ProtoMap, Header.Time ) );
        RegisterObjectProperty( engine, "MapperMap", "bool NoLogOut", focOFFSET( ProtoMap, Header.NoLogOut ) );

        RegisterObjectMethod( engine, "MapperMap", "MapperObject@+ AddObject(uint16 hexX, uint16 hexY, int mapObjType, uint16 pid)", focFUNCTION( BIND_CLASS MapperMap_AddObject ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "MapperObject@+ GetObject(uint16 hexX, uint16 hexY, int mapObjType, uint16 pid, uint skip) const", focFUNCTION( BIND_CLASS MapperMap_GetObject ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "uint GetObjects(uint16 hexX, uint16 hexY, uint radius, int mapObjType, uint16 pid, MapperObject@[]@+ objects) const", focFUNCTION( BIND_CLASS MapperMap_GetObjects ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void UpdateObjects() const", focFUNCTION( BIND_CLASS MapperMap_UpdateObjects ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void Resize(uint16 width, uint16 height)", focFUNCTION( BIND_CLASS MapperMap_Resize ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "uint GetTilesCount(uint16 hexX, uint16 hexY, bool roof) const", focFUNCTION( BIND_CLASS MapperMap_GetTilesCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void DeleteTile(uint16 hexX, uint16 hexY, bool roof, uint index)", focFUNCTION( BIND_CLASS MapperMap_DeleteTile ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "uint GetTile(uint16 hexX, uint16 hexY, bool roof, uint index) const", focFUNCTION( BIND_CLASS MapperMap_GetTileHash ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void AddTile(uint16 hexX, uint16 hexY, int offsX, int offsY, int layer, bool roof, uint picHash)", focFUNCTION( BIND_CLASS MapperMap_AddTileHash ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "string@ GetTileName(uint16 hexX, uint16 hexY, bool roof, uint index) const", focFUNCTION( BIND_CLASS MapperMap_GetTileName ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void AddTileName(uint16 hexX, uint16 hexY, int offsX, int offsY, int layer, bool roof, string@+ picName)", focFUNCTION( BIND_CLASS MapperMap_AddTileName ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "uint GetDayTime(uint dayPart) const", focFUNCTION( BIND_CLASS MapperMap_GetDayTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void SetDayTime(uint dayPart, uint time)", focFUNCTION( BIND_CLASS MapperMap_SetDayTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void GetDayColor(uint dayPart, uint8& r, uint8& g, uint8& b) const", focFUNCTION( BIND_CLASS MapperMap_GetDayColor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void SetDayColor(uint dayPart, uint8 r, uint8 g, uint8 b)", focFUNCTION( BIND_CLASS MapperMap_SetDayColor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "string@ get_ScriptModule() const", focFUNCTION( BIND_CLASS MapperMap_get_ScriptModule ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void set_ScriptModule(const string& name)", focFUNCTION( BIND_CLASS MapperMap_set_ScriptModule ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "string@ get_ScriptFunc() const", focFUNCTION( BIND_CLASS MapperMap_get_ScriptFunc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperMap", "void set_ScriptFunc(const string& name)", focFUNCTION( BIND_CLASS MapperMap_set_ScriptFunc ), asCALL_CDECL_OBJFIRST );
    }
    #endif

    //
    // MapperObject
    //

    #if defined (BIND_DUMMY) || defined (BIND_MAPPER)
    if( app == APP_TYPE_MAPPER )
    {
        RegisterGlobalFunction( engine, "void DeleteObject(MapperObject@+ obj)", focFUNCTION( BIND_CLASS Global_DeleteObject ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DeleteObjects(MapperObject@[]& objects)", focFUNCTION( BIND_CLASS Global_DeleteObjects ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SelectObject(MapperObject@+ obj, bool set)", focFUNCTION( BIND_CLASS Global_SelectObject ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SelectObjects(MapperObject@[]& objects, bool set)", focFUNCTION( BIND_CLASS Global_SelectObjects ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "MapperObject@+ GetSelectedObject()", focFUNCTION( BIND_CLASS Global_GetSelectedObject ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetSelectedObjects(MapperObject@[]@+ objects)", focFUNCTION( BIND_CLASS Global_GetSelectedObjects ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "MapperObject@+ GetMonitorObject(int x, int y, bool ignoreInterface = false)", focFUNCTION( BIND_CLASS Global_GetMonitorObject ), asCALL_CDECL );

        // Generic
        RegisterObjectProperty( engine, "MapperObject", "const uint8 MapObjType", focOFFSET( MapObject, MapObjType ) );
        RegisterObjectProperty( engine, "MapperObject", "const uint16 ProtoId", focOFFSET( MapObject, ProtoId ) );
        RegisterObjectProperty( engine, "MapperObject", "const uint16 MapX", focOFFSET( MapObject, MapX ) );
        RegisterObjectProperty( engine, "MapperObject", "const uint16 MapY", focOFFSET( MapObject, MapY ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Dir", focOFFSET( MapObject, Dir ) );
        RegisterObjectProperty( engine, "MapperObject", "const uint UID", focOFFSET( MapObject, UID ) );
        RegisterObjectProperty( engine, "MapperObject", "const uint ContainerUID", focOFFSET( MapObject, ContainerUID ) );
        RegisterObjectProperty( engine, "MapperObject", "const uint ParentUID", focOFFSET( MapObject, ParentUID ) );
        RegisterObjectProperty( engine, "MapperObject", "const uint ParentChildIndex", focOFFSET( MapObject, ParentChildIndex ) );
        RegisterObjectProperty( engine, "MapperObject", "uint LightColor", focOFFSET( MapObject, LightColor ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 LightDay", focOFFSET( MapObject, LightDay ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 LightDirOff", focOFFSET( MapObject, LightDirOff ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 LightDistance", focOFFSET( MapObject, LightDistance ) );
        RegisterObjectProperty( engine, "MapperObject", "int8 LightIntensity", focOFFSET( MapObject, LightIntensity ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData0", focOFFSET( MapObject, UserData[0] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData1", focOFFSET( MapObject, UserData[1] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData2", focOFFSET( MapObject, UserData[2] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData3", focOFFSET( MapObject, UserData[3] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData4", focOFFSET( MapObject, UserData[4] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData5", focOFFSET( MapObject, UserData[5] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData6", focOFFSET( MapObject, UserData[6] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData7", focOFFSET( MapObject, UserData[7] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData8", focOFFSET( MapObject, UserData[8] ) );
        RegisterObjectProperty( engine, "MapperObject", "int UserData9", focOFFSET( MapObject, UserData[9] ) );

        // Critter
        RegisterObjectProperty( engine, "MapperObject", "uint8 Critter_Anim1", focOFFSET( MapObject, MCritter.Anim1 ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Critter_Anim2", focOFFSET( MapObject, MCritter.Anim2 ) );
        for( int i = 0; i < 40 /*MAPOBJ_CRITTER_PARAMS*/; i++ )
        {
            char str[256];
            sprintf( str, "int16 Critter_ParamIndex%d", i );
            RegisterObjectProperty( engine, "MapperObject", str, focOFFSET( MapObject, MCritter.ParamIndex[0] ) + sizeof(short) * i );

            sprintf( str, "int Critter_ParamValue%d", i );
            RegisterObjectProperty( engine, "MapperObject", str, focOFFSET( MapObject, MCritter.ParamValue[0] ) + sizeof(int) * i );

        }

        // Item/Critter shared parameters
        RegisterObjectProperty( engine, "MapperObject", "int16 OffsetX", focOFFSET( MapObject, MItem.OffsetX ) );
        RegisterObjectProperty( engine, "MapperObject", "int16 OffsetY", focOFFSET( MapObject, MItem.OffsetY ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 AnimStayBegin", focOFFSET( MapObject, MItem.AnimStayBegin ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 AnimStayEnd", focOFFSET( MapObject, MItem.AnimStayEnd ) );
        RegisterObjectProperty( engine, "MapperObject", "uint16 AnimWait", focOFFSET( MapObject, MItem.AnimWait ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 InfoOffset", focOFFSET( MapObject, MItem.InfoOffset ) );
        RegisterObjectMethod( engine, "MapperObject", "string@ get_PicMap() const", focFUNCTION( BIND_CLASS MapperObject_get_PicMap ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void set_PicMap(const string& name)", focFUNCTION( BIND_CLASS MapperObject_set_PicMap ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "string@ get_PicInv() const", focFUNCTION( BIND_CLASS MapperObject_get_PicInv ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void set_PicInv(const string& name)", focFUNCTION( BIND_CLASS MapperObject_set_PicInv ), asCALL_CDECL_OBJFIRST );

        // Item
        RegisterObjectProperty( engine, "MapperObject", "uint Item_Count", focOFFSET( MapObject, MItem.Count ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Item_BrokenFlags", focOFFSET( MapObject, MItem.BrokenFlags ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Item_BrokenCount", focOFFSET( MapObject, MItem.BrokenCount ) );
        RegisterObjectProperty( engine, "MapperObject", "uint16 Item_Deterioration", focOFFSET( MapObject, MItem.Deterioration ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Item_ItemSlot", focOFFSET( MapObject, MItem.ItemSlot ) );
        RegisterObjectProperty( engine, "MapperObject", "uint16 Item_AmmoPid", focOFFSET( MapObject, MItem.AmmoPid ) );
        RegisterObjectProperty( engine, "MapperObject", "uint Item_AmmoCount", focOFFSET( MapObject, MItem.AmmoCount ) );
        RegisterObjectProperty( engine, "MapperObject", "uint Item_LockerDoorId", focOFFSET( MapObject, MItem.LockerDoorId ) );
        RegisterObjectProperty( engine, "MapperObject", "uint16 Item_LockerCondition", focOFFSET( MapObject, MItem.LockerCondition ) );
        RegisterObjectProperty( engine, "MapperObject", "uint16 Item_LockerComplexity", focOFFSET( MapObject, MItem.LockerComplexity ) );
        RegisterObjectProperty( engine, "MapperObject", "int16 Item_TrapValue", focOFFSET( MapObject, MItem.TrapValue ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val0", focOFFSET( MapObject, MItem.Val[0] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val1", focOFFSET( MapObject, MItem.Val[1] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val2", focOFFSET( MapObject, MItem.Val[2] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val3", focOFFSET( MapObject, MItem.Val[3] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val4", focOFFSET( MapObject, MItem.Val[4] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val5", focOFFSET( MapObject, MItem.Val[5] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val6", focOFFSET( MapObject, MItem.Val[6] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val7", focOFFSET( MapObject, MItem.Val[7] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val8", focOFFSET( MapObject, MItem.Val[8] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Item_Val9", focOFFSET( MapObject, MItem.Val[9] ) );

        // Scenery
        RegisterObjectProperty( engine, "MapperObject", "bool Scenery_CanUse", focOFFSET( MapObject, MScenery.CanUse ) );
        RegisterObjectProperty( engine, "MapperObject", "bool Scenery_CanTalk", focOFFSET( MapObject, MScenery.CanTalk ) );
        RegisterObjectProperty( engine, "MapperObject", "uint Scenery_TriggerNum", focOFFSET( MapObject, MScenery.TriggerNum ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Scenery_ParamsCount", focOFFSET( MapObject, MScenery.ParamsCount ) );
        RegisterObjectProperty( engine, "MapperObject", "int Scenery_Param0", focOFFSET( MapObject, MScenery.Param[0] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Scenery_Param1", focOFFSET( MapObject, MScenery.Param[1] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Scenery_Param2", focOFFSET( MapObject, MScenery.Param[2] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Scenery_Param3", focOFFSET( MapObject, MScenery.Param[3] ) );
        RegisterObjectProperty( engine, "MapperObject", "int Scenery_Param4", focOFFSET( MapObject, MScenery.Param[4] ) );
        RegisterObjectProperty( engine, "MapperObject", "uint16 Scenery_ToMapPid", focOFFSET( MapObject, MScenery.ToMapPid ) );
        RegisterObjectProperty( engine, "MapperObject", "uint Scenery_ToEntire", focOFFSET( MapObject, MScenery.ToEntire ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Scenery_ToDir", focOFFSET( MapObject, MScenery.ToDir ) );
        RegisterObjectProperty( engine, "MapperObject", "uint8 Scenery_SpriteCut", focOFFSET( MapObject, MScenery.SpriteCut ) );

        //

        RegisterObjectMethod( engine, "MapperObject", "void Update() const", focFUNCTION( BIND_CLASS MapperObject_Update ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "MapperObject@+ AddChild(uint16 pid)", focFUNCTION( BIND_CLASS MapperObject_AddChild ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "uint GetChilds(MapperObject@[]@+ objects) const", focFUNCTION( BIND_CLASS MapperObject_GetChilds ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "string@ get_ScriptName() const", focFUNCTION( BIND_CLASS MapperObject_get_ScriptName ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void set_ScriptName(const string& name)", focFUNCTION( BIND_CLASS MapperObject_set_ScriptName ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "string@ get_FuncName() const", focFUNCTION( BIND_CLASS MapperObject_get_FuncName ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void set_FuncName(const string& name)", focFUNCTION( BIND_CLASS MapperObject_set_FuncName ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "uint8 get_Critter_Cond() const", focFUNCTION( BIND_CLASS MapperObject_get_Critter_Cond ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void set_Critter_Cond(uint8 value)", focFUNCTION( BIND_CLASS MapperObject_set_Critter_Cond ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void MoveToHex(uint16 hexX, uint16 hexY)", focFUNCTION( BIND_CLASS MapperObject_MoveToHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void MoveToHexOffset(int x, int y)", focFUNCTION( BIND_CLASS MapperObject_MoveToHexOffset ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "MapperObject", "void MoveToDir(uint8 dir)", focFUNCTION( BIND_CLASS MapperObject_MoveToDir ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

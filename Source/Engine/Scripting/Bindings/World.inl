static void BindWorld( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Location
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "Location@+ GetLocation(uint locId)", focFUNCTION( BIND_CLASS Global_GetLocation ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "Location@+ GetLocationByPid(uint16 locPid, uint skipCount)", focFUNCTION( BIND_CLASS Global_GetLocationByPid ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetLocations(uint16 worldX, uint16 worldY, uint radius, Location@[]@+ locations)", focFUNCTION( BIND_CLASS Global_GetLocations ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetVisibleLocations(uint16 worldX, uint16 worldY, uint radius, Critter@+ visibleBy, Location@[]@+ locations)", focFUNCTION( BIND_CLASS Global_GetVisibleLocations ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetZoneLocationIds(uint16 zoneX, uint16 zoneY, uint zoneRadius, uint[]@+ locationIds)", focFUNCTION( BIND_CLASS Global_GetZoneLocationIds ), asCALL_CDECL );

        RegisterObjectProperty( engine, "Location", "const uint Id", focOFFSET( Location, Data.LocId ) );
        RegisterObjectProperty( engine, "Location", "uint16 WorldX", focOFFSET( Location, Data.WX ) );
        RegisterObjectProperty( engine, "Location", "uint16 WorldY", focOFFSET( Location, Data.WY ) );
        RegisterObjectProperty( engine, "Location", "bool Visible", focOFFSET( Location, Data.Visible ) );
        RegisterObjectProperty( engine, "Location", "bool GeckVisible", focOFFSET( Location, Data.GeckVisible ) );
        RegisterObjectProperty( engine, "Location", "bool AutoGarbage", focOFFSET( Location, Data.AutoGarbage ) );
        RegisterObjectProperty( engine, "Location", "int GeckCount", focOFFSET( Location, GeckCount ) );
        RegisterObjectProperty( engine, "Location", "uint16 Radius", focOFFSET( Location, Data.Radius ) );
        RegisterObjectProperty( engine, "Location", "uint Color", focOFFSET( Location, Data.Color ) );
        RegisterObjectProperty( engine, "Location", "const bool IsNotValid", focOFFSET( Location, IsNotValid ) );

        RegisterGlobalFunction( engine, "uint CreateLocation(uint16 locPid, uint16 worldX, uint16 worldY, Critter@[]@+ critters)", focFUNCTION( BIND_CLASS Global_CreateLocation ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DeleteLocation(uint locId)", focFUNCTION( BIND_CLASS Global_DeleteLocation ), asCALL_CDECL );

        RegisterObjectMethod( engine, "Location", "uint16 GetProtoId() const", focFUNCTION( BIND_CLASS Location_GetProtoId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "bool SetEvent(int eventType, string@+ funcName)", focFUNCTION( BIND_CLASS Location_SetEvent ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "uint GetMapCount() const", focFUNCTION( BIND_CLASS Location_GetMapCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "Map@+ GetMap(uint16 mapPid) const", focFUNCTION( BIND_CLASS Location_GetMap ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "Map@+ GetMapByIndex(uint index) const", focFUNCTION( BIND_CLASS Location_GetMapByIndex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "uint GetMaps(Map@[]@+ maps) const", focFUNCTION( BIND_CLASS Location_GetMaps ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "bool Reload()", focFUNCTION( BIND_CLASS Location_Reload ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "void Update()", focFUNCTION( BIND_CLASS Location_Update ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Location", "void EventFinish(bool deleted)", focFUNCTION( BIND_CLASS Location_EventFinish ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Location", "bool EventEnter(Critter@[]& group, uint8 entrance)", focFUNCTION( BIND_CLASS Location_EventEnter ), asCALL_CDECL_OBJFIRST );
    }
    #endif

    ///
    // Map
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "Map@+ GetMap(uint mapId)", focFUNCTION( BIND_CLASS Global_GetMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "Map@+ GetMapByPid(uint16 mapPid, uint skipCount)", focFUNCTION( BIND_CLASS Global_GetMapByPid ), asCALL_CDECL );

        RegisterObjectProperty( engine, "Map", "const bool IsNotValid", focOFFSET( Map, IsNotValid ) );
        RegisterObjectProperty( engine, "Map", "const uint Id", focOFFSET( Map, Data.MapId ) );
        // RegisterObjectProperty( engine, "Map", "bool CombatRunning", focOFFSET( Map, MapId ) );
        RegisterObjectProperty( engine, "Map", "const uint TurnBasedRound", focOFFSET( Map, TurnBasedRound ) );
        RegisterObjectProperty( engine, "Map", "const uint TurnBasedTurn", focOFFSET( Map, TurnBasedTurn ) );
        RegisterObjectProperty( engine, "Map", "const uint TurnBasedWholeTurn", focOFFSET( Map, TurnBasedWholeTurn ) );

        RegisterObjectMethod( engine, "Map", "uint16 GetProtoId() const", focFUNCTION( BIND_CLASS Map_GetProtoId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Location@+ GetLocation() const", focFUNCTION( BIND_CLASS Map_GetLocation ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool SetScript(string@+ script)", focFUNCTION( BIND_CLASS Map_SetScript ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetScriptId() const", focFUNCTION( BIND_CLASS Map_GetScriptId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool SetEvent(int eventType, string@+ funcName)", focFUNCTION( BIND_CLASS Map_SetEvent ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetLoopTime(uint numLoop, uint ms)", focFUNCTION( BIND_CLASS Map_SetLoopTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint8 GetRain() const", focFUNCTION( BIND_CLASS Map_GetRain ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetRain(uint8 capacity)", focFUNCTION( BIND_CLASS Map_SetRain ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "int GetTime() const", focFUNCTION( BIND_CLASS Map_GetTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetTime(int time)", focFUNCTION( BIND_CLASS Map_SetTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetDayTime(uint dayPart) const", focFUNCTION( BIND_CLASS Map_GetDayTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetDayTime(uint dayPart, uint time)", focFUNCTION( BIND_CLASS Map_SetDayTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void GetDayColor(uint dayPart, uint8& r, uint8& g, uint8& b) const", focFUNCTION( BIND_CLASS Map_GetDayColor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetDayColor(uint dayPart, uint8 r, uint8 g, uint8 b)", focFUNCTION( BIND_CLASS Map_SetDayColor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void FollowWorldMode()", focFUNCTION( BIND_CLASS Map_FollowWorldMode ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetTurnBasedAvailability(bool value)", focFUNCTION( BIND_CLASS Map_SetTurnBasedAvailability ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool IsTurnBasedAvailability() const", focFUNCTION( BIND_CLASS Map_IsTurnBasedAvailability ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void BeginTurnBased(Critter@+ firstTurnCrit)", focFUNCTION( BIND_CLASS Map_BeginTurnBased ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool IsTurnBased() const", focFUNCTION( BIND_CLASS Map_IsTurnBased ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EndTurnBased()", focFUNCTION( BIND_CLASS Map_EndTurnBased ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "int GetTurnBasedSequence(uint[]& crittersIds) const", focFUNCTION( BIND_CLASS Map_GetTurnBasedSequence ), asCALL_CDECL_OBJFIRST );
        // RegisterObjectMethod( engine, "Map", "void SetTurnBasedSequence(uint[]& crittersIds)", focFUNCTION( BIND_CLASS Map_SetTurnBasedSequence ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetData(uint index, int value)", focFUNCTION( BIND_CLASS Map_SetData ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "int GetData(uint index) const", focFUNCTION( BIND_CLASS Map_GetData ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Item@+ AddItem(uint16 hexX, uint16 hexY, uint16 protoId, uint count)", focFUNCTION( BIND_CLASS Map_AddItem ), asCALL_CDECL_OBJFIRST );
        // RegisterObjectMethod( engine, "Map", "Item@+ AddItemFromScenery(uint16 hexX, uint16 hexY, uint16 protoId)", focFUNCTION( BIND_CLASS Map_AddItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Item@+ GetItem(uint itemId) const", focFUNCTION( BIND_CLASS Map_GetItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Item@+ GetItem(uint16 hexX, uint16 hexY, uint16 protoId) const", focFUNCTION( BIND_CLASS Map_GetItemHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetItems(uint16 hexX, uint16 hexY, Item@[]@+ items) const", focFUNCTION( BIND_CLASS Map_GetItemsHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetItems(uint16 hexX, uint16 hexY, uint radius, uint16 protoId, Item@[]@+ items) const", focFUNCTION( BIND_CLASS Map_GetItemsHexEx ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetItems(uint16 protoId, Item@[]@+ items) const", focFUNCTION( BIND_CLASS Map_GetItemsByPid ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetItemsByType(int type, Item@[]@+ items) const", focFUNCTION( BIND_CLASS Map_GetItemsByType ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Item@+ GetDoor(uint16 hexX, uint16 hexY) const", focFUNCTION( BIND_CLASS Map_GetDoor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Item@+ GetCar(uint16 hexX, uint16 hexY) const", focFUNCTION( BIND_CLASS Map_GetCar ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Scenery@+ GetScenery(uint16 hexX, uint16 hexY, uint16 protoId) const", focFUNCTION( BIND_CLASS Map_GetSceneryHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetSceneries(uint16 hexX, uint16 hexY, Scenery@[]@+ sceneries) const", focFUNCTION( BIND_CLASS Map_GetSceneriesHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetSceneries(uint16 hexX, uint16 hexY, uint radius, uint16 protoId, Scenery@[]@+ sceneries) const", focFUNCTION( BIND_CLASS Map_GetSceneriesHexEx ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetSceneries(uint16 protoId, Scenery@[]@+ sceneries) const", focFUNCTION( BIND_CLASS Map_GetSceneriesByPid ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Critter@+ GetCritter(uint16 hexX, uint16 hexY) const", focFUNCTION( BIND_CLASS Map_GetCritterHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Critter@+ GetCritter(uint critterId) const", focFUNCTION( BIND_CLASS Map_GetCritterById ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetCrittersHex(uint16 hexX, uint16 hexY, uint radius, int findType, Critter@[]@+ critters) const", focFUNCTION( BIND_CLASS Map_GetCritters ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetCritters(uint16 pid, int findType, Critter@[]@+ critters) const", focFUNCTION( BIND_CLASS Map_GetCrittersByPids ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetCrittersPath(uint16 fromHx, uint16 fromHy, uint16 toHx, uint16 toHy, float angle, uint dist, int findType, Critter@[]@+ critters) const", focFUNCTION( BIND_CLASS Map_GetCrittersInPath ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetCrittersPath(uint16 fromHx, uint16 fromHy, uint16 toHx, uint16 toHy, float angle, uint dist, int findType, Critter@[]@+ critters, uint16& preBlockHx, uint16& preBlockHy, uint16& blockHx, uint16& blockHy) const", focFUNCTION( BIND_CLASS Map_GetCrittersInPathBlock ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetCrittersWhoViewPath(uint16 fromHx, uint16 fromHy, uint16 toHx, uint16 toHy, int findType, Critter@[]@+ critters) const", focFUNCTION( BIND_CLASS Map_GetCrittersWhoViewPath ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetCrittersSeeing(Critter@[]& critters, bool lookOnThem, int find_type, Critter@[]@+ crittersResult) const", focFUNCTION( BIND_CLASS Map_GetCrittersSeeing ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void GetHexCoord(uint16 fromHx, uint16 fromHy, uint16& toHx, uint16& toHy, float angle, uint dist) const", focFUNCTION( BIND_CLASS Map_GetHexInPath ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void GetHexCoordWall(uint16 fromHx, uint16 fromHy, uint16& toHx, uint16& toHy, float angle, uint dist) const", focFUNCTION( BIND_CLASS Map_GetHexInPathWall ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetPathLength(uint16 fromHx, uint16 fromHy, uint16 toHx, uint16 toHy, uint cut) const", focFUNCTION( BIND_CLASS Map_GetPathLengthHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetPathLength(Critter& cr, uint16 toHx, uint16 toHy, uint cut) const", focFUNCTION( BIND_CLASS Map_GetPathLengthCr ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool VerifyTrigger(Critter& cr, uint16 hexX, uint16 hexY, uint8 dir)", focFUNCTION( BIND_CLASS Map_VerifyTrigger ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Critter@+ AddNpc(uint16 protoId, uint16 hexX, uint16 hexY, uint8 dir, int[]@+ params, int[]@+ items, string@+ script)", focFUNCTION( BIND_CLASS Map_AddNpc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetNpcCount(int npcRole, int findType) const", focFUNCTION( BIND_CLASS Map_GetNpcCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "Critter@+ GetNpc(int npcRole, int findType, uint skipCount) const", focFUNCTION( BIND_CLASS Map_GetNpc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint CountEntire(int entire) const", focFUNCTION( BIND_CLASS Map_CountEntire ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint GetEntires(int entire, uint[]@+ entires, uint16[]@+ hexX, uint16[]@+ hexY) const", focFUNCTION( BIND_CLASS Map_GetEntires ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool GetEntireCoords(int entire, uint skip, uint16& hexX, uint16& hexY) const", focFUNCTION( BIND_CLASS Map_GetEntireCoords ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool GetEntireCoords(int entire, uint skip, uint16& hexX, uint16& hexY, uint8& dir) const", focFUNCTION( BIND_CLASS Map_GetEntireCoordsDir ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool GetNearEntireCoords(int& entire, uint16& hexX, uint16& hexY) const", focFUNCTION( BIND_CLASS Map_GetNearEntireCoords ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool GetNearEntireCoords(int& entire, uint16& hexX, uint16& hexY, uint8& dir) const", focFUNCTION( BIND_CLASS Map_GetNearEntireCoordsDir ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool IsHexPassed(uint16 hexX, uint16 hexY) const", focFUNCTION( BIND_CLASS Map_IsHexPassed ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool IsHexRaked(uint16 hexX, uint16 hexY) const", focFUNCTION( BIND_CLASS Map_IsHexRaked ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetText(uint16 hexX, uint16 hexY, uint color, string& text) const", focFUNCTION( BIND_CLASS Map_SetText ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetTextMsg(uint16 hexX, uint16 hexY, uint color, uint16 textMsg, uint strNum) const", focFUNCTION( BIND_CLASS Map_SetTextMsg ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void SetTextMsg(uint16 hexX, uint16 hexY, uint color, uint16 textMsg, uint strNum, string& lexems) const", focFUNCTION( BIND_CLASS Map_SetTextMsgLex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void RunEffect(uint16 effectPid, uint16 hexX, uint16 hexY, uint16 radius) const", focFUNCTION( BIND_CLASS Map_RunEffect ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void RunFlyEffect(uint16 effectPid, Critter@+ fromCr, Critter@+ toCr, uint16 fromX, uint16 fromY, uint16 toX, uint16 toY) const", focFUNCTION( BIND_CLASS Map_RunFlyEffect ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool CheckPlaceForItem(uint16 hexX, uint16 hexY, uint16 pid) const", focFUNCTION( BIND_CLASS Map_CheckPlaceForItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void BlockHex(uint16 hexX, uint16 hexY, bool full)", focFUNCTION( BIND_CLASS Map_BlockHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void UnblockHex(uint16 hexX, uint16 hexY)", focFUNCTION( BIND_CLASS Map_UnblockHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void PlaySound(const string&in soundName) const", focFUNCTION( BIND_CLASS Map_PlaySound ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void PlaySound(const string&in soundName, uint16 hexX, uint16 hexY, uint radius) const", focFUNCTION( BIND_CLASS Map_PlaySoundRadius ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "bool Reload()", focFUNCTION( BIND_CLASS Map_Reload ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint16 GetWidth() const", focFUNCTION( BIND_CLASS Map_GetWidth ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "uint16 GetHeight() const", focFUNCTION( BIND_CLASS Map_GetHeight ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void MoveHexByDir(uint16& hexX, uint16& hexY, uint8 dir, uint steps) const", focFUNCTION( BIND_CLASS Map_MoveHexByDir ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Map", "void EventFinish(bool deleted)", focFUNCTION( BIND_CLASS Map_EventFinish ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventLoop0()", focFUNCTION( BIND_CLASS Map_EventLoop0 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventLoop1()", focFUNCTION( BIND_CLASS Map_EventLoop1 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventLoop2()", focFUNCTION( BIND_CLASS Map_EventLoop2 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventLoop3()", focFUNCTION( BIND_CLASS Map_EventLoop3 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventLoop4()", focFUNCTION( BIND_CLASS Map_EventLoop4 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventInCritter(Critter& cr)", focFUNCTION( BIND_CLASS Map_EventInCritter ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventOutCritter(Critter& cr)", focFUNCTION( BIND_CLASS Map_EventOutCritter ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventCritterDead(Critter& cr, Critter@+ killer)", focFUNCTION( BIND_CLASS Map_EventCritterDead ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventTurnBasedBegin()", focFUNCTION( BIND_CLASS Map_EventTurnBasedBegin ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventTurnBasedEnd()", focFUNCTION( BIND_CLASS Map_EventTurnBasedEnd ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Map", "void EventTurnBasedProcess(Critter& cr, bool beginTurn)", focFUNCTION( BIND_CLASS Map_EventTurnBasedProcess ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

static void BindCritters( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Critter
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        // Critter (any)
        RegisterGlobalFunction( engine, "uint GetCrittersDistantion(Critter& cr1, Critter& cr2)", focFUNCTION( BIND_CLASS Global_GetCrittersDistantion ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetGlobalMapCritters(uint16 worldX, uint16 worldY, uint radius, int findType, Critter@[]@+ critters)", focFUNCTION( BIND_CLASS Global_GetGlobalMapCritters ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "Critter@+ GetCritter(uint critterId)", focFUNCTION( BIND_CLASS Global_GetCritter ), asCALL_CDECL );

        // Npc
        RegisterGlobalFunction( engine, "void GetProtoCritter(uint16 protoId, int[]& data)", focFUNCTION( BIND_CLASS Global_GetProtoCritter ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DeleteNpc(Critter& npc)", focFUNCTION( BIND_CLASS Global_DeleteNpc ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetAllNpc(uint16 pid, Critter@[]@+ npc)", focFUNCTION( BIND_CLASS Global_GetAllNpc ), asCALL_CDECL );
        // Player
        RegisterGlobalFunction( engine, "Critter@+ GetPlayer(string& name)", focFUNCTION( BIND_CLASS Global_GetPlayer ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetPlayerId(string& name)", focFUNCTION( BIND_CLASS Global_GetPlayerId ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetPlayerName(uint playerId)", focFUNCTION( BIND_CLASS Global_GetPlayerName ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetAllPlayers(Critter@[]@+ players)", focFUNCTION( BIND_CLASS Global_GetAllPlayers ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetRegisteredPlayers(uint[]& ids, string@[]& names)", focFUNCTION( BIND_CLASS Global_GetRegisteredPlayers ), asCALL_CDECL );

        // Parameters
        RegisterObjectProperty( engine, "Critter", "const uint Id", focOFFSET( Critter, Data ) + focOFFSET( CritData, Id ) );
        RegisterObjectProperty( engine, "Critter", "const uint CrType", focOFFSET( Critter, Data ) + focOFFSET( CritData, BaseType ) );
        RegisterObjectProperty( engine, "Critter", "const uint16 HexX", focOFFSET( Critter, Data ) + focOFFSET( CritData, HexX ) );
        RegisterObjectProperty( engine, "Critter", "const uint16 HexY", focOFFSET( Critter, Data ) + focOFFSET( CritData, HexY ) );
        RegisterObjectProperty( engine, "Critter", "const uint16 WorldX", focOFFSET( Critter, Data ) + focOFFSET( CritData, WorldX ) );
        RegisterObjectProperty( engine, "Critter", "const uint16 WorldY", focOFFSET( Critter, Data ) + focOFFSET( CritData, WorldY ) );
        RegisterObjectProperty( engine, "Critter", "const uint8 Dir", focOFFSET( Critter, Data ) + focOFFSET( CritData, Dir ) );
        RegisterObjectProperty( engine, "Critter", "const uint8 Cond", focOFFSET( Critter, Data ) + focOFFSET( CritData, Cond ) );
        RegisterObjectProperty( engine, "Critter", "const uint Anim1Life", focOFFSET( Critter, Data ) + focOFFSET( CritData, Anim1Life ) );
        RegisterObjectProperty( engine, "Critter", "const uint Anim1Knockout", focOFFSET( Critter, Data ) + focOFFSET( CritData, Anim1Knockout ) );
        RegisterObjectProperty( engine, "Critter", "const uint Anim1Dead", focOFFSET( Critter, Data ) + focOFFSET( CritData, Anim1Dead ) );
        RegisterObjectProperty( engine, "Critter", "const uint Anim2Life", focOFFSET( Critter, Data ) + focOFFSET( CritData, Anim2Life ) );
        RegisterObjectProperty( engine, "Critter", "const uint Anim2Knockout", focOFFSET( Critter, Data ) + focOFFSET( CritData, Anim2Knockout ) );
        RegisterObjectProperty( engine, "Critter", "const uint Anim2Dead", focOFFSET( Critter, Data ) + focOFFSET( CritData, Anim2Dead ) );
        RegisterObjectProperty( engine, "Critter", "const uint Flags", focOFFSET( Critter, Flags ) );
        RegisterObjectProperty( engine, "Critter", "const string Name", focOFFSET( Critter, NameStr ) );
        RegisterObjectProperty( engine, "Critter", "uint ShowCritterDist1", focOFFSET( Critter, Data ) + focOFFSET( CritData, ShowCritterDist1 ) );
        RegisterObjectProperty( engine, "Critter", "uint ShowCritterDist2", focOFFSET( Critter, Data ) + focOFFSET( CritData, ShowCritterDist2 ) );
        RegisterObjectProperty( engine, "Critter", "uint ShowCritterDist3", focOFFSET( Critter, Data ) + focOFFSET( CritData, ShowCritterDist3 ) );
        RegisterObjectProperty( engine, "Critter", "bool IsRuning", focOFFSET( Critter, IsRuning ) );
        RegisterObjectProperty( engine, "Critter", "const bool IsNotValid", focOFFSET( Critter, IsNotValid ) );
        RegisterObjectProperty( engine, "Critter", "const int Ref", focOFFSET( Critter, RefCounter ) );
        RegisterObjectProperty( engine, "Critter", "DataVal Param", focOFFSET( Critter, ThisPtr[0] ) );
        RegisterObjectProperty( engine, "Critter", "DataRef ParamBase", focOFFSET( Critter, ThisPtr[0] ) );

        RegisterObjectMethod( engine, "Critter", "bool IsPlayer() const", focFUNCTION( BIND_CLASS Crit_IsPlayer ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsNpc() const", focFUNCTION( BIND_CLASS Crit_IsNpc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsCanWalk() const", focFUNCTION( BIND_CLASS Crit_IsCanWalk ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsCanRun() const", focFUNCTION( BIND_CLASS Crit_IsCanRun ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsCanRotate() const", focFUNCTION( BIND_CLASS Crit_IsCanRotate ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsCanAim() const", focFUNCTION( BIND_CLASS Crit_IsCanAim ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsAnim1(uint index) const", focFUNCTION( BIND_CLASS Crit_IsAnim1 ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "uint8 GetAccess() const", focFUNCTION( BIND_CLASS Cl_GetAccess ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetAccess(uint8 access) const", focFUNCTION( BIND_CLASS Cl_SetAccess ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetUID(uint8 index)", focFUNCTION( BIND_CLASS Cl_GetUID ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetIp()", focFUNCTION( BIND_CLASS Cl_GetIp ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "string@ GetIpString()", focFUNCTION( BIND_CLASS Cl_GetIpString ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool get_IsDisconnected() const", focFUNCTION( BIND_CLASS Cl_get_IsDisconnected ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "bool SetEvent(int eventType, string@+ funcName)", focFUNCTION( BIND_CLASS Crit_SetEvent ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetLexems(string@+ lexems)", focFUNCTION( BIND_CLASS Crit_SetLexems ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "Map@+ GetMap() const", focFUNCTION( BIND_CLASS Crit_GetMap ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetMapId() const", focFUNCTION( BIND_CLASS Crit_GetMapId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint16 GetMapProtoId() const", focFUNCTION( BIND_CLASS Crit_GetMapProtoId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetHomePos(uint16 hexX, uint16 hexY, uint8 dir)", focFUNCTION( BIND_CLASS Crit_SetHomePos ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void GetHomePos(uint& mapId, uint16& hexX, uint16& hexY, uint8& dir)", focFUNCTION( BIND_CLASS Crit_GetHomePos ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool ChangeCrType(uint newType)", focFUNCTION( BIND_CLASS Crit_ChangeCrType ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void DropTimers()", focFUNCTION( BIND_CLASS Cl_DropTimers ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "bool MoveRandom()", focFUNCTION( BIND_CLASS Crit_MoveRandom ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool MoveToDir(uint8 dir)", focFUNCTION( BIND_CLASS Crit_MoveToDir ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool TransitToHex(uint16 hexX, uint16 hexY, uint8 dir)", focFUNCTION( BIND_CLASS Crit_TransitToHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool TransitToMap(uint mapId, uint16 hexX, uint16 hexY, uint8 dir, bool withGroup = false)", focFUNCTION( BIND_CLASS Crit_TransitToMapHex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool TransitToMap(uint mapId, int entireNum, bool withGroup = false)", focFUNCTION( BIND_CLASS Crit_TransitToMapEntire ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool TransitToGlobal(bool requestGroup)", focFUNCTION( BIND_CLASS Crit_TransitToGlobal ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool TransitToGlobal(Critter@[]& group)", focFUNCTION( BIND_CLASS Crit_TransitToGlobalWithGroup ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool TransitToGlobalGroup(uint critterId)", focFUNCTION( BIND_CLASS Crit_TransitToGlobalGroup ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void AddScore(uint score, int val)", focFUNCTION( BIND_CLASS Crit_AddScore ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "int GetScore(uint score)", focFUNCTION( BIND_CLASS Crit_GetScore ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void AddHolodiskInfo(uint holodiskNum)", focFUNCTION( BIND_CLASS Crit_AddHolodiskInfo ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EraseHolodiskInfo(uint holodiskNum)", focFUNCTION( BIND_CLASS Crit_EraseHolodiskInfo ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsHolodiskInfo(uint holodiskNum) const", focFUNCTION( BIND_CLASS Crit_IsHolodiskInfo ), asCALL_CDECL_OBJFIRST );

		RegisterObjectMethod(engine, "Critter", "int GetPlayerCurrentAction()", focFUNCTION(BIND_CLASS Crit_GetPlayerCurrentAction), asCALL_CDECL_OBJFIRST);
		RegisterObjectMethod(engine, "Critter", "bool IsMoving()", focFUNCTION(BIND_CLASS Crit_IsMoving), asCALL_CDECL_OBJFIRST);
		RegisterObjectMethod(engine, "Critter", "bool IsWalking()", focFUNCTION(BIND_CLASS Crit_IsWalking), asCALL_CDECL_OBJFIRST);
		RegisterObjectMethod(engine, "Critter", "bool IsRunning()", focFUNCTION(BIND_CLASS Crit_IsRunning), asCALL_CDECL_OBJFIRST);

		RegisterObjectMethod( engine, "Critter", "bool IsLife() const", focFUNCTION( BIND_CLASS Crit_IsLife ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsKnockout() const", focFUNCTION( BIND_CLASS Crit_IsKnockout ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsDead() const", focFUNCTION( BIND_CLASS Crit_IsDead ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsFree() const", focFUNCTION( BIND_CLASS Crit_IsFree ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsBusy() const", focFUNCTION( BIND_CLASS Crit_IsBusy ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void Wait(uint ms)", focFUNCTION( BIND_CLASS Crit_Wait ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void ToDead(uint anim2, Critter@+ killer)", focFUNCTION( BIND_CLASS Crit_ToDead ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool ToLife()", focFUNCTION( BIND_CLASS Crit_ToLife ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool ToKnockout(uint anim2begin, uint anim2idle, uint anim2end, uint lostAp, uint16 knockHx, uint16 knockHy)", focFUNCTION( BIND_CLASS Crit_ToKnockout ), asCALL_CDECL_OBJFIRST );
        // RegisterObjectMethod( engine, "Critter", "void GetProtoData(int[]& data)", focFUNCTION( BIND_CLASS Npc_GetProtoData ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void RefreshVisible()", focFUNCTION( BIND_CLASS Crit_RefreshVisible ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void ViewMap(Map& map, uint look, uint16 hx, uint16 hy, uint8 dir)", focFUNCTION( BIND_CLASS Crit_ViewMap ), asCALL_CDECL_OBJFIRST );
        // RegisterObjectMethod( engine, "Critter", "void Mute(uint ms)", focFUNCTION( BIND_CLASS Crit_Mute ), asCALL_CDECL_OBJFIRST );
        // RegisterObjectMethod( engine, "Critter", "void Ban(uint ms)", focFUNCTION( BIND_CLASS Crit_Mute ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "Item@+ AddItem(uint16 protoId, uint count)", focFUNCTION( BIND_CLASS Crit_AddItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool DeleteItem(uint16 protoId, uint count)", focFUNCTION( BIND_CLASS Crit_DeleteItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint ItemsCount() const", focFUNCTION( BIND_CLASS Crit_ItemsCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint ItemsWeight() const", focFUNCTION( BIND_CLASS Crit_ItemsWeight ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint ItemsVolume() const", focFUNCTION( BIND_CLASS Crit_ItemsVolume ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint CountItem(uint16 protoId) const", focFUNCTION( BIND_CLASS Crit_CountItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "Item@+ GetItem(uint16 protoId, int slot) const", focFUNCTION( BIND_CLASS Crit_GetItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "Item@+ GetItemById(uint itemId) const", focFUNCTION( BIND_CLASS Crit_GetItemById ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetItems(int slot, Item@[]@+ items) const", focFUNCTION( BIND_CLASS Crit_GetItems ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetItemsByType(int type, Item@[]@+ items) const", focFUNCTION( BIND_CLASS Crit_GetItemsByType ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "ProtoItem@+ GetSlotProto(int slot, uint8& mode) const", focFUNCTION( BIND_CLASS Crit_GetSlotProto ), asCALL_CDECL_OBJFIRST );
		RegisterObjectMethod(engine, "Critter", "bool MoveItem(uint itemId, uint count, uint8 toSlot)", focFUNCTION(BIND_CLASS Crit_MoveItem), asCALL_CDECL_OBJFIRST);
		RegisterObjectMethod(engine, "Critter", "bool MoveItemSilently(uint itemId, uint count, uint8 toSlot)", focFUNCTION(BIND_CLASS Crit_MoveItemSilently), asCALL_CDECL_OBJFIRST);
		RegisterObjectMethod( engine, "Critter", "bool PickItem(uint16 hexX, uint16 hexY, uint16 protoId)", focFUNCTION( BIND_CLASS Crit_PickItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetFavoriteItem(int slot, uint16 pid)", focFUNCTION( BIND_CLASS Crit_SetFavoriteItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint16 GetFavoriteItem(int slot)", focFUNCTION( BIND_CLASS Crit_GetFavoriteItem ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "uint GetCritters(bool lookOnMe, int findType, Critter@[]@+ critters) const", focFUNCTION( BIND_CLASS Crit_GetCritters ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetFollowGroup(int findType, Critter@[]@+ critters) const", focFUNCTION( BIND_CLASS Crit_GetFollowGroup ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "Critter@+ GetFollowLeader() const", focFUNCTION( BIND_CLASS Crit_GetFollowLeader ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "Critter@[]@ GetGlobalGroup() const", focFUNCTION( BIND_CLASS Crit_GetGlobalGroup ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsGlobalGroupLeader()", focFUNCTION( BIND_CLASS Crit_IsGlobalGroupLeader ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void LeaveGlobalGroup()", focFUNCTION( BIND_CLASS Crit_LeaveGlobalGroup ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void GiveGlobalGroupLead(Critter& toCr)", focFUNCTION( BIND_CLASS Crit_GiveGlobalGroupLead ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetTalkedPlayers(Critter@[]@+ players) const", focFUNCTION( BIND_CLASS Npc_GetTalkedPlayers ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsSee(Critter& cr) const", focFUNCTION( BIND_CLASS Crit_IsSeeCr ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsSeenBy(Critter& cr) const", focFUNCTION( BIND_CLASS Crit_IsSeenByCr ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsSee(Item& item) const", focFUNCTION( BIND_CLASS Crit_IsSeeItem ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void Say(uint8 howSay, const string&in text)", focFUNCTION( BIND_CLASS Crit_Say ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SayMsg(uint8 howSay, uint16 textMsg, uint strNum)", focFUNCTION( BIND_CLASS Crit_SayMsg ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SayMsg(uint8 howSay, uint16 textMsg, uint strNum, string& lexems)", focFUNCTION( BIND_CLASS Crit_SayMsgLex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetDir(uint8 dir)", focFUNCTION( BIND_CLASS Crit_SetDir ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "uint ErasePlane(int planeType, bool all)", focFUNCTION( BIND_CLASS Npc_ErasePlane ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool ErasePlane(uint index)", focFUNCTION( BIND_CLASS Npc_ErasePlaneIndex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void DropPlanes()", focFUNCTION( BIND_CLASS Npc_DropPlanes ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsNoPlanes() const", focFUNCTION( BIND_CLASS Npc_IsNoPlanes ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsCurPlane(int planeType) const", focFUNCTION( BIND_CLASS Npc_IsCurPlane ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "NpcPlane@+ GetCurPlane() const", focFUNCTION( BIND_CLASS Npc_GetCurPlane ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetPlanes(NpcPlane@[]@+ planes) const", focFUNCTION( BIND_CLASS Npc_GetPlanes ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetPlanes(int identifier, NpcPlane@[]@+ planes) const", focFUNCTION( BIND_CLASS Npc_GetPlanesIdentifier ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetPlanes(int identifier, uint identifierExt, NpcPlane@[]@+ planes) const", focFUNCTION( BIND_CLASS Npc_GetPlanesIdentifier2 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool AddPlane(NpcPlane& plane)", focFUNCTION( BIND_CLASS Npc_AddPlane ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void SendMessage(int num, int val, int to)", focFUNCTION( BIND_CLASS Crit_SendMessage ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void Action(int action, int actionExt, Item@+ item)", focFUNCTION( BIND_CLASS Crit_Action ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void Animate(uint anim1, uint anim2, Item@+ item, bool clearSequence, bool delayPlay)", focFUNCTION( BIND_CLASS Crit_Animate ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetAnims(int cond, uint anim1, uint anim2)", focFUNCTION( BIND_CLASS Crit_SetAnims ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void PlaySound(const string&in soundName, bool sendSelf)", focFUNCTION( BIND_CLASS Crit_PlaySound ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void PlaySound(uint8 soundType, uint8 soundTypeExt, uint8 soundId, uint8 soundIdExt, bool sendSelf)", focFUNCTION( BIND_CLASS Crit_PlaySoundType ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void SendCombatResult(uint[]& combatResult)", focFUNCTION( BIND_CLASS Crit_SendCombatResult ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool IsKnownLoc(bool byId, uint locNum) const", focFUNCTION( BIND_CLASS Cl_IsKnownLoc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool SetKnownLoc(bool byId, uint locNum)", focFUNCTION( BIND_CLASS Cl_SetKnownLoc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool UnsetKnownLoc(bool byId, uint locNum)", focFUNCTION( BIND_CLASS Cl_UnsetKnownLoc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetFog(uint16 zoneX, uint16 zoneY, int fog)", focFUNCTION( BIND_CLASS Cl_SetFog ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "int GetFog(uint16 zoneX, uint16 zoneY)", focFUNCTION( BIND_CLASS Cl_GetFog ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void ShowContainer(Critter@+ contCr, Item@+ contItem, uint8 transferType)", focFUNCTION( BIND_CLASS Cl_ShowContainer ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void ShowScreen(int screenType, uint param, string@+ funcName)", focFUNCTION( BIND_CLASS Cl_ShowScreen ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void RunClientScript(string& funcName, int p0, int p1, int p2, string@+ p3, int[]@+ p4)", focFUNCTION( BIND_CLASS Cl_RunClientScript ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void Disconnect()", focFUNCTION( BIND_CLASS Cl_Disconnect ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "bool SetScript(string@+ script)", focFUNCTION( BIND_CLASS Crit_SetScript ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetScriptId() const", focFUNCTION( BIND_CLASS Crit_GetScriptId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetBagRefreshTime(uint realMinutes)", focFUNCTION( BIND_CLASS Crit_SetBagRefreshTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetBagRefreshTime() const", focFUNCTION( BIND_CLASS Crit_GetBagRefreshTime ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetInternalBag(uint16[]& pids, uint[]@+ minCounts, uint[]@+ maxCounts, int[]@+ slots)", focFUNCTION( BIND_CLASS Crit_SetInternalBag ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetInternalBag(uint16[]@+ pids, uint[]@+ minCounts, uint[]@+ maxCounts, int[]@+ slots) const", focFUNCTION( BIND_CLASS Crit_GetInternalBag ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint16 GetProtoId() const", focFUNCTION( BIND_CLASS Crit_GetProtoId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetMultihex() const", focFUNCTION( BIND_CLASS Crit_GetMultihex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void SetMultihex(int value)", focFUNCTION( BIND_CLASS Crit_SetMultihex ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void AddEnemyInStack(uint critterId)", focFUNCTION( BIND_CLASS Crit_AddEnemyInStack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool CheckEnemyInStack(uint critterId) const", focFUNCTION( BIND_CLASS Crit_CheckEnemyInStack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EraseEnemyFromStack(uint critterId)", focFUNCTION( BIND_CLASS Crit_EraseEnemyFromStack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void ChangeEnemyStackSize(uint newSize)", focFUNCTION( BIND_CLASS Crit_ChangeEnemyStackSize ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void GetEnemyStack(uint[]& enemyStack) const", focFUNCTION( BIND_CLASS Crit_GetEnemyStack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void ClearEnemyStack()", focFUNCTION( BIND_CLASS Crit_ClearEnemyStack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void ClearEnemyStackNpc()", focFUNCTION( BIND_CLASS Crit_ClearEnemyStackNpc ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "bool AddTimeEvent(string& funcName, uint duration, int identifier)", focFUNCTION( BIND_CLASS Crit_AddTimeEvent ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool AddTimeEvent(string& funcName, uint duration, int identifier, uint rate)", focFUNCTION( BIND_CLASS Crit_AddTimeEventRate ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetTimeEvents(int identifier, uint[]@+ indexes, uint[]@+ durations, uint[]@+ rates) const", focFUNCTION( BIND_CLASS Crit_GetTimeEvents ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint GetTimeEvents(const int[]&in findIdentifiers, int[]@+ identifiers, uint[]@+ indexes, uint[]@+ durations, uint[]@+ rates) const", focFUNCTION( BIND_CLASS Crit_GetTimeEventsArr ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void ChangeTimeEvent(uint index, uint newDuration, uint newRate)", focFUNCTION( BIND_CLASS Crit_ChangeTimeEvent ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EraseTimeEvent(uint index)", focFUNCTION( BIND_CLASS Crit_EraseTimeEvent ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint EraseTimeEvents(int identifier)", focFUNCTION( BIND_CLASS Crit_EraseTimeEvents ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "uint EraseTimeEvents(int[]& identifiers)", focFUNCTION( BIND_CLASS Crit_EraseTimeEventsArr ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Critter", "void EventIdle()", focFUNCTION( BIND_CLASS Crit_EventIdle ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventFinish(bool deleted)", focFUNCTION( BIND_CLASS Crit_EventFinish ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventDead(Critter@+ killer)", focFUNCTION( BIND_CLASS Crit_EventDead ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventRespawn()", focFUNCTION( BIND_CLASS Crit_EventRespawn ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventShowCritter(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventShowCritter ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventShowCritter1(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventShowCritter1 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventShowCritter2(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventShowCritter2 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventShowCritter3(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventShowCritter3 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventHideCritter(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventHideCritter ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventHideCritter1(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventHideCritter1 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventHideCritter2(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventHideCritter2 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventHideCritter3(Critter& cr)", focFUNCTION( BIND_CLASS Crit_EventHideCritter3 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventShowItemOnMap(Item& showItem, bool added, Critter@+ dropper)", focFUNCTION( BIND_CLASS Crit_EventShowItemOnMap ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventChangeItemOnMap(Item& item)", focFUNCTION( BIND_CLASS Crit_EventChangeItemOnMap ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventHideItemOnMap(Item& hideItem, bool removed, Critter@+ picker)", focFUNCTION( BIND_CLASS Crit_EventHideItemOnMap ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventAttack(Critter& target)", focFUNCTION( BIND_CLASS Crit_EventAttack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventAttacked(Critter@+ attacker)", focFUNCTION( BIND_CLASS Crit_EventAttacked ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventStealing(Critter& thief, Item& item, uint count)", focFUNCTION( BIND_CLASS Crit_EventStealing ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventMessage(Critter& fromCr, int message, int value)", focFUNCTION( BIND_CLASS Crit_EventMessage ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventUseItem(Item& item, Critter@+ onCritter, Item@+ onItem, Scenery@+ onScenery)", focFUNCTION( BIND_CLASS Crit_EventUseItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventUseItemOnMe(Critter& whoUse, Item& item)", focFUNCTION( BIND_CLASS Crit_EventUseItemOnMe ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventUseSkill(int skill, Critter@+ onCritter, Item@+ onItem, Scenery@+ onScenery)", focFUNCTION( BIND_CLASS Crit_EventUseSkill ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventUseSkillOnMe(Critter& whoUse, int skill)", focFUNCTION( BIND_CLASS Crit_EventUseSkillOnMe ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventDropItem(Item& item)", focFUNCTION( BIND_CLASS Crit_EventDropItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventMoveItem(Item& item, uint8 fromSlot)", focFUNCTION( BIND_CLASS Crit_EventMoveItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventKnockout(uint anim2begin, uint anim2idle, uint anim2end, uint lostAp, uint knockDist)", focFUNCTION( BIND_CLASS Crit_EventKnockout ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthDead(Critter& fromCr, Critter@+ killer)", focFUNCTION( BIND_CLASS Crit_EventSmthDead ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthStealing(Critter& fromCr, Critter& thief, bool success, Item& item, uint count)", focFUNCTION( BIND_CLASS Crit_EventSmthStealing ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthAttack(Critter& fromCr, Critter& target)", focFUNCTION( BIND_CLASS Crit_EventSmthAttack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthAttacked(Critter& fromCr, Critter@+ attacker)", focFUNCTION( BIND_CLASS Crit_EventSmthAttacked ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthUseItem(Critter& fromCr, Item& item, Critter@+ onCritter, Item@+ onItem, Scenery@+ onScenery)", focFUNCTION( BIND_CLASS Crit_EventSmthUseItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthUseSkill(Critter& fromCr, int skill, Critter@+ onCritter, Item@+ onItem, Scenery@+ onScenery)", focFUNCTION( BIND_CLASS Crit_EventSmthUseSkill ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthDropItem(Critter& fromCr, Item& item)", focFUNCTION( BIND_CLASS Crit_EventSmthDropItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthMoveItem(Critter& fromCr, Item& item, uint8 fromSlot)", focFUNCTION( BIND_CLASS Crit_EventSmthMoveItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthKnockout(Critter& fromCr, uint anim2begin, uint anim2idle, uint anim2end, uint lostAp, uint knockDist)", focFUNCTION( BIND_CLASS Crit_EventSmthKnockout ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "int EventPlaneBegin(NpcPlane& plane, int reason, Critter@+ someCr, Item@+ someItem)", focFUNCTION( BIND_CLASS Crit_EventPlaneBegin ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "int EventPlaneEnd(NpcPlane& plane, int reason, Critter@+ someCr, Item@+ someItem)", focFUNCTION( BIND_CLASS Crit_EventPlaneEnd ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "int EventPlaneRun(NpcPlane& plane, int reason, uint& p0, uint& p1, uint& p2)", focFUNCTION( BIND_CLASS Crit_EventPlaneRun ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventBarter(Critter& barterCr, bool attach, uint barterCount)", focFUNCTION( BIND_CLASS Crit_EventBarter ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventTalk(Critter& talkCr, bool attach, uint talkCount)", focFUNCTION( BIND_CLASS Crit_EventTalk ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventGlobalProcess(int type, Item@ car, float& x, float& y, float& toX, float& toY, float& speed, uint& encounterDescriptor, bool& waitForAnswer)", focFUNCTION( BIND_CLASS Crit_EventGlobalProcess ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "bool EventGlobalInvite(Item@ car, uint encounterDescriptor, int combatMode, uint& mapId, uint16& hexX, uint16& hexY, uint8& dir)", focFUNCTION( BIND_CLASS Crit_EventGlobalInvite ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventTurnBasedProcess(Map& map, bool beginTurn)", focFUNCTION( BIND_CLASS Crit_EventTurnBasedProcess ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Critter", "void EventSmthTurnBasedProcess(Critter& fromCr, Map& map, bool beginTurn)", focFUNCTION( BIND_CLASS Crit_EventSmthTurnBasedProcess ), asCALL_CDECL_OBJFIRST );
    }
    #endif

    //
    // CritterCl
    //

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT)
    if( app == APP_TYPE_CLIENT )
    {
        RegisterGlobalFunction( engine, "CritterCl@+ GetChosen()", focFUNCTION( BIND_CLASS Global_GetChosen ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetChosenActions(uint[]@+ actions)", focFUNCTION( BIND_CLASS Global_GetChosenActions ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetChosenActions(uint[]@+ actions)", focFUNCTION( BIND_CLASS Global_SetChosenActions ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "CritterCl@+ GetCritter(uint critterId)", focFUNCTION( BIND_CLASS Global_GetCritter ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetCrittersHex(uint16 hexX, uint16 hexY, uint radius, int findType, CritterCl@[]@+ critters)", focFUNCTION( BIND_CLASS Global_GetCritters ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetCritters(uint16 pid, int findType, CritterCl@[]@+ critters)", focFUNCTION( BIND_CLASS Global_GetCrittersByPids ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetCrittersDistantion(CritterCl& cr1, CritterCl& cr2)", focFUNCTION( BIND_CLASS Global_GetCrittersDistantion ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetCrittersPath(uint16 fromHx, uint16 fromHy, uint16 toHx, uint16 toHy, float angle, uint dist, int findType, CritterCl@[]@+ critters)", focFUNCTION( BIND_CLASS Global_GetCrittersInPath ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetCrittersPath(uint16 fromHx, uint16 fromHy, uint16 toHx, uint16 toHy, float angle, uint dist, int findType, CritterCl@[]@+ critters, uint16& preBlockHx, uint16& preBlockHy, uint16& blockHx, uint16& blockHy)", focFUNCTION( BIND_CLASS Global_GetCrittersInPathBlock ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "CritterCl@+ GetMonitorCritter(int x, int y, bool ignoreInterface = false)", focFUNCTION( BIND_CLASS Global_GetMonitorCritter ), asCALL_CDECL );

        RegisterObjectProperty( engine, "CritterCl", "const uint Id", focOFFSET( CritterCl, Id ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint16 Pid", focOFFSET( CritterCl, Pid ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint CrType", focOFFSET( CritterCl, BaseType ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint CrTypeAlias", focOFFSET( CritterCl, BaseTypeAlias ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint16 HexX", focOFFSET( CritterCl, HexX ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint16 HexY", focOFFSET( CritterCl, HexY ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint8 Dir", focOFFSET( CritterCl, CrDir ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint8 Cond", focOFFSET( CritterCl, Cond ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint Anim1Life", focOFFSET( CritterCl, Anim1Life ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint Anim1Knockout", focOFFSET( CritterCl, Anim1Knockout ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint Anim1Dead", focOFFSET( CritterCl, Anim1Dead ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint Anim2Life", focOFFSET( CritterCl, Anim2Life ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint Anim2Knockout", focOFFSET( CritterCl, Anim2Knockout ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint Anim2Dead", focOFFSET( CritterCl, Anim2Dead ) );
        RegisterObjectProperty( engine, "CritterCl", "const uint Flags", focOFFSET( CritterCl, Flags ) );
        RegisterObjectProperty( engine, "CritterCl", "string Name", focOFFSET( CritterCl, Name ) );
        RegisterObjectProperty( engine, "CritterCl", "string NameOnHead", focOFFSET( CritterCl, NameOnHead ) );
        RegisterObjectProperty( engine, "CritterCl", "string Lexems", focOFFSET( CritterCl, Lexems ) );
        RegisterObjectProperty( engine, "CritterCl", "uint NameColor", focOFFSET( CritterCl, NameColor ) );
        RegisterObjectProperty( engine, "CritterCl", "const int16 Ref", focOFFSET( CritterCl, RefCounter ) );
        RegisterObjectProperty( engine, "CritterCl", "DataVal Param", focOFFSET( CritterCl, ThisPtr[0] ) );
        RegisterObjectProperty( engine, "CritterCl", "DataRef ParamBase", focOFFSET( CritterCl, ThisPtr[0] ) );
        RegisterObjectProperty( engine, "CritterCl", "int[]@ Anim3dLayer", focOFFSET( CritterCl, Layers3d ) );
        //
        RegisterObjectProperty( engine, "CritterCl", "uint8 Alpha", focOFFSET( CritterCl, Alpha ) );
        RegisterObjectProperty( engine, "CritterCl", "const bool FadingEnable", focOFFSET( CritterCl, fadingEnable ) );

        RegisterObjectMethod( engine, "CritterCl", "bool IsChosen() const", focFUNCTION( BIND_CLASS Crit_IsChosen ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsPlayer() const", focFUNCTION( BIND_CLASS Crit_IsPlayer ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsNpc() const", focFUNCTION( BIND_CLASS Crit_IsNpc ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsLife() const", focFUNCTION( BIND_CLASS Crit_IsLife ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsKnockout() const", focFUNCTION( BIND_CLASS Crit_IsKnockout ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsDead() const", focFUNCTION( BIND_CLASS Crit_IsDead ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsFree() const", focFUNCTION( BIND_CLASS Crit_IsFree ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsBusy() const", focFUNCTION( BIND_CLASS Crit_IsBusy ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsAnim3d() const", focFUNCTION( BIND_CLASS Crit_IsAnim3d ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsAnimAviable(uint anim1, uint anim2) const", focFUNCTION( BIND_CLASS Crit_IsAnimAviable ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsAnimPlaying() const", focFUNCTION( BIND_CLASS Crit_IsAnimPlaying ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint GetAnim1() const", focFUNCTION( BIND_CLASS Crit_GetAnim1 ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "void Animate(uint anim1, uint anim2)", focFUNCTION( BIND_CLASS Crit_Animate ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "void Animate(uint anim1, uint anim2, ItemCl@+ item)", focFUNCTION( BIND_CLASS Crit_AnimateEx ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "void ClearAnim()", focFUNCTION( BIND_CLASS Crit_ClearAnim ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "void Wait(uint ms)", focFUNCTION( BIND_CLASS Crit_Wait ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint ItemsCount() const", focFUNCTION( BIND_CLASS Crit_ItemsCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint ItemsWeight() const", focFUNCTION( BIND_CLASS Crit_ItemsWeight ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint ItemsVolume() const", focFUNCTION( BIND_CLASS Crit_ItemsVolume ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint CountItem(uint16 protoId) const", focFUNCTION( BIND_CLASS Crit_CountItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "ItemCl@+ GetItem(uint16 protoId, int slot) const", focFUNCTION( BIND_CLASS Crit_GetItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint GetItems(int slot, ItemCl@[]@+ items) const", focFUNCTION( BIND_CLASS Crit_GetItems ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint GetItemsByType(int type, ItemCl@[]@+ items) const", focFUNCTION( BIND_CLASS Crit_GetItemsByType ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "ProtoItem@+ GetSlotProto(int slot, uint8& mode) const", focFUNCTION( BIND_CLASS Crit_GetSlotProto ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "void SetVisible(bool visible)", focFUNCTION( BIND_CLASS Crit_SetVisible ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool GetVisible() const", focFUNCTION( BIND_CLASS Crit_GetVisible ), asCALL_CDECL_OBJFIRST );
        // RegisterObjectMethod( engine, "CritterCl", "bool IsMyTurn() const", focFUNCTION( BIND_CLASS Crit_CheckKey ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "void set_ContourColor(uint value)", focFUNCTION( BIND_CLASS Crit_set_ContourColor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint get_ContourColor() const", focFUNCTION( BIND_CLASS Crit_get_ContourColor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "uint GetMultihex() const", focFUNCTION( BIND_CLASS Crit_GetMultihex ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "bool IsTurnBasedTurn() const", focFUNCTION( BIND_CLASS Crit_IsTurnBasedTurn ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CritterCl", "void GetNameTextInfo(bool& nameVisible, int& x, int& y, int& w, int& h, int& lines) const", focFUNCTION( BIND_CLASS Crit_GetNameTextInfo ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

static void BindItems( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Item
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "uint GetAllItems(uint16 pid, Item@[]@+ items)", focFUNCTION( BIND_CLASS Global_GetAllItems ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "Item@+ GetItem(uint itemId)", focFUNCTION( BIND_CLASS Global_GetItem ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveItem(Item& item, uint count, Critter& toCr)", focFUNCTION( BIND_CLASS Global_MoveItemCr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveItem(Item& item, uint count, Item& toCont, uint stackId)", focFUNCTION( BIND_CLASS Global_MoveItemCont ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveItem(Item& item, uint count, Map& toMap, uint16 toHx, uint16 toHy)", focFUNCTION( BIND_CLASS Global_MoveItemMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveItems(Item@[]& items, Critter& toCr)", focFUNCTION( BIND_CLASS Global_MoveItemsCr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveItems(Item@[]& items, Item& toCont, uint stackId)", focFUNCTION( BIND_CLASS Global_MoveItemsCont ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveItems(Item@[]& items, Map& toMap, uint16 toHx, uint16 toHy)", focFUNCTION( BIND_CLASS Global_MoveItemsMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DeleteItem(Item& item)", focFUNCTION( BIND_CLASS Global_DeleteItem ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DeleteItems(Item@[]& items)", focFUNCTION( BIND_CLASS Global_DeleteItems ), asCALL_CDECL );

        RegisterObjectProperty( engine, "Item", "const uint Id", focOFFSET( Item, Id ) );
        RegisterObjectProperty( engine, "Item", "const ProtoItem@ Proto", focOFFSET( Item, Proto ) );
        RegisterObjectProperty( engine, "Item", "const uint8 Accessory", focOFFSET( Item, Accessory ) );
        RegisterObjectProperty( engine, "Item", "const uint MapId", focOFFSET( Item, AccHex.MapId ) );
        RegisterObjectProperty( engine, "Item", "const uint16 HexX", focOFFSET( Item, AccHex.HexX ) );
        RegisterObjectProperty( engine, "Item", "const uint16 HexY", focOFFSET( Item, AccHex.HexY ) );
        RegisterObjectProperty( engine, "Item", "const uint CritId", focOFFSET( Item, AccCritter.Id ) );
        RegisterObjectProperty( engine, "Item", "const uint8 CritSlot", focOFFSET( Item, AccCritter.Slot ) );
        RegisterObjectProperty( engine, "Item", "const uint ContainerId", focOFFSET( Item, AccContainer.ContainerId ) );
        RegisterObjectProperty( engine, "Item", "const uint StackId", focOFFSET( Item, AccContainer.StackId ) );
        RegisterObjectProperty( engine, "Item", "const bool IsNotValid", focOFFSET( Item, IsNotValid ) );
        RegisterObjectProperty( engine, "Item", "const uint8 Mode", focOFFSET( Item, Data.Mode ) );

        RegisterObjectProperty( engine, "Item", "uint16 SortValue", focOFFSET( Item, Data.SortValue ) );
        RegisterObjectProperty( engine, "Item", "uint8 Info", focOFFSET( Item, Data.Info ) );
        RegisterObjectProperty( engine, "Item", "uint PicMap", focOFFSET( Item, Data.PicMapHash ) );
        RegisterObjectProperty( engine, "Item", "uint PicInv", focOFFSET( Item, Data.PicInvHash ) );
        RegisterObjectProperty( engine, "Item", "uint16 AnimWaitBase", focOFFSET( Item, Data.AnimWaitBase ) );
        RegisterObjectProperty( engine, "Item", "uint8 AnimStayBegin", focOFFSET( Item, Data.AnimStay[0] ) );
        RegisterObjectProperty( engine, "Item", "uint8 AnimStayEnd", focOFFSET( Item, Data.AnimStay[1] ) );
        RegisterObjectProperty( engine, "Item", "uint8 AnimShowBegin", focOFFSET( Item, Data.AnimShow[0] ) );
        RegisterObjectProperty( engine, "Item", "uint8 AnimShowEnd", focOFFSET( Item, Data.AnimShow[1] ) );
        RegisterObjectProperty( engine, "Item", "uint8 AnimHideBegin", focOFFSET( Item, Data.AnimHide[0] ) );
        RegisterObjectProperty( engine, "Item", "uint8 AnimHideEnd", focOFFSET( Item, Data.AnimHide[1] ) );
        RegisterObjectProperty( engine, "Item", "uint Cost", focOFFSET( Item, Data.Cost ) );
        RegisterObjectProperty( engine, "Item", "int Val0", focOFFSET( Item, Data.ScriptValues[0] ) );
        RegisterObjectProperty( engine, "Item", "int Val1", focOFFSET( Item, Data.ScriptValues[1] ) );
        RegisterObjectProperty( engine, "Item", "int Val2", focOFFSET( Item, Data.ScriptValues[2] ) );
        RegisterObjectProperty( engine, "Item", "int Val3", focOFFSET( Item, Data.ScriptValues[3] ) );
        RegisterObjectProperty( engine, "Item", "int Val4", focOFFSET( Item, Data.ScriptValues[4] ) );
        RegisterObjectProperty( engine, "Item", "int Val5", focOFFSET( Item, Data.ScriptValues[5] ) );
        RegisterObjectProperty( engine, "Item", "int Val6", focOFFSET( Item, Data.ScriptValues[6] ) );
        RegisterObjectProperty( engine, "Item", "int Val7", focOFFSET( Item, Data.ScriptValues[7] ) );
        RegisterObjectProperty( engine, "Item", "int Val8", focOFFSET( Item, Data.ScriptValues[8] ) );
        RegisterObjectProperty( engine, "Item", "int Val9", focOFFSET( Item, Data.ScriptValues[9] ) );
        RegisterObjectProperty( engine, "Item", "int8 LightIntensity", focOFFSET( Item, Data.LightIntensity ) );
        RegisterObjectProperty( engine, "Item", "uint8 LightDistance", focOFFSET( Item, Data.LightDistance ) );
        RegisterObjectProperty( engine, "Item", "uint8 LightFlags", focOFFSET( Item, Data.LightFlags ) );
        RegisterObjectProperty( engine, "Item", "uint LightColor", focOFFSET( Item, Data.LightColor ) );
        RegisterObjectProperty( engine, "Item", "uint8 Indicator", focOFFSET( Item, Data.Indicator ) );
        RegisterObjectProperty( engine, "Item", "uint8 BrokenFlags", focOFFSET( Item, Data.BrokenFlags ) );
        RegisterObjectProperty( engine, "Item", "uint8 BrokenCount", focOFFSET( Item, Data.BrokenCount ) );
        RegisterObjectProperty( engine, "Item", "uint16 Deterioration", focOFFSET( Item, Data.Deterioration ) );
        RegisterObjectProperty( engine, "Item", "uint16 AmmoPid", focOFFSET( Item, Data.AmmoPid ) );
        RegisterObjectProperty( engine, "Item", "uint16 AmmoCount", focOFFSET( Item, Data.AmmoCount ) );
        RegisterObjectProperty( engine, "Item", "uint LockerId", focOFFSET( Item, Data.LockerId ) );
        RegisterObjectProperty( engine, "Item", "uint16 LockerCondition", focOFFSET( Item, Data.LockerCondition ) );
        RegisterObjectProperty( engine, "Item", "uint16 LockerComplexity", focOFFSET( Item, Data.LockerComplexity ) );
        RegisterObjectProperty( engine, "Item", "uint16 Charge", focOFFSET( Item, Data.Charge ) );
        RegisterObjectProperty( engine, "Item", "uint16 RadioChannel", focOFFSET( Item, Data.RadioChannel ) );
        RegisterObjectProperty( engine, "Item", "uint16 RadioFlags", focOFFSET( Item, Data.RadioFlags ) );
        RegisterObjectProperty( engine, "Item", "uint8 RadioBroadcastSend", focOFFSET( Item, Data.RadioBroadcastSend ) );
        RegisterObjectProperty( engine, "Item", "uint8 RadioBroadcastRecv", focOFFSET( Item, Data.RadioBroadcastRecv ) );
        RegisterObjectProperty( engine, "Item", "uint HolodiskNumber", focOFFSET( Item, Data.HolodiskNumber ) );
        RegisterObjectProperty( engine, "Item", "int16 OffsetX", focOFFSET( Item, Data.OffsetX ) );
        RegisterObjectProperty( engine, "Item", "int16 OffsetY", focOFFSET( Item, Data.OffsetY ) );
        RegisterObjectProperty( engine, "Item", "int16 Dir", focOFFSET( Item, Data.Dir ) );

        RegisterObjectMethod( engine, "Item", "void set_Flags(uint value)", focFUNCTION( BIND_CLASS Item_set_Flags ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "uint get_Flags() const", focFUNCTION( BIND_CLASS Item_get_Flags ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void set_TrapValue(int16 val)", focFUNCTION( BIND_CLASS Item_set_TrapValue ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "int16 get_TrapValue() const", focFUNCTION( BIND_CLASS Item_get_TrapValue ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Item", "bool LockerOpen()", focFUNCTION( BIND_CLASS Item_LockerOpen ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool LockerClose()", focFUNCTION( BIND_CLASS Item_LockerClose ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Item", "bool IsStackable() const", focFUNCTION( BIND_CLASS Item_IsStackable ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool IsDeteriorable() const", focFUNCTION( BIND_CLASS Item_IsDeteriorable ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool SetScript(string@+ script)", focFUNCTION( BIND_CLASS Item_SetScript ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "uint GetScriptId() const", focFUNCTION( BIND_CLASS Item_GetScriptId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool SetEvent(int eventType, string@+ funcName)", focFUNCTION( BIND_CLASS Item_SetEvent ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "uint8 GetType() const", focFUNCTION( BIND_CLASS Item_GetType ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "uint16 GetProtoId() const", focFUNCTION( BIND_CLASS Item_GetProtoId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "uint GetCount() const", focFUNCTION( BIND_CLASS Item_GetCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void SetCount(uint count)", focFUNCTION( BIND_CLASS Item_SetCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "uint GetCost() const", focFUNCTION( BIND_CLASS Item_GetCost ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "Item@+ AddItem(uint16 protoId, uint count, uint specialId)", focFUNCTION( BIND_CLASS Container_AddItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "Item@+ GetItem(uint16 protoId, uint specialId) const", focFUNCTION( BIND_CLASS Container_GetItem ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "uint GetItems(uint specialId, Item@[]@+ items) const", focFUNCTION( BIND_CLASS Container_GetItems ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "Map@+ GetMapPosition(uint16& hexX, uint16& hexY) const", focFUNCTION( BIND_CLASS Item_GetMapPosition ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool ChangeProto(uint16 protoId) const", focFUNCTION( BIND_CLASS Item_ChangeProto ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void Update() const", focFUNCTION( BIND_CLASS Item_Update ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void Animate(uint8 fromFrame, uint8 toFrame)", focFUNCTION( BIND_CLASS Item_Animate ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void SetLexems(string@+ lexems)", focFUNCTION( BIND_CLASS Item_SetLexems ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "Item@+ GetChild(uint childIndex) const", focFUNCTION( BIND_CLASS Item_GetChild ), asCALL_CDECL_OBJFIRST );

        RegisterObjectMethod( engine, "Item", "void EventFinish(bool deleted)", focFUNCTION( BIND_CLASS Item_EventFinish ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool EventAttack(Critter& attacker, Critter& target)", focFUNCTION( BIND_CLASS Item_EventAttack ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool EventUse(Critter& cr, Critter@+ onCritter, Item@+ onItem, Scenery@+ onScenery)", focFUNCTION( BIND_CLASS Item_EventUse ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool EventUseOnMe(Critter& cr, Item@+ usedItem)", focFUNCTION( BIND_CLASS Item_EventUseOnMe ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "bool EventSkill(Critter& cr, int skill)", focFUNCTION( BIND_CLASS Item_EventSkill ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void EventDrop(Critter& cr)", focFUNCTION( BIND_CLASS Item_EventDrop ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void EventMove(Critter& cr, uint8 fromSlot)", focFUNCTION( BIND_CLASS Item_EventMove ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "Item", "void EventWalk(Critter& cr, bool entered, uint8 dir)", focFUNCTION( BIND_CLASS Item_EventWalk ), asCALL_CDECL_OBJFIRST );
    }
    #endif

    //
    // ItemCl
    //

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT)
    if( app == APP_TYPE_CLIENT )
    {
        RegisterGlobalFunction( engine, "ItemCl@+ GetItem(uint itemId)", focFUNCTION( BIND_CLASS Global_GetItem ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "ItemCl@+ GetMonitorItem(int x, int y, bool ignoreInterface = false)", focFUNCTION( BIND_CLASS Global_GetMonitorItem ), asCALL_CDECL );

        RegisterObjectProperty( engine, "ItemCl", "const uint Id", focOFFSET( Item, Id ) );
        RegisterObjectProperty( engine, "ItemCl", "const ProtoItem@ Proto", focOFFSET( Item, Proto ) );
        RegisterObjectProperty( engine, "ItemCl", "const string Lexems", focOFFSET( Item, Lexems ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 Accessory", focOFFSET( Item, Accessory ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint MapId", focOFFSET( Item, AccHex.MapId ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 HexX", focOFFSET( Item, AccHex.HexX ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 HexY", focOFFSET( Item, AccHex.HexY ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint CritId", focOFFSET( Item, AccCritter.Id ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 CritSlot", focOFFSET( Item, AccCritter.Slot ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint ContainerId", focOFFSET( Item, AccContainer.ContainerId ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint StackId", focOFFSET( Item, AccContainer.StackId ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 SortValue", focOFFSET( Item, Data.SortValue ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 Info", focOFFSET( Item, Data.Info ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint PicMap", focOFFSET( Item, Data.PicMapHash ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint PicInv", focOFFSET( Item, Data.PicInvHash ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 AnimWaitBase", focOFFSET( Item, Data.AnimWaitBase ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 AnimStayBegin", focOFFSET( Item, Data.AnimStay[0] ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 AnimStayEnd", focOFFSET( Item, Data.AnimStay[1] ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 AnimShowBegin", focOFFSET( Item, Data.AnimShow[0] ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 AnimShowEnd", focOFFSET( Item, Data.AnimShow[1] ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 AnimHideBegin", focOFFSET( Item, Data.AnimHide[0] ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 AnimHideEnd", focOFFSET( Item, Data.AnimHide[1] ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint Flags", focOFFSET( Item, Data.Flags ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 Mode", focOFFSET( Item, Data.Mode ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val0", focOFFSET( Item, Data.ScriptValues[0] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val1", focOFFSET( Item, Data.ScriptValues[1] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val2", focOFFSET( Item, Data.ScriptValues[2] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val3", focOFFSET( Item, Data.ScriptValues[3] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val4", focOFFSET( Item, Data.ScriptValues[4] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val5", focOFFSET( Item, Data.ScriptValues[5] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val6", focOFFSET( Item, Data.ScriptValues[6] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val7", focOFFSET( Item, Data.ScriptValues[7] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val8", focOFFSET( Item, Data.ScriptValues[8] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int Val9", focOFFSET( Item, Data.ScriptValues[9] ) );
        RegisterObjectProperty( engine, "ItemCl", "const int8 LightIntensity", focOFFSET( Item, Data.LightIntensity ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 LightDistance", focOFFSET( Item, Data.LightDistance ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 LightFlags", focOFFSET( Item, Data.LightFlags ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint LightColor", focOFFSET( Item, Data.LightColor ) );
        RegisterObjectProperty( engine, "ItemCl", "const int16 TrapValue", focOFFSET( Item, Data.TrapValue ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 Indicator", focOFFSET( Item, Data.Indicator ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 BrokenFlags", focOFFSET( Item, Data.BrokenFlags ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 BrokenCount", focOFFSET( Item, Data.BrokenCount ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 Deterioration", focOFFSET( Item, Data.Deterioration ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 AmmoPid", focOFFSET( Item, Data.AmmoPid ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 AmmoCount", focOFFSET( Item, Data.AmmoCount ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint LockerId", focOFFSET( Item, Data.LockerId ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 LockerCondition", focOFFSET( Item, Data.LockerCondition ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 LockerComplexity", focOFFSET( Item, Data.LockerComplexity ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 Charge", focOFFSET( Item, Data.Charge ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 RadioChannel", focOFFSET( Item, Data.RadioChannel ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint16 RadioFlags", focOFFSET( Item, Data.RadioFlags ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 RadioBroadcastSend", focOFFSET( Item, Data.RadioBroadcastSend ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint8 RadioBroadcastRecv", focOFFSET( Item, Data.RadioBroadcastRecv ) );
        RegisterObjectProperty( engine, "ItemCl", "const uint HolodiskNumber", focOFFSET( Item, Data.HolodiskNumber ) );
        RegisterObjectProperty( engine, "ItemCl", "const int16 OffsetX", focOFFSET( Item, Data.OffsetX ) );
        RegisterObjectProperty( engine, "ItemCl", "const int16 OffsetY", focOFFSET( Item, Data.OffsetY ) );
        RegisterObjectProperty( engine, "ItemCl", "const int16 Dir", focOFFSET( Item, Data.Dir ) );

        RegisterObjectMethod( engine, "ItemCl", "bool IsStackable() const", focFUNCTION( BIND_CLASS Item_IsStackable ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "ItemCl", "bool IsDeteriorable() const", focFUNCTION( BIND_CLASS Item_IsDeteriorable ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "ItemCl", "uint GetScriptId() const", focFUNCTION( BIND_CLASS Item_GetScriptId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "ItemCl", "uint8 GetType() const", focFUNCTION( BIND_CLASS Item_GetType ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "ItemCl", "uint16 GetProtoId() const", focFUNCTION( BIND_CLASS Item_GetProtoId ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "ItemCl", "uint GetCount() const", focFUNCTION( BIND_CLASS Item_GetCount ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "ItemCl", "bool GetMapPosition(uint16& hexX, uint16& hexY) const", focFUNCTION( BIND_CLASS Item_GetMapPosition ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "ItemCl", "void Animate(uint8 fromFrame, uint8 toFrame)", focFUNCTION( BIND_CLASS Item_Animate ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

static void BindNpcPlanes( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // NpcPlane
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "NpcPlane@ CreatePlane()", focFUNCTION( BIND_CLASS Global_CreatePlane ), asCALL_CDECL );

        RegisterObjectProperty( engine, "NpcPlane", "int Type", focOFFSET( AIDataPlane, Type ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint Priority", focOFFSET( AIDataPlane, Priority ) );
        // RegisterObjectProperty( engine, "NpcPlane", "NpcPlane@ Child", focOFFSET( AIDataPlane, Type ) );
        RegisterObjectProperty( engine, "NpcPlane", "int Identifier", focOFFSET( AIDataPlane, Identifier ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint IdentifierExt", focOFFSET( AIDataPlane, IdentifierExt ) );
        RegisterObjectProperty( engine, "NpcPlane", "bool Run", focOFFSET( AIDataPlane, Pick.IsRun ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint Misc_WaitSecond", focOFFSET( AIDataPlane, Misc.WaitSecond ) );
        RegisterObjectProperty( engine, "NpcPlane", "int Misc_ScriptId", focOFFSET( AIDataPlane, Misc.ScriptBindId ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint Attack_TargId", focOFFSET( AIDataPlane, Attack.TargId ) );
        RegisterObjectProperty( engine, "NpcPlane", "int Attack_MinHp", focOFFSET( AIDataPlane, Attack.MinHp ) );
        RegisterObjectProperty( engine, "NpcPlane", "bool Attack_IsGag", focOFFSET( AIDataPlane, Attack.IsGag ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Attack_GagHexX", focOFFSET( AIDataPlane, Attack.GagHexX ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Attack_GagHexY", focOFFSET( AIDataPlane, Attack.GagHexY ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Attack_LastHexX", focOFFSET( AIDataPlane, Attack.LastHexX ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Attack_LastHexY", focOFFSET( AIDataPlane, Attack.LastHexY ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Walk_HexX", focOFFSET( AIDataPlane, Walk.HexX ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Walk_HexY", focOFFSET( AIDataPlane, Walk.HexY ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint8 Walk_Dir", focOFFSET( AIDataPlane, Walk.Dir ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint Walk_Cut", focOFFSET( AIDataPlane, Walk.Cut ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Pick_HexX", focOFFSET( AIDataPlane, Pick.HexX ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Pick_HexY", focOFFSET( AIDataPlane, Pick.HexY ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint16 Pick_Pid", focOFFSET( AIDataPlane, Pick.Pid ) );
        RegisterObjectProperty( engine, "NpcPlane", "uint Pick_UseItemId", focOFFSET( AIDataPlane, Pick.UseItemId ) );
        RegisterObjectProperty( engine, "NpcPlane", "bool Pick_ToOpen", focOFFSET( AIDataPlane, Pick.ToOpen ) );

        RegisterObjectMethod( engine, "NpcPlane", "NpcPlane@ GetCopy() const", focFUNCTION( BIND_CLASS NpcPlane_GetCopy ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "NpcPlane", "NpcPlane@+ SetChild(NpcPlane& child)", focFUNCTION( BIND_CLASS NpcPlane_SetChild ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "NpcPlane", "NpcPlane@+ GetChild(uint index) const", focFUNCTION( BIND_CLASS NpcPlane_GetChild ), asCALL_CDECL_OBJFIRST );

        // RegisterObjectMethod( engine, "NpcPlane", "uint GetIndex() const", focFUNCTION(BIND_CLASS NpcPlane_GetIndex), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "NpcPlane", "bool Misc_SetScript(string& funcName)", focFUNCTION( BIND_CLASS NpcPlane_Misc_SetScript ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

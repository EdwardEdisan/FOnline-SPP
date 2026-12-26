static void BindData( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // DataRef
    // Reference value
    //

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_SERVER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_SERVER )
    {
        RegisterObjectMethod( engine, "DataRef", "const int& opIndex(uint) const", focFUNCTION( BIND_CLASS DataRef_Index ), asCALL_CDECL_OBJFIRST );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectMethod( engine, "DataRef", "int& opIndex(uint)", focFUNCTION( BIND_CLASS DataRef_Index ), asCALL_CDECL_OBJFIRST );
    }
    #endif

    //
    // DataVal
    // Computed value
    //
    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_SERVER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_SERVER )
    {
        RegisterObjectMethod( engine, "DataVal", "const int opIndex(uint) const", focFUNCTION( BIND_CLASS DataVal_Index ), asCALL_CDECL_OBJFIRST );
    }
    #endif

    //
    // GameVar
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "GameVar@+ GetGlobalVar(uint16 varId)", focFUNCTION( BIND_CLASS Global_GetGlobalVar ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "GameVar@+ GetLocalVar(uint16 varId, uint masterId)", focFUNCTION( BIND_CLASS Global_GetLocalVar ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "GameVar@+ GetUnicumVar(uint16 varId, uint masterId, uint slaveId)", focFUNCTION( BIND_CLASS Global_GetUnicumVar ), asCALL_CDECL );

        RegisterObjectMethod( engine, "GameVar", "int GetValue() const", focMETHOD( GameVar, GetValue ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "int GetMin() const", focMETHOD( GameVar, GetMin ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "int GetMax() const", focMETHOD( GameVar, GetMax ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "bool IsQuest() const", focMETHOD( GameVar, IsQuest ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "uint GetQuestStr() const", focMETHOD( GameVar, GetQuestStr ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opAddAssign(const int)", focMETHODPR( GameVar, operator+=, (const int), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opSubAssign(const int)", focMETHODPR( GameVar, operator-=, (const int), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opMulAssign(const int)", focMETHODPR( GameVar, operator*=, (const int), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opDivAssign(const int)", focMETHODPR( GameVar, operator/=, (const int), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opAssign(const int)", focMETHODPR( GameVar, operator=, (const int), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opAddAssign(const GameVar&)", focMETHODPR( GameVar, operator+=, (const GameVar &), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opSubAssign(const GameVar&)", focMETHODPR( GameVar, operator-=, (const GameVar &), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opMulAssign(const GameVar&)", focMETHODPR( GameVar, operator*=, (const GameVar &), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opDivAssign(const GameVar&)", focMETHODPR( GameVar, operator/=, (const GameVar &), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "GameVar& opAssign(const GameVar&)", focMETHODPR( GameVar, operator=, (const GameVar &), GameVar& ), asCALL_THISCALL );
        RegisterObjectMethod( engine, "GameVar", "int opAdd(const int)", focFUNCTION( GameVarAddInt ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opSub(const int)", focFUNCTION( GameVarSubInt ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opMul(const int)", focFUNCTION( GameVarMulInt ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opDiv(const int)", focFUNCTION( GameVarDivInt ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opAdd(const GameVar&)", focFUNCTION( GameVarAddGameVar ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opSub(const GameVar&)", focFUNCTION( GameVarSubGameVar ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opMul(const GameVar&)", focFUNCTION( GameVarMulGameVar ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opDiv(const GameVar&)", focFUNCTION( GameVarDivGameVar ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "bool opEquals(const int)", focFUNCTION( GameVarEqualInt ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opCmp(const int)", focFUNCTION( GameVarCmpInt ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "bool opEquals(const GameVar&)", focFUNCTION( GameVarEqualGameVar ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "GameVar", "int opCmp(const GameVar&)", focFUNCTION( GameVarCmpGameVar ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

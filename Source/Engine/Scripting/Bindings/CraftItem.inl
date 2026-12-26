static void BindCraftItem( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    //   CraftItem
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "CraftItem@ GetCraftItem(uint num)", focFUNCTION( BIND_CLASS Global_GetCraftItem ), asCALL_CDECL );

        RegisterObjectProperty( engine, "CraftItem", "const uint Num", focOFFSET( CraftItem, Num ) );
        RegisterObjectProperty( engine, "CraftItem", "const string Name", focOFFSET( CraftItem, Name ) );
        RegisterObjectProperty( engine, "CraftItem", "const string Info", focOFFSET( CraftItem, Info ) );
        RegisterObjectProperty( engine, "CraftItem", "const uint Experience", focOFFSET( CraftItem, Experience ) );
        RegisterObjectProperty( engine, "CraftItem", "const string Script", focOFFSET( CraftItem, Script ) );

        RegisterObjectMethod( engine, "CraftItem", "uint GetShowParams(array<uint>@+ nums, array<int>@+ values, array<bool>@+ ors)", focFUNCTION( BIND_CLASS CraftItem_GetShowParams ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CraftItem", "uint GetNeedParams(array<uint>@+ nums, array<int>@+ values, array<bool>@+ ors)", focFUNCTION( BIND_CLASS CraftItem_GetNeedParams ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CraftItem", "uint GetNeedTools(array<uint16>@+ pids, array<uint>@+ values, array<bool>@+ ors)", focFUNCTION( BIND_CLASS CraftItem_GetNeedTools ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CraftItem", "uint GetNeedItems(array<uint16>@+ pids, array<uint>@+ values, array<bool>@+ ors)", focFUNCTION( BIND_CLASS CraftItem_GetNeedItems ), asCALL_CDECL_OBJFIRST );
        RegisterObjectMethod( engine, "CraftItem", "uint GetOutItems(array<uint16>@+ pids, array<uint>@+ values)", focFUNCTION( BIND_CLASS CraftItem_GetOutItems ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

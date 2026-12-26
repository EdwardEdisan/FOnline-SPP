static void BindScenery( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Scenery
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectProperty( engine, "Scenery", "const uint16 ProtoId", focOFFSET( MapObject, ProtoId ) );
        RegisterObjectProperty( engine, "Scenery", "const uint16 HexX", focOFFSET( MapObject, MapX ) );
        RegisterObjectProperty( engine, "Scenery", "const uint16 HexY", focOFFSET( MapObject, MapY ) );

        RegisterObjectMethod( engine, "Scenery", "bool CallSceneryFunction(Critter& cr, int skill, Item@+ item)", focFUNCTION( BIND_CLASS Scen_CallSceneryFunction ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

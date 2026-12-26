static void BindTypes( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Forward registration
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "CraftItem", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "CraftItem", asBEHAVE_ADDREF, "void f()", focMETHOD( CraftItem, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "CraftItem", asBEHAVE_RELEASE, "void f()", focMETHOD( CraftItem, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "Critter", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "Critter", asBEHAVE_ADDREF, "void f()", focMETHOD( Critter, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "Critter", asBEHAVE_RELEASE, "void f()", focMETHOD( Critter, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT)
    if( app == APP_TYPE_CLIENT )
    {
        RegisterObjectType( engine, "CritterCl", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "CritterCl", asBEHAVE_ADDREF, "void f()", focMETHOD( CritterCl, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "CritterCl", asBEHAVE_RELEASE, "void f()", focMETHOD( CritterCl, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_SERVER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "DataRef", 0, asOBJ_REF | asOBJ_NOHANDLE );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_SERVER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "DataVal", 0, asOBJ_REF | asOBJ_NOHANDLE );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "GameVar", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "GameVar", asBEHAVE_ADDREF, "void f()", focMETHOD( GameVar, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "GameVar", asBEHAVE_RELEASE, "void f()", focMETHOD( GameVar, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "Item", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "Item", asBEHAVE_ADDREF, "void f()", focMETHOD( Item, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "Item", asBEHAVE_RELEASE, "void f()", focMETHOD( Item, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT)
    if( app == APP_TYPE_CLIENT )
    {
        RegisterObjectType( engine, "ItemCl", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "ItemCl", asBEHAVE_ADDREF, "void f()", focMETHOD( Item, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "ItemCl", asBEHAVE_RELEASE, "void f()", focMETHOD( Item, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "Location", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "Location", asBEHAVE_ADDREF, "void f()", focMETHOD( Location, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "Location", asBEHAVE_RELEASE, "void f()", focMETHOD( Location, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "Map", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "Map", asBEHAVE_ADDREF, "void f()", focMETHOD( Map, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "Map", asBEHAVE_RELEASE, "void f()", focMETHOD( Map, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_MAPPER)
    if( app == APP_TYPE_MAPPER )
    {
        RegisterObjectType( engine, "MapperMap", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "MapperMap", asBEHAVE_ADDREF, "void f()", focMETHOD( ProtoMap, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "MapperMap", asBEHAVE_RELEASE, "void f()", focMETHOD( ProtoMap, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_MAPPER)
    if( app == APP_TYPE_MAPPER )
    {
        RegisterObjectType( engine, "MapperObject", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "MapperObject", asBEHAVE_ADDREF, "void f()", focMETHOD( MapObject, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "MapperObject", asBEHAVE_RELEASE, "void f()", focMETHOD( MapObject, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "NpcPlane", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "NpcPlane", asBEHAVE_ADDREF, "void f()", focMETHOD( AIDataPlane, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "NpcPlane", asBEHAVE_RELEASE, "void f()", focMETHOD( AIDataPlane, Release ), asCALL_THISCALL );
    }
    #endif

    RegisterObjectType( engine, "ProtoItem", 0, asOBJ_REF );
    RegisterObjectBehaviour( engine, "ProtoItem", asBEHAVE_ADDREF, "void f()", focMETHOD( ProtoItem, AddRef ), asCALL_THISCALL );
    RegisterObjectBehaviour( engine, "ProtoItem", asBEHAVE_RELEASE, "void f()", focMETHOD( ProtoItem, Release ), asCALL_THISCALL );

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "Scenery", 0, asOBJ_REF );
        RegisterObjectBehaviour( engine, "Scenery", asBEHAVE_ADDREF, "void f()", focMETHOD( MapObject, AddRef ), asCALL_THISCALL );
        RegisterObjectBehaviour( engine, "Scenery", asBEHAVE_RELEASE, "void f()", focMETHOD( MapObject, Release ), asCALL_THISCALL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterObjectType( engine, "Synchronizer", focSIZEOF( SyncObject ), asOBJ_VALUE );
        RegisterObjectBehaviour( engine, "Synchronizer", asBEHAVE_CONSTRUCT, "void f()", focFUNCTION( BIND_CLASS Synchronizer_Constructor ), asCALL_CDECL_OBJFIRST );
        RegisterObjectBehaviour( engine, "Synchronizer", asBEHAVE_DESTRUCT, "void f()", focFUNCTION( BIND_CLASS Synchronizer_Destructor ), asCALL_CDECL_OBJFIRST );
    }
    #endif
}

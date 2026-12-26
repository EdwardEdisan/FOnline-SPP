static void BindSynchronization( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Synchronizer
    //

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "void Synchronize()", focFUNCTION( BIND_CLASS Global_Synchronize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void Resynchronize()", focFUNCTION( BIND_CLASS Global_Resynchronize ), asCALL_CDECL );

        RegisterObjectMethod( engine, "Synchronizer", "void Lock()", focMETHOD( SyncObject, Lock ), asCALL_THISCALL );
    }
    #endif
}

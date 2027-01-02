static void BindGlobalProperties( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Global properties
    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        RegisterGlobalProperty( engine, "const int __WorldCombatMode", &WorldCombat::mode );
        RegisterGlobalProperty( engine, "const bool __PrivateWorld", &WorldCombat::solo );
    }
    #endif
    //

    RegisterGlobalProperty( engine, "bool __MapHexagonal", &GameOpt.MapHexagonal );
    RegisterGlobalProperty( engine, "int __MapHexWidth", &GameOpt.MapHexWidth );
    RegisterGlobalProperty( engine, "int __MapHexHeight", &GameOpt.MapHexHeight );
    RegisterGlobalProperty( engine, "int __MapHexLineHeight", &GameOpt.MapHexLineHeight );
    RegisterGlobalProperty( engine, "int __MapTileOffsX", &GameOpt.MapTileOffsX );
    RegisterGlobalProperty( engine, "int __MapTileOffsY", &GameOpt.MapTileOffsY );
    RegisterGlobalProperty( engine, "int __MapRoofOffsX", &GameOpt.MapRoofOffsX );
    RegisterGlobalProperty( engine, "int __MapRoofOffsY", &GameOpt.MapRoofOffsY );
    RegisterGlobalProperty( engine, "int __MapRoofSkipSize", &GameOpt.MapRoofSkipSize );
    RegisterGlobalProperty( engine, "float __MapCameraAngle", &GameOpt.MapCameraAngle );
    RegisterGlobalProperty( engine, "bool __MapSmoothPath", &GameOpt.MapSmoothPath );
    RegisterGlobalProperty( engine, "string __MapDataPrefix", &GameOpt.MapDataPrefix );

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT)
    if( app == APP_TYPE_CLIENT )
    {
        RegisterGlobalFunction( engine, "bool get___ConsoleActive()", focFUNCTION( BIND_CLASS Global_get___ConsoleActive ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool get___WorldmapActive()", focFUNCTION( BIND_CLASS Global_get___WorldmapActive ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool get___WorldmapWait()", focFUNCTION( BIND_CLASS Global_get___WorldmapWait ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "float get___WorldmapZoom()", focFUNCTION( BIND_CLASS Global_get___WorldmapZoom ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int get___WorldmapOffsetX()", focFUNCTION( BIND_CLASS Global_get___WorldmapOffsetX ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int get___WorldmapOffsetY()", focFUNCTION( BIND_CLASS Global_get___WorldmapOffsetY ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int get___WorldmapGroupCurX()", focFUNCTION( BIND_CLASS Global_get___WorldmapGroupCurX ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int get___WorldmapGroupCurY()", focFUNCTION( BIND_CLASS Global_get___WorldmapGroupCurY ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int get___WorldmapGroupToX()", focFUNCTION( BIND_CLASS Global_get___WorldmapGroupToX ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int get___WorldmapGroupToY()", focFUNCTION( BIND_CLASS Global_get___WorldmapGroupToY ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "float get___WorldmapGroupSpeed()", focFUNCTION( BIND_CLASS Global_get___WorldmapGroupSpeed ), asCALL_CDECL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_MAPPER)
    if( app == APP_TYPE_MAPPER )
    {
        RegisterGlobalProperty( engine, "string __ClientPath", &GameOpt.ClientPath );
        RegisterGlobalProperty( engine, "string __ServerPath", &GameOpt.ServerPath );
        RegisterGlobalProperty( engine, "bool __ShowCorners", &GameOpt.ShowCorners );
        RegisterGlobalProperty( engine, "bool __ShowSpriteCuts", &GameOpt.ShowSpriteCuts );
        RegisterGlobalProperty( engine, "bool __ShowDrawOrder", &GameOpt.ShowDrawOrder );
        RegisterGlobalProperty( engine, "bool __SplitTilesCollection", &GameOpt.SplitTilesCollection );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_MAPPER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_MAPPER )
    {
        RegisterGlobalProperty( engine, "bool __Quit", &GameOpt.Quit );
        RegisterGlobalProperty( engine, "bool __OpenGLRendering", &GameOpt.OpenGLRendering );
        RegisterGlobalProperty( engine, "bool __OpenGLDebug", &GameOpt.OpenGLDebug );
        RegisterGlobalProperty( engine, "bool __AssimpLogging", &GameOpt.AssimpLogging );
        RegisterGlobalProperty( engine, "int __MouseX", &GameOpt.MouseX );
        RegisterGlobalProperty( engine, "int __MouseY", &GameOpt.MouseY );
        RegisterGlobalProperty( engine, "uint8 __RoofAlpha", &GameOpt.RoofAlpha );
        RegisterGlobalProperty( engine, "uint8 __WallAlpha", &GameOptExt.WallAlpha );
        RegisterGlobalProperty( engine, "bool __HideCursor", &GameOpt.HideCursor );
        RegisterGlobalProperty( engine, "const int __ScreenWidth", &GameOpt.ScreenWidth );
        RegisterGlobalProperty( engine, "const int __ScreenHeight", &GameOpt.ScreenHeight );
        RegisterGlobalProperty( engine, "const int __MultiSampling", &GameOpt.MultiSampling );
        RegisterGlobalProperty( engine, "bool __DisableLMenu", &GameOpt.DisableLMenu );
        RegisterGlobalProperty( engine, "bool __DisableMouseEvents", &GameOpt.DisableMouseEvents );
        RegisterGlobalProperty( engine, "bool __DisableKeyboardEvents", &GameOpt.DisableKeyboardEvents );
        RegisterGlobalProperty( engine, "bool __HidePassword", &GameOpt.HidePassword );
        RegisterGlobalProperty( engine, "string __PlayerOffAppendix", &GameOpt.PlayerOffAppendix );
        RegisterGlobalProperty( engine, "uint __DamageHitDelay", &GameOpt.DamageHitDelay );
        RegisterGlobalProperty( engine, "int __CombatMessagesType", &GameOpt.CombatMessagesType );
        RegisterGlobalProperty( engine, "bool __ShowTile", &GameOpt.ShowTile );
        RegisterGlobalProperty( engine, "bool __ShowRoof", &GameOpt.ShowRoof );
        RegisterGlobalProperty( engine, "bool __ShowItem", &GameOpt.ShowItem );
        RegisterGlobalProperty( engine, "bool __ShowScen", &GameOpt.ShowScen );
        RegisterGlobalProperty( engine, "bool __ShowWall", &GameOpt.ShowWall );
        RegisterGlobalProperty( engine, "bool __ShowCrit", &GameOpt.ShowCrit );
        RegisterGlobalProperty( engine, "bool __ShowFast", &GameOpt.ShowFast );
        RegisterGlobalProperty( engine, "bool __ShowPlayerNames", &GameOpt.ShowPlayerNames );
        RegisterGlobalProperty( engine, "bool __ShowNpcNames", &GameOpt.ShowNpcNames );
        RegisterGlobalProperty( engine, "bool __ShowCritId", &GameOpt.ShowCritId );
        RegisterGlobalProperty( engine, "bool __ScrollKeybLeft", &GameOpt.ScrollKeybLeft );
        RegisterGlobalProperty( engine, "bool __ScrollKeybRight", &GameOpt.ScrollKeybRight );
        RegisterGlobalProperty( engine, "bool __ScrollKeybUp", &GameOpt.ScrollKeybUp );
        RegisterGlobalProperty( engine, "bool __ScrollKeybDown", &GameOpt.ScrollKeybDown );
        RegisterGlobalProperty( engine, "bool __ScrollMouseLeft", &GameOpt.ScrollMouseLeft );
        RegisterGlobalProperty( engine, "bool __ScrollMouseRight", &GameOpt.ScrollMouseRight );
        RegisterGlobalProperty( engine, "bool __ScrollMouseUp", &GameOpt.ScrollMouseUp );
        RegisterGlobalProperty( engine, "bool __ScrollMouseDown", &GameOpt.ScrollMouseDown );
        RegisterGlobalProperty( engine, "bool __ShowGroups", &GameOpt.ShowGroups );
        RegisterGlobalProperty( engine, "bool __HelpInfo", &GameOpt.HelpInfo );
        RegisterGlobalProperty( engine, "bool __FullScr", &GameOpt.FullScreen );
        RegisterGlobalProperty( engine, "bool __VSync", &GameOpt.VSync );
        RegisterGlobalProperty( engine, "int __FlushVal", &GameOpt.FlushVal );
        RegisterGlobalProperty( engine, "int __BaseTex", &GameOpt.BaseTexture );
        RegisterGlobalProperty( engine, "int __Light", &GameOpt.Light );
        RegisterGlobalProperty( engine, "uint __ScrollDelay", &GameOpt.ScrollDelay );
        RegisterGlobalProperty( engine, "int __ScrollStep", &GameOpt.ScrollStep );
        RegisterGlobalProperty( engine, "bool __MouseScroll", &GameOpt.MouseScroll );
        RegisterGlobalProperty( engine, "bool __ScrollCheck", &GameOpt.ScrollCheck );
        RegisterGlobalProperty( engine, "string __DataPath", &GameOpt.DataPath );
        RegisterGlobalProperty( engine, "string __Host", &GameOpt.Host );
        RegisterGlobalProperty( engine, "uint __Port", &GameOpt.Port );
        RegisterGlobalProperty( engine, "uint __ProxyType", &GameOpt.ProxyType );
        RegisterGlobalProperty( engine, "string __ProxyHost", &GameOpt.ProxyHost );
        RegisterGlobalProperty( engine, "uint __ProxyPort", &GameOpt.ProxyPort );
        RegisterGlobalProperty( engine, "string __ProxyUser", &GameOpt.ProxyUser );
        RegisterGlobalProperty( engine, "string __ProxyPass", &GameOpt.ProxyPass );
        RegisterGlobalProperty( engine, "string __Name", &GameOpt.Name );
        RegisterGlobalProperty( engine, "uint __TextDelay", &GameOpt.TextDelay );
        RegisterGlobalProperty( engine, "bool __AlwaysOnTop", &GameOpt.AlwaysOnTop );
        RegisterGlobalProperty( engine, "int __FixedFPS", &GameOpt.FixedFPS );
        RegisterGlobalProperty( engine, "uint __FPS", &GameOpt.FPS );
        RegisterGlobalProperty( engine, "uint __PingPeriod", &GameOpt.PingPeriod );
        RegisterGlobalProperty( engine, "uint __Ping", &GameOpt.Ping );
        RegisterGlobalProperty( engine, "bool __MsgboxInvert", &GameOpt.MsgboxInvert );
        RegisterGlobalProperty( engine, "uint8 __DefaultCombatMode", &GameOpt.DefaultCombatMode );
        RegisterGlobalProperty( engine, "bool __MessNotify", &GameOpt.MessNotify );
        RegisterGlobalProperty( engine, "bool __SoundNotify", &GameOpt.SoundNotify );
        RegisterGlobalProperty( engine, "int __IndicatorType", &GameOpt.IndicatorType );
        RegisterGlobalProperty( engine, "uint __DoubleClickTime", &GameOpt.DoubleClickTime );
        RegisterGlobalProperty( engine, "int __RunModMul", &GameOpt.RunModMul );
        RegisterGlobalProperty( engine, "int __RunModDiv", &GameOpt.RunModDiv );
        RegisterGlobalProperty( engine, "int __RunModAdd", &GameOpt.RunModAdd );
        RegisterGlobalProperty( engine, "uint __Animation3dSmoothTime", &GameOpt.Animation3dSmoothTime );
        RegisterGlobalProperty( engine, "uint __Animation3dFPS", &GameOpt.Animation3dFPS );
        RegisterGlobalProperty( engine, "bool __MapZooming", &GameOpt.MapZooming );
        RegisterGlobalProperty( engine, "float __SpritesZoom", &GameOpt.SpritesZoom );
        RegisterGlobalProperty( engine, "float __SpritesZoomMin", &GameOpt.SpritesZoomMin );
        RegisterGlobalProperty( engine, "float __SpritesZoomMax", &GameOpt.SpritesZoomMax );
        RegisterGlobalProperty( engine, "float __EffectValue0", &GameOpt.EffectValues[0] );
        RegisterGlobalProperty( engine, "float __EffectValue1", &GameOpt.EffectValues[1] );
        RegisterGlobalProperty( engine, "float __EffectValue2", &GameOpt.EffectValues[2] );
        RegisterGlobalProperty( engine, "float __EffectValue3", &GameOpt.EffectValues[3] );
        RegisterGlobalProperty( engine, "float __EffectValue4", &GameOpt.EffectValues[4] );
        RegisterGlobalProperty( engine, "float __EffectValue5", &GameOpt.EffectValues[5] );
        RegisterGlobalProperty( engine, "float __EffectValue6", &GameOpt.EffectValues[6] );
        RegisterGlobalProperty( engine, "float __EffectValue7", &GameOpt.EffectValues[7] );
        RegisterGlobalProperty( engine, "float __EffectValue8", &GameOpt.EffectValues[8] );
        RegisterGlobalProperty( engine, "float __EffectValue9", &GameOpt.EffectValues[9] );
        RegisterGlobalProperty( engine, "bool __AlwaysRun", &GameOpt.AlwaysRun );
        RegisterGlobalProperty( engine, "uint __AlwaysRunMoveDist", &GameOpt.AlwaysRunMoveDist );
        RegisterGlobalProperty( engine, "uint __AlwaysRunUseDist", &GameOpt.AlwaysRunUseDist );
        RegisterGlobalProperty( engine, "uint __CritterFidgetTime", &GameOpt.CritterFidgetTime );
        RegisterGlobalProperty( engine, "uint __Anim2CombatBegin", &GameOpt.Anim2CombatBegin );
        RegisterGlobalProperty( engine, "uint __Anim2CombatIdle", &GameOpt.Anim2CombatIdle );
        RegisterGlobalProperty( engine, "uint __Anim2CombatEnd", &GameOpt.Anim2CombatEnd );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_SERVER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_SERVER )
    {
        RegisterGlobalProperty( engine, "const uint16 __Year", &GameOpt.Year );
        RegisterGlobalProperty( engine, "const uint16 __Month", &GameOpt.Month );
        RegisterGlobalProperty( engine, "const uint16 __Day", &GameOpt.Day );
        RegisterGlobalProperty( engine, "const uint16 __Hour", &GameOpt.Hour );
        RegisterGlobalProperty( engine, "const uint16 __Minute", &GameOpt.Minute );
        RegisterGlobalProperty( engine, "const uint16 __Second", &GameOpt.Second );
        uint16* multiplier = &GameOpt.TimeMultiplier;
        #if defined (BIND_SERVER)
        if( app == APP_TYPE_SERVER && WorldCombat::solo ) multiplier = &WorldTime::scriptRate;
        #endif
        RegisterGlobalProperty( engine, "const uint16 __TimeMultiplier", multiplier );
        RegisterGlobalProperty( engine, "const uint __FullSecond", &GameOpt.FullSecond );

        RegisterGlobalProperty( engine, "bool __DisableTcpNagle", &GameOpt.DisableTcpNagle );
        RegisterGlobalProperty( engine, "bool __DisableZlibCompression", &GameOpt.DisableZlibCompression );
        RegisterGlobalProperty( engine, "uint __FloodSize", &GameOpt.FloodSize );
        RegisterGlobalProperty( engine, "bool __NoAnswerShuffle", &GameOpt.NoAnswerShuffle );
        RegisterGlobalProperty( engine, "bool __DialogDemandRecheck", &GameOpt.DialogDemandRecheck );
        RegisterGlobalProperty( engine, "uint __FixBoyDefaultExperience", &GameOpt.FixBoyDefaultExperience );
        RegisterGlobalProperty( engine, "uint __SneakDivider", &GameOpt.SneakDivider );
        RegisterGlobalProperty( engine, "uint __LevelCap", &GameOpt.LevelCap );
        RegisterGlobalProperty( engine, "bool __LevelCapAddExperience", &GameOpt.LevelCapAddExperience );
        RegisterGlobalProperty( engine, "uint __LookNormal", &GameOpt.LookNormal );
        RegisterGlobalProperty( engine, "uint __LookMinimum", &GameOpt.LookMinimum );
        RegisterGlobalProperty( engine, "uint __WorldmapMaxGroupCount", &GameOpt.WorldmapMaxGroupCount );
        RegisterGlobalProperty( engine, "uint __CritterIdleTick", &GameOpt.CritterIdleTick );
        RegisterGlobalProperty( engine, "uint __TurnBasedTick", &GameOpt.TurnBasedTick );
        RegisterGlobalProperty( engine, "int __DeadHitPoints", &GameOpt.DeadHitPoints );
        RegisterGlobalProperty( engine, "uint __Breaktime", &GameOpt.Breaktime );
        RegisterGlobalProperty( engine, "uint __TimeoutTransfer", &GameOpt.TimeoutTransfer );
        RegisterGlobalProperty( engine, "uint __TimeoutBattle", &GameOpt.TimeoutBattle );
        RegisterGlobalProperty( engine, "uint __ApRegeneration", &GameOpt.ApRegeneration );
        RegisterGlobalProperty( engine, "uint __RtApCostCritterWalk", &GameOpt.RtApCostCritterWalk );
        RegisterGlobalProperty( engine, "uint __RtApCostCritterRun", &GameOpt.RtApCostCritterRun );
        RegisterGlobalProperty( engine, "uint __RtApCostMoveItemContainer", &GameOpt.RtApCostMoveItemContainer );
        RegisterGlobalProperty( engine, "uint __RtApCostMoveItemInventory", &GameOpt.RtApCostMoveItemInventory );
        RegisterGlobalProperty( engine, "uint __RtApCostPickItem", &GameOpt.RtApCostPickItem );
        RegisterGlobalProperty( engine, "uint __RtApCostDropItem", &GameOpt.RtApCostDropItem );
        RegisterGlobalProperty( engine, "uint __RtApCostReloadWeapon", &GameOpt.RtApCostReloadWeapon );
        RegisterGlobalProperty( engine, "uint __RtApCostPickCritter", &GameOpt.RtApCostPickCritter );
        RegisterGlobalProperty( engine, "uint __RtApCostUseItem", &GameOpt.RtApCostUseItem );
        RegisterGlobalProperty( engine, "uint __RtApCostUseSkill", &GameOpt.RtApCostUseSkill );
        RegisterGlobalProperty( engine, "bool __RtAlwaysRun", &GameOpt.RtAlwaysRun );
        RegisterGlobalProperty( engine, "uint __TbApCostCritterMove", &GameOpt.TbApCostCritterMove );
        RegisterGlobalProperty( engine, "uint __TbApCostMoveItemContainer", &GameOpt.TbApCostMoveItemContainer );
        RegisterGlobalProperty( engine, "uint __TbApCostMoveItemInventory", &GameOpt.TbApCostMoveItemInventory );
        RegisterGlobalProperty( engine, "uint __TbApCostPickItem", &GameOpt.TbApCostPickItem );
        RegisterGlobalProperty( engine, "uint __TbApCostDropItem", &GameOpt.TbApCostDropItem );
        RegisterGlobalProperty( engine, "uint __TbApCostReloadWeapon", &GameOpt.TbApCostReloadWeapon );
        RegisterGlobalProperty( engine, "uint __TbApCostPickCritter", &GameOpt.TbApCostPickCritter );
        RegisterGlobalProperty( engine, "uint __TbApCostUseItem", &GameOpt.TbApCostUseItem );
        RegisterGlobalProperty( engine, "uint __TbApCostUseSkill", &GameOpt.TbApCostUseSkill );
        RegisterGlobalProperty( engine, "uint __ApCostAimEyes", &GameOpt.ApCostAimEyes );
        RegisterGlobalProperty( engine, "uint __ApCostAimHead", &GameOpt.ApCostAimHead );
        RegisterGlobalProperty( engine, "uint __ApCostAimGroin", &GameOpt.ApCostAimGroin );
        RegisterGlobalProperty( engine, "uint __ApCostAimTorso", &GameOpt.ApCostAimTorso );
        RegisterGlobalProperty( engine, "uint __ApCostAimArms", &GameOpt.ApCostAimArms );
        RegisterGlobalProperty( engine, "uint __ApCostAimLegs", &GameOpt.ApCostAimLegs );
        RegisterGlobalProperty( engine, "bool __TbAlwaysRun", &GameOpt.TbAlwaysRun );
        RegisterGlobalProperty( engine, "bool __RunOnCombat", &GameOpt.RunOnCombat );
        RegisterGlobalProperty( engine, "bool __RunOnTransfer", &GameOpt.RunOnTransfer );
        RegisterGlobalProperty( engine, "uint __GlobalMapWidth", &GameOpt.GlobalMapWidth );
        RegisterGlobalProperty( engine, "uint __GlobalMapHeight", &GameOpt.GlobalMapHeight );
        RegisterGlobalProperty( engine, "uint __GlobalMapZoneLength", &GameOpt.GlobalMapZoneLength );
        RegisterGlobalProperty( engine, "uint __GlobalMapMoveTime", &GameOpt.GlobalMapMoveTime );
        RegisterGlobalProperty( engine, "uint __BagRefreshTime", &GameOpt.BagRefreshTime );
        RegisterGlobalProperty( engine, "uint __AttackAnimationsMinDist", &GameOpt.AttackAnimationsMinDist );
        RegisterGlobalProperty( engine, "uint __WisperDist", &GameOpt.WhisperDist );
        RegisterGlobalProperty( engine, "uint __ShoutDist", &GameOpt.ShoutDist );
        RegisterGlobalProperty( engine, "int __LookChecks", &GameOpt.LookChecks );
        RegisterGlobalProperty( engine, "uint __LookDir0", &GameOpt.LookDir[0] );
        RegisterGlobalProperty( engine, "uint __LookDir1", &GameOpt.LookDir[1] );
        RegisterGlobalProperty( engine, "uint __LookDir2", &GameOpt.LookDir[2] );
        RegisterGlobalProperty( engine, "uint __LookDir3", &GameOpt.LookDir[3] );
        RegisterGlobalProperty( engine, "uint __LookDir4", &GameOpt.LookDir[4] );
        RegisterGlobalProperty( engine, "uint __LookSneakDir0", &GameOpt.LookSneakDir[0] );
        RegisterGlobalProperty( engine, "uint __LookSneakDir1", &GameOpt.LookSneakDir[1] );
        RegisterGlobalProperty( engine, "uint __LookSneakDir2", &GameOpt.LookSneakDir[2] );
        RegisterGlobalProperty( engine, "uint __LookSneakDir3", &GameOpt.LookSneakDir[3] );
        RegisterGlobalProperty( engine, "uint __LookSneakDir4", &GameOpt.LookSneakDir[4] );
        RegisterGlobalProperty( engine, "uint __LookWeight", &GameOpt.LookWeight );
        RegisterGlobalProperty( engine, "bool __CustomItemCost", &GameOpt.CustomItemCost );
        RegisterGlobalProperty( engine, "uint __RegistrationTimeout", &GameOpt.RegistrationTimeout );
        RegisterGlobalProperty( engine, "uint __AccountPlayTime", &GameOpt.AccountPlayTime );
        RegisterGlobalProperty( engine, "bool __LoggingVars", &GameOpt.LoggingVars );
        RegisterGlobalProperty( engine, "uint __ScriptRunSuspendTimeout", &GameOpt.ScriptRunSuspendTimeout );
        RegisterGlobalProperty( engine, "uint __ScriptRunMessageTimeout", &GameOpt.ScriptRunMessageTimeout );
        RegisterGlobalProperty( engine, "uint __TalkDistance", &GameOpt.TalkDistance );
        RegisterGlobalProperty( engine, "uint __NpcMaxTalkers", &GameOpt.NpcMaxTalkers );
        RegisterGlobalProperty( engine, "uint __MinNameLength", &GameOpt.MinNameLength );
        RegisterGlobalProperty( engine, "uint __MaxNameLength", &GameOpt.MaxNameLength );
        RegisterGlobalProperty( engine, "uint __DlgTalkMinTime", &GameOpt.DlgTalkMinTime );
        RegisterGlobalProperty( engine, "uint __DlgBarterMinTime", &GameOpt.DlgBarterMinTime );
        RegisterGlobalProperty( engine, "uint __MinimumOfflineTime", &GameOpt.MinimumOfflineTime );

        RegisterGlobalProperty( engine, "int __StartSpecialPoints", &GameOpt.StartSpecialPoints );
        RegisterGlobalProperty( engine, "int __StartTagSkillPoints", &GameOpt.StartTagSkillPoints );
        RegisterGlobalProperty( engine, "int __SkillMaxValue", &GameOpt.SkillMaxValue );
        RegisterGlobalProperty( engine, "int __SkillModAdd2", &GameOpt.SkillModAdd2 );
        RegisterGlobalProperty( engine, "int __SkillModAdd3", &GameOpt.SkillModAdd3 );
        RegisterGlobalProperty( engine, "int __SkillModAdd4", &GameOpt.SkillModAdd4 );
        RegisterGlobalProperty( engine, "int __SkillModAdd5", &GameOpt.SkillModAdd5 );
        RegisterGlobalProperty( engine, "int __SkillModAdd6", &GameOpt.SkillModAdd6 );

        RegisterGlobalProperty( engine, "bool __AbsoluteOffsets", &GameOpt.AbsoluteOffsets );
        RegisterGlobalProperty( engine, "uint __SkillBegin", &GameOpt.SkillBegin );
        RegisterGlobalProperty( engine, "uint __SkillEnd", &GameOpt.SkillEnd );
        RegisterGlobalProperty( engine, "uint __TimeoutBegin", &GameOpt.TimeoutBegin );
        RegisterGlobalProperty( engine, "uint __TimeoutEnd", &GameOpt.TimeoutEnd );
        RegisterGlobalProperty( engine, "uint __KillBegin", &GameOpt.KillBegin );
        RegisterGlobalProperty( engine, "uint __KillEnd", &GameOpt.KillEnd );
        RegisterGlobalProperty( engine, "uint __PerkBegin", &GameOpt.PerkBegin );
        RegisterGlobalProperty( engine, "uint __PerkEnd", &GameOpt.PerkEnd );
        RegisterGlobalProperty( engine, "uint __AddictionBegin", &GameOpt.AddictionBegin );
        RegisterGlobalProperty( engine, "uint __AddictionEnd", &GameOpt.AddictionEnd );
        RegisterGlobalProperty( engine, "uint __KarmaBegin", &GameOpt.KarmaBegin );
        RegisterGlobalProperty( engine, "uint __KarmaEnd", &GameOpt.KarmaEnd );
        RegisterGlobalProperty( engine, "uint __DamageBegin", &GameOpt.DamageBegin );
        RegisterGlobalProperty( engine, "uint __DamageEnd", &GameOpt.DamageEnd );
        RegisterGlobalProperty( engine, "uint __TraitBegin", &GameOpt.TraitBegin );
        RegisterGlobalProperty( engine, "uint __TraitEnd", &GameOpt.TraitEnd );
        RegisterGlobalProperty( engine, "uint __ReputationBegin", &GameOpt.ReputationBegin );
		RegisterGlobalProperty( engine, "uint __ReputationEnd", &GameOpt.ReputationEnd);
		//RegisterGlobalProperty( engine, "uint __NightTimeSightMalus", &GameOptExt.NightTimeSightMalus);

		RegisterGlobalProperty( engine, "int __ReputationLoved", &GameOpt.ReputationLoved );
        RegisterGlobalProperty( engine, "int __ReputationLiked", &GameOpt.ReputationLiked );
        RegisterGlobalProperty( engine, "int __ReputationAccepted", &GameOpt.ReputationAccepted );
        RegisterGlobalProperty( engine, "int __ReputationNeutral", &GameOpt.ReputationNeutral );
        RegisterGlobalProperty( engine, "int __ReputationAntipathy", &GameOpt.ReputationAntipathy );
        RegisterGlobalProperty( engine, "int __ReputationHated", &GameOpt.ReputationHated );
	}
    #endif
}

static void BindGlobalFunctions( [[maybe_unused]] asIScriptEngine* engine, [[maybe_unused]] const uint8& app )
{
    //
    // Global functions
    //

    RegisterGlobalFunction( engine, "int Random(int minimum, int maximum)", asFUNCTION( Random ), asCALL_CDECL );

    RegisterGlobalFunction( engine, "void Log(const string&in text)", focFUNCTION( BIND_CLASS Global_Log ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "string@ GetLastError()", focFUNCTION( BIND_CLASS Global_GetLastError ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "ProtoItem@+ GetProtoItem(uint16 protoId)", focFUNCTION( BIND_CLASS Global_GetProtoItem ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "bool StrToInt(string@+ text, int& result)", focFUNCTION( BIND_CLASS Global_StrToInt ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "bool StrToFloat(string@+ text, float& result)", focFUNCTION( BIND_CLASS Global_StrToFloat ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "uint GetDistantion(uint16 hexX1, uint16 hexY1, uint16 hexX2, uint16 hexY2)", focFUNCTION( BIND_CLASS Global_GetDistantion ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "uint8 GetDirection(uint16 fromHexX, uint16 fromHexY, uint16 toHexX, uint16 toHexY)", focFUNCTION( BIND_CLASS Global_GetDirection ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "uint8 GetOffsetDir(uint16 fromHexX, uint16 fromHexY, uint16 toHexX, uint16 toHexY, float offset)", focFUNCTION( BIND_CLASS Global_GetOffsetDir ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "uint GetTick()", focFUNCTION( BIND_CLASS Global_GetTick ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "uint GetAngelScriptProperty(int property)", focFUNCTION( BIND_CLASS Global_GetAngelScriptProperty ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "void SetAngelScriptProperty(int property, uint value)", focFUNCTION( BIND_CLASS Global_SetAngelScriptProperty ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "uint GetStrHash(string@+ str)", focFUNCTION( BIND_CLASS Global_GetStrHash ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "bool LoadDataFile(string& dataFileName)", focFUNCTION( BIND_CLASS Global_LoadDataFile ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "int GetConstantValue(int constCollection, string@+ name)", focFUNCTION( BIND_CLASS Global_GetConstantValue ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "string@ GetConstantName(int constCollection, int value)", focFUNCTION( BIND_CLASS Global_GetConstantName ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "void AddConstant(int constCollection, string@+ name, int value)", focFUNCTION( BIND_CLASS Global_AddConstant ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "bool LoadConstants(int constCollection, string@+ fileName, int pathType)", focFUNCTION( BIND_CLASS Global_LoadConstants ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "void AllowSlot(uint8 index, string& slotName)", focFUNCTION( BIND_CLASS Global_AllowSlot ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "uint DecodeUTF8(const string& text, uint& length)", focFUNCTION( BIND_CLASS Global_DecodeUTF8 ), asCALL_CDECL );
    RegisterGlobalFunction( engine, "string@ EncodeUTF8(uint ucs)", focFUNCTION( BIND_CLASS Global_EncodeUTF8 ), asCALL_CDECL );

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT)
    if( app == APP_TYPE_CLIENT )
    {
        RegisterGlobalFunction( engine, "uint GetPathLength(CritterCl& cr, uint16 toHx, uint16 toHy, uint cut)", focFUNCTION( BIND_CLASS Global_GetPathLengthCr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void FlushScreen(uint fromColor, uint toColor, uint timeMs)", focFUNCTION( BIND_CLASS Global_FlushScreen ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void QuakeScreen(uint noise, uint timeMs)", focFUNCTION( BIND_CLASS Global_QuakeScreen ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool PlaySound(string& soundName)", focFUNCTION( BIND_CLASS Global_PlaySound ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool PlaySound(uint8 soundType, uint8 soundTypeExt, uint8 soundId, uint8 soundIdExt)", focFUNCTION( BIND_CLASS Global_PlaySoundType ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool PlayMusic(string& musicName, uint pos, uint repeat)", focFUNCTION( BIND_CLASS Global_PlayMusic ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void PlayVideo(string& videoName, bool canStop)", focFUNCTION( BIND_CLASS Global_PlayVideo ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsTurnBased()", focFUNCTION( BIND_CLASS Global_IsTurnBased ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetTurnBasedTime()", focFUNCTION( BIND_CLASS Global_GetTurnBasedTime ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint16 GetCurrentMapPid()", focFUNCTION( BIND_CLASS Global_GetCurrentMapPid ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMessageFilters(int[]@+ filters)", focFUNCTION( BIND_CLASS Global_GetMessageFilters ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetMessageFilters(int[]@+ filters)", focFUNCTION( BIND_CLASS Global_SetMessageFilters ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void Message(const string&in text, int type)", focFUNCTION( BIND_CLASS Global_MessageType ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void Message(int textMsg, uint strNum, int type)", focFUNCTION( BIND_CLASS Global_MessageMsgType ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetMsgStr(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetMsgStr(int textMsg, uint strNum, uint skipCount)", focFUNCTION( BIND_CLASS Global_GetMsgStrSkip ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMsgStrNumUpper(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStrNumUpper ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMsgStrNumLower(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStrNumLower ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMsgStrCount(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStrCount ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsMsgStr(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_IsMsgStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ ReplaceText(const string& text, const string& replace, const string& str)", focFUNCTION( BIND_CLASS Global_ReplaceTextStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ ReplaceText(const string& text, const string& replace, int i)", focFUNCTION( BIND_CLASS Global_ReplaceTextInt ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ FormatTags(const string& text, const string@+ lexems)", focFUNCTION( BIND_CLASS Global_FormatTags ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetSomeValue(int var)", focFUNCTION( BIND_CLASS Global_GetSomeValue ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveScreen(uint16 hexX, uint16 hexY, uint speed)", focFUNCTION( BIND_CLASS Global_MoveScreen ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void LockScreenScroll(CritterCl@+ cr)", focFUNCTION( BIND_CLASS Global_LockScreenScroll ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetFog(uint16 zoneX, uint16 zoneY)", focFUNCTION( BIND_CLASS Global_GetFog ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void RefreshItemsCollection(int collection)", focFUNCTION( BIND_CLASS Global_RefreshItemsCollection ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetScroll(int scrollElement)", focFUNCTION( BIND_CLASS Global_GetScroll ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetScroll(int scrollElement, int value)", focFUNCTION( BIND_CLASS Global_SetScroll ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetDayTime(uint dayPart)", focFUNCTION( BIND_CLASS Global_GetDayTime ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void GetDayColor(uint dayPart, uint8& r, uint8& g, uint8& b)", focFUNCTION( BIND_CLASS Global_GetDayColor ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void RunServerScript(string& funcName, int p0, int p1, int p2, string@+ p3, int[]@+ p4)", focFUNCTION( BIND_CLASS Global_RunServerScript ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void RunServerScriptUnsafe(string& funcName, int p0, int p1, int p2, string@+ p3, int[]@+ p4)", focFUNCTION( BIND_CLASS Global_RunServerScriptUnsafe ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint LoadSprite(string& name, int pathIndex)", focFUNCTION( BIND_CLASS Global_LoadSprite ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint LoadSprite(uint nameHash, uint8 dir)", focFUNCTION( BIND_CLASS Global_LoadSpriteHash ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetSpriteWidth(uint sprId, int sprIndex)", focFUNCTION( BIND_CLASS Global_GetSpriteWidth ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetSpriteHeight(uint sprId, int sprIndex)", focFUNCTION( BIND_CLASS Global_GetSpriteHeight ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetSpriteCount(uint sprId)", focFUNCTION( BIND_CLASS Global_GetSpriteCount ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void GetTextInfo(string& text, int w, int h, int font, int flags, int& tw, int& th, int& lines)", focFUNCTION( BIND_CLASS Global_GetTextInfo ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, uint color)", focFUNCTION( BIND_CLASS Global_DrawSprite ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, uint color, bool applyOffsets)", focFUNCTION( BIND_CLASS Global_DrawSpriteOffs ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, int w, int h, bool scratch, bool center, uint color)", focFUNCTION( BIND_CLASS Global_DrawSpriteSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, int w, int h, bool scratch, bool center, uint color, bool applyOffsets)", focFUNCTION( BIND_CLASS Global_DrawSpriteSizeOffs ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSpritePattern(uint sprId, int sprIndex, int x, int y, int w, int h, int sprWidth, int sprHeight, uint color)", focFUNCTION( BIND_CLASS Global_DrawSpritePattern ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawText(const string&in text, int x, int y, int w, int h, uint color, int font, int flags)", focFUNCTION( BIND_CLASS Global_DrawText ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawPrimitive(int primitiveType, int[]& data)", focFUNCTION( BIND_CLASS Global_DrawPrimitive ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawMapSprite(uint16 hx, uint16 hy, uint16 effectPid, uint sprId, int sprIndex, int offsX, int offsY)", focFUNCTION( BIND_CLASS Global_DrawMapSprite ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawCritter2d(uint crType, uint anim1, uint anim2, uint8 dir, int l, int t, int r, int b, bool scratch, bool center, uint color)", focFUNCTION( BIND_CLASS Global_DrawCritter2d ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawCritter3d(uint instance, uint crType, uint anim1, uint anim2, int[]@+ layers, float[]@+ position, uint color)", focFUNCTION( BIND_CLASS Global_DrawCritter3d ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void ShowScreen(int screen, int p0, int p1, int p2)", focFUNCTION( BIND_CLASS Global_ShowScreen ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void HideScreen(int screen, int p0, int p1, int p2)", focFUNCTION( BIND_CLASS Global_HideScreen ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void GetHardcodedScreenPos(int screen, int& x, int& y)", focFUNCTION( BIND_CLASS Global_GetHardcodedScreenPos ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawHardcodedScreen(int screen)", focFUNCTION( BIND_CLASS Global_DrawHardcodedScreen ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetHexPos(uint16 hx, uint16 hy, int& x, int& y)", focFUNCTION( BIND_CLASS Global_GetHexPos ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetMonitorHex(int x, int y, uint16& hx, uint16& hy, bool ignoreInterface = false)", focFUNCTION( BIND_CLASS Global_GetMonitorHex ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint16 GetMapWidth()", focFUNCTION( BIND_CLASS Global_GetMapWidth ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint16 GetMapHeight()", focFUNCTION( BIND_CLASS Global_GetMapHeight ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetCurrentCursor()", focFUNCTION( BIND_CLASS Global_GetCurrentCursor ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetLastCursor()", focFUNCTION( BIND_CLASS Global_GetLastCursor ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void ChangeCursor(int cursor)", focFUNCTION( BIND_CLASS Global_ChangeCursor ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveHexByDir(uint16& hexX, uint16& hexY, uint8 dir, uint steps)", focFUNCTION( BIND_CLASS Global_MoveHexByDir ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool AppendIfaceIni(string& iniName)", focFUNCTION( BIND_CLASS Global_AppendIfaceIni ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetIfaceIniStr(string& key)", focFUNCTION( BIND_CLASS Global_GetIfaceIniStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool Load3dFile(string& fileName, int pathType)", focFUNCTION( BIND_CLASS Global_Load3dFile ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void WaitPing()", focFUNCTION( BIND_CLASS Global_WaitPing ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool LoadFont(int font, string& fontFileName)", focFUNCTION( BIND_CLASS Global_LoadFont ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetDefaultFont(int font, uint color)", focFUNCTION( BIND_CLASS Global_SetDefaultFont ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetEffect(int effectType, int effectSubtype, string@+ effectName, string@+ effectDefines = null)", focFUNCTION( BIND_CLASS Global_SetEffect ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void RefreshMap(bool onlyTiles, bool onlyRoof, bool onlyLight)", focFUNCTION( BIND_CLASS Global_RefreshMap ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MouseClick(int x, int y, int button, int cursor)", focFUNCTION( BIND_CLASS Global_MouseClick ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void KeyboardPress(uint8 key1, uint8 key2, string@+ key1Text = null, string@+ key2Text = null)", focFUNCTION( BIND_CLASS Global_KeyboardPress ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SaveScreenshot()", focFUNCTION( BIND_CLASS Global_SaveScreenshot ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SaveLogFile()", focFUNCTION( BIND_CLASS Global_SaveLogFile ), asCALL_CDECL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_MAPPER)
    if( app == APP_TYPE_MAPPER )
    {
        RegisterGlobalFunction( engine, "void SetDefaultCritterParam(uint index, int param)", focFUNCTION( BIND_CLASS Global_SetDefaultCritterParam ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMapFileNames(string@+ dir, string@[]@+ names)", focFUNCTION( BIND_CLASS Global_GetMapFileNames ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "uint TabGetTileDirs(int tab, string@[]@+ dirNames, bool[]@+ includeSubdirs)", focFUNCTION( BIND_CLASS Global_TabGetTileDirs ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint TabGetItemPids(int tab, string@+ subTab, uint16[]@+ itemPids)", focFUNCTION( BIND_CLASS Global_TabGetItemPids ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint TabGetCritterPids(int tab, string@+ subTab, uint16[]@+ critterPids)", focFUNCTION( BIND_CLASS Global_TabGetCritterPids ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void TabSetTileDirs(int tab, string@[]@+ dirNames, bool[]@+ includeSubdirs)", focFUNCTION( BIND_CLASS Global_TabSetTileDirs ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void TabSetItemPids(int tab, string@+ subTab, uint16[]@+ itemPids)", focFUNCTION( BIND_CLASS Global_TabSetItemPids ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void TabSetCritterPids(int tab, string@+ subTab, uint16[]@+ critterPids)", focFUNCTION( BIND_CLASS Global_TabSetCritterPids ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void TabDelete(int tab)", focFUNCTION( BIND_CLASS Global_TabDelete ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void TabSelect(int tab, string@+ subTab, bool show = false)", focFUNCTION( BIND_CLASS Global_TabSelect ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void TabSetName(int tab, string@+ tabName)", focFUNCTION( BIND_CLASS Global_TabSetName ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "bool IsCritterCanWalk(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanWalk ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanRun(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanRun ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanRotate(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanRotate ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanAim(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanAim ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanArmor(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanArmor ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterAnim1(uint crType, uint anim1)", focFUNCTION( BIND_CLASS Global_IsCritterAnim1 ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetCritterAnimType(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterAnimType ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetCritterAlias(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterAlias ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetCritterTypeName(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterTypeName ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetCritterSoundName(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterSoundName ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "bool IsMsgStr(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_IsMsgStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetMsgStr(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetMsgStr(int textMsg, uint strNum, uint skipCount)", focFUNCTION( BIND_CLASS Global_GetMsgStrSkip ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMsgStrNumUpper(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStrNumUpper ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMsgStrNumLower(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStrNumLower ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetMsgStrCount(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_GetMsgStrCount ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "string@ ReplaceText(const string& text, const string& replace, const string& str)", focFUNCTION( BIND_CLASS Global_ReplaceTextStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ ReplaceText(const string& text, const string& replace, int i)", focFUNCTION( BIND_CLASS Global_ReplaceTextInt ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "void MoveScreen(uint16 hexX, uint16 hexY, uint speed)", focFUNCTION( BIND_CLASS Global_MoveScreen ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "uint LoadSprite(string& name, int pathIndex)", focFUNCTION( BIND_CLASS Global_LoadSprite ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint LoadSprite(uint nameHash, uint8 dir)", focFUNCTION( BIND_CLASS Global_LoadSpriteHash ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetSpriteWidth(uint sprId, int sprIndex)", focFUNCTION( BIND_CLASS Global_GetSpriteWidth ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetSpriteHeight(uint sprId, int sprIndex)", focFUNCTION( BIND_CLASS Global_GetSpriteHeight ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetSpriteCount(uint sprId)", focFUNCTION( BIND_CLASS Global_GetSpriteCount ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void GetTextInfo(string& text, int w, int h, int font, int flags, int& tw, int& th, int& lines)", focFUNCTION( BIND_CLASS Global_GetTextInfo ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, uint color)", focFUNCTION( BIND_CLASS Global_DrawSprite ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, uint color, bool applyOffsets)", focFUNCTION( BIND_CLASS Global_DrawSpriteOffs ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, int w, int h, bool scratch, bool center, uint color)", focFUNCTION( BIND_CLASS Global_DrawSpriteSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSprite(uint sprId, int sprIndex, int x, int y, int w, int h, bool scratch, bool center, uint color, bool applyOffsets)", focFUNCTION( BIND_CLASS Global_DrawSpriteSizeOffs ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawSpritePattern(uint sprId, int sprIndex, int x, int y, int w, int h, int sprWidth, int sprHeight, uint color)", focFUNCTION( BIND_CLASS Global_DrawSpritePattern ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawText(const string&in text, int x, int y, int w, int h, uint color, int font, int flags)", focFUNCTION( BIND_CLASS Global_DrawText ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawPrimitive(int primitiveType, int[]& data)", focFUNCTION( BIND_CLASS Global_DrawPrimitive ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawMapSprite(uint16 hx, uint16 hy, uint16 effectPid, uint sprId, int sprIndex, int offsX, int offsY)", focFUNCTION( BIND_CLASS Global_DrawMapSprite ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawCritter2d(uint crType, uint anim1, uint anim2, uint8 dir, int l, int t, int r, int b, bool scratch, bool center, uint color)", focFUNCTION( BIND_CLASS Global_DrawCritter2d ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void DrawCritter3d(uint instance, uint crType, uint anim1, uint anim2, int[]@+ layers, float[]@+ position, uint color)", focFUNCTION( BIND_CLASS Global_DrawCritter3d ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetHexPos(uint16 hx, uint16 hy, int& x, int& y)", focFUNCTION( BIND_CLASS Global_GetHexPos ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetMonitorHex(int x, int y, uint16& hx, uint16& hy, bool ignoreInterface = false)", focFUNCTION( BIND_CLASS Global_GetMonitorHex ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MoveHexByDir(uint16& hexX, uint16& hexY, uint8 dir, uint steps)", focFUNCTION( BIND_CLASS Global_MoveHexByDir ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetIfaceIniStr(string& key)", focFUNCTION( BIND_CLASS Global_GetIfaceIniStr ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool LoadFont(int font, string& fontFileName)", focFUNCTION( BIND_CLASS Global_LoadFont ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetDefaultFont(int font, uint color)", focFUNCTION( BIND_CLASS Global_SetDefaultFont ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MouseClick(int x, int y, int button, int cursor)", focFUNCTION( BIND_CLASS Global_MouseClick ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void KeyboardPress(uint8 key1, uint8 key2, string@+ key1Text = null, string@+ key2Text = null)", focFUNCTION( BIND_CLASS Global_KeyboardPress ), asCALL_CDECL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_SERVER)
    if( app == APP_TYPE_SERVER )
    {
        // AnyData
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int64[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int32[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int16[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int8[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint64[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint32[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint16[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint8[]& data)", focFUNCTION( BIND_CLASS Global_SetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int64[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int32[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int16[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, int8[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint64[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint32[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint16[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetAnyData(string& name, uint8[]& data, uint dataSize)", focFUNCTION( BIND_CLASS Global_SetAnyDataSize ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, int64[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, int32[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, int16[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, int8[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, uint64[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, uint32[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, uint16[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetAnyData(string& name, uint8[]& data)", focFUNCTION( BIND_CLASS Global_GetAnyData ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsAnyData(string& name)", focFUNCTION( BIND_CLASS Global_IsAnyData ), asCALL_CDECL );
        // RegisterGlobalFunction( engine, "bool AnyDataClass(?& storedClass, ?[]& array)", focFUNCTION( BIND_CLASS Global_AnyDataClass ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void EraseAnyData(string& name)", focFUNCTION( BIND_CLASS Global_EraseAnyData ), asCALL_CDECL );
        // TimeEvent
        RegisterGlobalFunction( engine, "uint CreateTimeEvent(uint beginSecond, string& funcName, bool save)", focFUNCTION( BIND_CLASS Global_CreateTimeEventEmpty ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint CreateTimeEvent(uint beginSecond, string& funcName, uint value, bool save)", focFUNCTION( BIND_CLASS Global_CreateTimeEventValue ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint CreateTimeEvent(uint beginSecond, string& funcName, int value, bool save)", focFUNCTION( BIND_CLASS Global_CreateTimeEventValue ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint CreateTimeEvent(uint beginSecond, string& funcName, uint[]& values, bool save)", focFUNCTION( BIND_CLASS Global_CreateTimeEventValues ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint CreateTimeEvent(uint beginSecond, string& funcName, int[]& values, bool save)", focFUNCTION( BIND_CLASS Global_CreateTimeEventValues ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool EraseTimeEvent(uint num)", focFUNCTION( BIND_CLASS Global_EraseTimeEvent ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetTimeEvent(uint num, uint& duration, uint[]@+ values)", focFUNCTION( BIND_CLASS Global_GetTimeEvent ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool GetTimeEvent(uint num, uint& duration, int[]@+ values)", focFUNCTION( BIND_CLASS Global_GetTimeEvent ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetTimeEvent(uint num, uint duration, uint[]@+ values)", focFUNCTION( BIND_CLASS Global_SetTimeEvent ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetTimeEvent(uint num, uint duration, int[]@+ values)", focFUNCTION( BIND_CLASS Global_SetTimeEvent ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "void RadioMessage(uint16 channel, string& text)", focFUNCTION( BIND_CLASS Global_RadioMessage ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void RadioMessageMsg(uint16 channel, uint16 textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_RadioMessageMsg ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void RadioMessageMsg(uint16 channel, uint16 textMsg, uint strNum, string@+ lexems)", focFUNCTION( BIND_CLASS Global_RadioMessageMsgLex ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool RunDialog(Critter& player, Critter& npc, bool ignoreDistance)", focFUNCTION( BIND_CLASS Global_RunDialogNpc ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool RunDialog(Critter& player, Critter& npc, uint dialogPack, bool ignoreDistance)", focFUNCTION( BIND_CLASS Global_RunDialogNpcDlgPack ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool RunDialog(Critter& player, uint dialogPack, uint16 hexX, uint16 hexY, bool ignoreDistance)", focFUNCTION( BIND_CLASS Global_RunDialogHex ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int64 WorldItemCount(uint16 protoId)", focFUNCTION( BIND_CLASS Global_WorldItemCount ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetBestScore(int score, Critter@+ player, string& name)", focFUNCTION( BIND_CLASS Global_SetBestScore ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool AddTextListener(int sayType, string& firstStr, uint16 parameter, string& scriptName)", focFUNCTION( BIND_CLASS Global_AddTextListener ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void EraseTextListener(int sayType, string& firstStr, uint16 parameter)", focFUNCTION( BIND_CLASS Global_EraseTextListener ), asCALL_CDECL );
        // RegisterGlobalFunction( engine, "uint8 ReverseDir(uint8 dir)", focFUNCTION( BIND_CLASS Global_ReverseDir ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetBagItems(uint bagId, uint16[]@+ pids, uint[]@+ minCounts, uint[]@+ maxCounts, int[]@+ slots)", focFUNCTION( BIND_CLASS Global_GetBagItems ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetChosenSendParameter(int index, bool enabled)", focFUNCTION( BIND_CLASS Global_SetChosenSendParameter ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetSendParameter(int index, bool enabled)", focFUNCTION( BIND_CLASS Global_SetSendParameter ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetSendParameter(int index, bool enabled, string@+ allowFunc)", focFUNCTION( BIND_CLASS Global_SetSendParameterFunc ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetAllMaps(uint16 pid, Map@[]@+ maps)", focFUNCTION( BIND_CLASS Global_GetAllMaps ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetAllLocations(uint16 pid, Location@[]@+ locations)", focFUNCTION( BIND_CLASS Global_GetAllLocations ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetScriptId(string& scriptName, string& funcDeclaration)", focFUNCTION( BIND_CLASS Global_GetScriptId ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetScriptName(uint scriptId)", focFUNCTION( BIND_CLASS Global_GetScriptName ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int8[]@ GetItemDataMask(int maskType)", focFUNCTION( BIND_CLASS Global_GetItemDataMask ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetItemDataMask(int maskType, int8[]& mask)", focFUNCTION( BIND_CLASS Global_SetItemDataMask ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool LoadImage(uint index, string@+ imageName, uint imageDepth, int pathType)", focFUNCTION( BIND_CLASS Global_LoadImage ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetImageColor(uint index, uint x, uint y)", focFUNCTION( BIND_CLASS Global_GetImageColor ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetParameterDialogGetBehaviour(uint index, string& funcName)", focFUNCTION( BIND_CLASS Global_SetParameterDialogGetBehaviour ), asCALL_CDECL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_MAPPER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_MAPPER )
    {
        RegisterGlobalFunction( engine, "void Message(const string&in text)", focFUNCTION( BIND_CLASS Global_Message ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void Message(int textMsg, uint strNum)", focFUNCTION( BIND_CLASS Global_MessageMsg ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void MapMessage(string& text, uint16 hx, uint16 hy, uint timeMs, uint color, bool fade, int offsX, int offsY)", focFUNCTION( BIND_CLASS Global_MapMessage ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "void GetHexCoord(uint16 fromHx, uint16 fromHy, uint16& toHx, uint16& toHy, float angle, uint dist)", focFUNCTION( BIND_CLASS Global_GetHexInPath ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetPathLength(uint16 fromHx, uint16 fromHy, uint16 toHx, uint16 toHy, uint cut)", focFUNCTION( BIND_CLASS Global_GetPathLengthHex ), asCALL_CDECL );

        RegisterGlobalFunction( engine, "void SetRainAnimation(string@+ fallAnimName, string@+ dropAnimName)", focFUNCTION( BIND_CLASS Global_SetRainAnimation ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetZoom(float zoom)", focFUNCTION( BIND_CLASS Global_SetZoom ), asCALL_CDECL );
    }
    #endif

    #if defined (BIND_DUMMY) || defined (BIND_CLIENT) || defined (BIND_SERVER)
    if( app == APP_TYPE_CLIENT || app == APP_TYPE_SERVER )
    {
        RegisterGlobalFunction( engine, "uint GetFullSecond(uint16 year, uint16 month, uint16 day, uint16 hour, uint16 minute, uint16 second)", focFUNCTION( BIND_CLASS Global_GetFullSecond ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void GetTime(uint16& year, uint16& month, uint16& day, uint16& dayOfWeek, uint16& hour, uint16& minute, uint16& second, uint16& milliseconds)", focFUNCTION( BIND_CLASS Global_GetTime ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void GetGameTime(uint fullSecond, uint16& year, uint16& month, uint16& day, uint16& dayOfWeek, uint16& hour, uint16& minute, uint16& second)", focFUNCTION( BIND_CLASS Global_GetGameTime ), asCALL_CDECL );
        // RegisterGlobalFunction( engine, "void GetVersion(uint& server, uint& client, uint& net)", focFUNCTION( BIND_CLASS Global_GetVersion ), asCALL_CDECL );
        // RegisterGlobalFunction( engine, "void Sort(int[]& array, string& func)", focFUNCTION( BIND_CLASS Global_Sort ), asCALL_CDECL );
        // RegisterGlobalFunction( engine, "void Sort(uint[]& array, string& func)", focFUNCTION( BIND_CLASS Global_Sort ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetParameterGetBehaviour(uint index, string& funcName)", focFUNCTION( BIND_CLASS Global_SetParameterGetBehaviour ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool SetParameterChangeBehaviour(uint index, string& funcName)", focFUNCTION( BIND_CLASS Global_SetParameterChangeBehaviour ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "void SetRegistrationParameter(uint index, bool enabled)", focFUNCTION( BIND_CLASS Global_SetRegistrationParam ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanWalk(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanWalk ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanRun(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanRun ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanRotate(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanRotate ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanAim(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanAim ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterCanArmor(uint crType)", focFUNCTION( BIND_CLASS Global_IsCritterCanArmor ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "bool IsCritterAnim1(uint crType, uint anim1)", focFUNCTION( BIND_CLASS Global_IsCritterAnim1 ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "int GetCritterAnimType(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterAnimType ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "uint GetCritterAlias(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterAlias ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetCritterTypeName(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterTypeName ), asCALL_CDECL );
        RegisterGlobalFunction( engine, "string@ GetCritterSoundName(uint crType)", focFUNCTION( BIND_CLASS Global_GetCritterSoundName ), asCALL_CDECL );
    }
    #endif
}

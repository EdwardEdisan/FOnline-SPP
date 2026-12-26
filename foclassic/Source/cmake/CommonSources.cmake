##
## mixed sources
##

set( CLIENT_MAPPER_SOURCES
	"${GRAPHICS_SOURCE_DIR}/3dAnimation.cpp"
	"${GRAPHICS_SOURCE_DIR}/3dAnimation.h"
	"${GRAPHICS_SOURCE_DIR}/3dStuff.cpp"
	"${GRAPHICS_SOURCE_DIR}/3dStuff.h"
	"${GRAPHICS_SOURCE_DIR}/CameraMotion.h"
	"${WORLD_SOURCE_DIR}/CritterCl.cpp"
	"${WORLD_SOURCE_DIR}/CritterCl.h"
	"${GRAPHICS_SOURCE_DIR}/F2Palette.h"
	"${GRAPHICS_SOURCE_DIR}/GraphicLoader.cpp"
	"${GRAPHICS_SOURCE_DIR}/GraphicLoader.h"
	"${GRAPHICS_SOURCE_DIR}/GraphicStructures.cpp"
	"${GRAPHICS_SOURCE_DIR}/GraphicStructures.h"
	"${WORLD_SOURCE_DIR}/HexManager.cpp"
	"${WORLD_SOURCE_DIR}/HexManager.h"
	Item.cpp
	Item.h
	"${WORLD_SOURCE_DIR}/ItemHex.cpp"
	"${WORLD_SOURCE_DIR}/ItemHex.h"
	ItemManager.cpp
	ItemManager.h
	"${INPUT_SOURCE_DIR}/Keyboard.cpp"
	"${INPUT_SOURCE_DIR}/Keyboard.h"
	"${RESOURCES_SOURCE_DIR}/ResourceManager.cpp"
	"${RESOURCES_SOURCE_DIR}/ResourceManager.h"
	"${GRAPHICS_SOURCE_DIR}/ScopedGlObject.h"
	"${GRAPHICS_SOURCE_DIR}/SpriteFileCache.h"
	"${GRAPHICS_SOURCE_DIR}/SpriteManager.cpp"
	"${GRAPHICS_SOURCE_DIR}/SpriteManager.h"
	"${GRAPHICS_SOURCE_DIR}/SpriteManagerFont.cpp"
	"${GRAPHICS_SOURCE_DIR}/Sprites.cpp"
	"${GRAPHICS_SOURCE_DIR}/Sprites.h"
)

set( CLIENT_SERVER_SOURCES
	${ENGINE_NET_HEADER_FILE}
	Access.cpp
	Access.h
	"${NETWORK_SOURCE_DIR}/BufferManager.cpp"
	"${NETWORK_SOURCE_DIR}/BufferManager.h"
	CraftManager.cpp
	CraftManager.h
	DataMask.cpp
	DataMask.h
	"${NETWORK_SOURCE_DIR}/NetProtocol.h"
	"${NETWORK_SOURCE_DIR}/Network.cpp"
	"${NETWORK_SOURCE_DIR}/Network.h"
)

set( MAPPER_SERVER_SOURCES
	Deprecated.cpp
	Deprecated.h
	ProtoMap.cpp
	ProtoMap.h
)

set( CLIENT_MAPPER_SERVER_SOURCES
	App.cpp
	ConfigFile.cpp
	ConfigFile.h
	ConstantsManager.cpp
	ConstantsManager.h
	CritterType.cpp
	CritterType.h
	IniParser.cpp
	IniParser.h
	LineTracer.h
	Log.cpp
	Log.h
	MsgFiles.cpp
	MsgFiles.h
	MsgStr.h
	Script.cpp
	Script.h
	ScriptBind.cpp
	ScriptBind.h
	ScriptReservedFunctions.cpp
	ScriptReservedFunctions.h
	ScriptPragmas.cpp
	ScriptPragmas.h
	ScriptUtils.cpp
	ScriptUtils.h
	SinglePlayer.cpp
	SinglePlayer.h
	Utils.cpp
	Utils.h
	Window.cpp
	Window.h
)

#pragma once
#include <cstddef>
#include <type_traits>

// Current x64 world records written directly by CritterManager, ItemManager and MapManager.
// Review the reader, writer and migration path before changing these constants.
static_assert( sizeof(void*) == 8 && sizeof(bool) == 1 );
static_assert( sizeof(uint16) == 2 && sizeof(uint) == 4 && sizeof(int) == 4 );

static_assert( sizeof(CritData) == 7404 && alignof(CritData) == 4 );
static_assert( offsetof(CritData, MapId) == 64 );
static_assert( offsetof(CritData, Params) == 72 );
static_assert( offsetof(CritData, Lexems) == 4112 );
static_assert( offsetof(CritData, UserData) == 5524 );
static_assert( offsetof(CritData, HomeMap) == 5924 );
static_assert( offsetof(CritData, ProtoId) == 5934 );
static_assert( offsetof(CritData, IsDataExt) == 5952 );
static_assert( offsetof(CritData, BagSize) == 6203 );
static_assert( offsetof(CritData, Bag) == 6204 );
static_assert( sizeof(NpcBagItem) == 16 && offsetof(NpcBagItem, ItemSlot) == 12 );

static_assert( sizeof(CritDataExt) == 6944 && alignof(CritDataExt) == 4 );
static_assert( offsetof(CritDataExt, GlobalMapFog) == 40 );
static_assert( offsetof(CritDataExt, LocationsId) == 2544 );
static_assert( offsetof(CritDataExt, PlayIp) == 6704 );
static_assert( offsetof(CritDataExt, CurrentIp) == 6824 );
static_assert( sizeof(Critter::CrTimeEvent) == 16 );
static_assert( offsetof(Critter::CrTimeEvent, NextTime) == 8 );
static_assert( offsetof(Critter::CrTimeEvent, Identifier) == 12 );

// ServerABI64.h already checks the total sizes of these three records.
static_assert( sizeof(Item::AccBuffer) == 8 && sizeof(Item::Accessory) == 1 );
static_assert( offsetof(Item::ItemData, Count) == 36 );
static_assert( offsetof(Item::ItemData, ScriptValues) == 44 );
static_assert( offsetof(Item::ItemData, AmmoCount) == 90 );
static_assert( offsetof(Item::ItemData, Dir) == 116 );
static_assert( offsetof(Map::MapData, ScriptId) == 12 );
static_assert( offsetof(Map::MapData, UserData) == 124 );
static_assert( offsetof(Location::LocData, Color) == 16 );
static_assert( std::is_trivially_copyable_v<CritDataExt> );
static_assert( std::is_trivially_copyable_v<Map::MapData> );
static_assert( std::is_trivially_copyable_v<Location::LocData> );

#pragma once
#include <cstddef>

// Shared Win64 ABI contract. Compile against both the engine and the DLL view.
// MSVC uses the same STL layout in all three SPP configurations.
static_assert( offsetof(Map, Data) == 184, "offsetof(Map, Data) changed" );
static_assert( offsetof(Map, Proto) == 712, "offsetof(Map, Proto) changed" );
static_assert( offsetof(Map, FuncId) == 724, "offsetof(Map, FuncId) changed" );
static_assert( offsetof(Map, IsNotValid) == 896, "offsetof(Map, IsNotValid) changed" );
static_assert( offsetof(Location, Data) == 32, "offsetof(Location, Data) changed" );
static_assert( offsetof(Location, Proto) == 288, "offsetof(Location, Proto) changed" );
static_assert( offsetof(Location, FuncId) == 300, "offsetof(Location, FuncId) changed" );
static_assert( offsetof(Location, IsNotValid) == 308, "offsetof(Location, IsNotValid) changed" );
static_assert( offsetof(Item, Proto) == 8, "offsetof(Item, Proto) changed" );
static_assert( offsetof(Item, Data) == 32, "offsetof(Item, Data) changed" );
static_assert( offsetof(Item, IsNotValid) == 154, "offsetof(Item, IsNotValid) changed" );
static_assert( offsetof(Item, FuncId) == 156, "offsetof(Item, FuncId) changed" );
static_assert( offsetof(Critter, ThisPtr) == 7528, "offsetof(Critter, ThisPtr) changed" );

static_assert( offsetof(Critter, FuncId) == 9624, "offsetof(Critter, FuncId) changed" );
static_assert( offsetof(Critter, IsNotValid) == 9880, "offsetof(Critter, IsNotValid) changed" );
static_assert( offsetof(Client, Name) == 9888, "offsetof(Client, Name) changed" );
static_assert( sizeof(Mutex) == 64, "sizeof(Mutex) changed" );
static_assert( sizeof(ProtoItem) == 908, "sizeof(ProtoItem) changed" );
static_assert( sizeof(Map::Data) == 524, "sizeof(Map::Data) changed" );
static_assert( sizeof(Item::Data) == 120, "sizeof(Item::Data) changed" );
static_assert( sizeof(Location::Data) == 256, "sizeof(Location::Data) changed" );

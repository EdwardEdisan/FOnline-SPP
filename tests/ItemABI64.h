#pragma once
#include <cstddef>

// Shared by the engine and the public extension headers in all three roles.
static_assert( sizeof(void*) == 8 && sizeof(size_t) == 8 );
static_assert( offsetof(ProtoItem, Car_MovementType) == 904 );
#if defined(FOCLASSIC_MAPPER) || defined(__MAPPER)
static_assert( offsetof(ProtoItem, CollectionName) == 912 && sizeof(ProtoItem) == 920 );
#else
static_assert( sizeof(ProtoItem) == 908 );
#endif
static_assert( alignof(Item) == 8 );
static_assert( offsetof(Item, Id) == 0 );
static_assert( offsetof(Item, Proto) == 8 );
static_assert( offsetof(Item, From) == 16 );
static_assert( offsetof(Item, Accessory) == 20 );
static_assert( offsetof(Item, AccBuffer) == 24 && sizeof(Item::AccBuffer) == 8 );
static_assert( offsetof(Item, Data) == 32 && sizeof(Item::Data) == 120 );
static_assert( offsetof(Item, Data.ScriptValues) == 76 );
static_assert( offsetof(Item, Data.AmmoCount) == 122 );
static_assert( offsetof(Item, RefCounter) == 152 );
static_assert( offsetof(Item, IsNotValid) == 154 );

#if defined(FOCLASSIC_CLIENT) || defined(__CLIENT)
static_assert( offsetof(Item, Lexems) == 160 && sizeof(Item::Lexems) == 48 );
static_assert( sizeof(Item) == 208 );
#elif defined(FOCLASSIC_MAPPER) || defined(__MAPPER)
static_assert( sizeof(Item) == 160 );
#endif

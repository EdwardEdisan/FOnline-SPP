#pragma once
#include <cstddef>

// GetField indexes the engine array directly, so the full stride must match.
static_assert( sizeof(Field) == 136 && alignof(Field) == 8 );
static_assert( sizeof(Field::Tile) == 16 );
static_assert( offsetof(Field, Crit) == 0 && offsetof(Field, DeadCrits) == 8 );
static_assert( offsetof(Field, ScrX) == 32 && offsetof(Field, ScrY) == 36 );
static_assert( offsetof(Field, Tiles) == 40 && offsetof(Field, Roofs) == 64 );
static_assert( offsetof(Field, Items) == 88 && offsetof(Field, RoofNum) == 112 );
static_assert( sizeof(Field::RoofNum) == 4 && offsetof(Field, ScrollBlock) == 116 );
static_assert( offsetof(Field, LightValues) == 126 && offsetof(Field, IsMultihex) == 129 );

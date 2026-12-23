#pragma once
#include <cstddef>

static_assert( sizeof(MapObject) == 552 && alignof(MapObject) == 8 );
static_assert( offsetof(MapObject, MapObjType) == 0 );
static_assert( offsetof(MapObject, MapX) == 4 && offsetof(MapObject, MapY) == 6 );
static_assert( offsetof(MapObject, UserData) == 116 );
static_assert( offsetof(MapObject, RunTime) == 408 );
static_assert( offsetof(MapObject, RunTime.MapObjId) == 416 );
static_assert( offsetof(MapObject, RunTime.PicMapName) == 420 );
static_assert( offsetof(MapObject, RunTime.PicInvName) == 484 );
static_assert( offsetof(MapObject, RunTime.RefCounter) == 548 );

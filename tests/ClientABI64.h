#pragma once
#include <cstddef>

// Extensions expose a prefix of CritterCl. Only that prefix must match.
static_assert( offsetof(CritterCl, Id) == 0 );
static_assert( offsetof(CritterCl, HexX) == 6 );
#ifdef FOCLASSIC_EXTENSION
static_assert( offsetof(CritterCl, Dir) == 10 );
#else
static_assert( offsetof(CritterCl, CrDir) == 10 );
#endif
static_assert( offsetof(CritterCl, Params) == 12 && sizeof(CritterCl::Params) == 4000 );
static_assert( offsetof(CritterCl, NameColor) == 4012 );
static_assert( offsetof(CritterCl, Cond) == 4072 );
static_assert( offsetof(CritterCl, BaseType) == 4104 );
static_assert( offsetof(CritterCl, Multihex) == 4116 );
static_assert( offsetof(CritterCl, Name) == 4128 && sizeof(CritterCl::Name) == 48 );
static_assert( offsetof(CritterCl, Lexems) == 4224 );
static_assert( offsetof(CritterCl, InvItems) == 4352 );
static_assert( offsetof(CritterCl, ItemSlotMain) == 4392 );
static_assert( offsetof(CritterCl, ThisPtr) == 4416 && sizeof(CritterCl::ThisPtr) == 800 );
static_assert( offsetof(CritterCl, ParamsChanged) == 6216 );
static_assert( offsetof(CritterCl, ParamLocked) == 6240 );
static_assert( offsetof(CritterCl, MoveSteps) == 6248 && sizeof(CritterCl::MoveSteps) == 24 );

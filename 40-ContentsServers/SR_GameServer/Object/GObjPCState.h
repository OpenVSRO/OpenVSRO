#pragma once

#include <winsock2.h>
#include <windows.h>
#include "EngineCommon/EngineMath.h"             // Vector3

class CGObjPC;
class CGObjChar;

// GObjPCState.h: the bytes of the state block of a player (PC_STATE_BLOCK, CGObj +0x30) and
// the free helpers of the CGObjPC bodies of GObjPC_State.cpp / GObjPC_Life.cpp / GObjPC_World.cpp.
// The setters CGObjChar::SetJobState / SetTeleportState / SetStateByte11 / SetStateByte13 are declared in GObjChar.h.

enum PC_STATE_BYTE
{
    PC_STATE_ASYNC_QUERY    = 0x04, // slot 342 of CGObjChar
    PC_STATE_TRADE          = 0x06, // the trade / stall state (9: a stall)
    PC_STATE_PK             = 0x0C, // sub_4E2940 (state message kind 7); slot 321: 1 or 2
    PC_STATE_0D             = 0x0D, // sub_4E2910 (kind 8)
    PC_STATE_RIDING         = 0x0E, // slot 336
    PC_STATE_JOB            = 0x0F, // slot 71, sub_4E0B20; 4 after the constructor
    PC_STATE_TELEPORT       = 0x10, // slot 72, sub_4E0B50 (kind 11)
    PC_STATE_11             = 0x11, // sub_4E0C10 (2, 3, 5 on leaving, 1 at the town guard)
    PC_STATE_12             = 0x12, // sub_4E0C20
    PC_STATE_13             = 0x13, // sub_4E0C60 / sub_4E0D50 (a job of type 14)
    PC_STATE_14             = 0x14, // sub_4E0DB0
};

// GObjPC_Params.cpp: sub_4E2C30 (__cdecl, place in edi; CGObjPC::vf215).
struct GOBJ_PLACE;


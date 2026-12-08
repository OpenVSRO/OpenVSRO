#pragma once

#include <windows.h>

// ED_POS (no RTTI; the event daemon's name): the position of an event daemon action (ED_Action), as
// both the game server and the client stream it: the region, then the local x, y, z. The server's
// sub_5229A0 / sub_5226B0 and the client's EDA_SpawnGObj Serialize / Deserialize read and write it field
// by field.
struct ED_POS
{
    WORD    wRegion;        // +00
    float   x;              // +04
    float   y;              // +08
    float   z;              // +0C
};

C_ASSERT(sizeof(ED_POS) == 0x10);

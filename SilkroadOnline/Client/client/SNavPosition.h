#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "NavMesh_new/RegionID.h"   // NavPlace

// SNavPosition (0x1C, no RTTI; name ours): a place on the navigation mesh plus a heading. The client
// keeps it in four spots with the same layout: CIObject +0x74..+0x8F (cell, mesh object, region,
// local position, yaw), and the three position blocks of SMovementCtl (+0x14 destPos, +0x30
// serverDest, +0x4C serverPos). CICharactor::SetWorldPosition copies the server position
// (SMovementCtl +0x4C) to its rider as one 0x1C-byte record.
struct SNavPosition
{
    NavPlace place;    // +0x00 cell, mesh object, region, position
    float    fAngle;   // +0x18 heading in radians
};

C_ASSERT(sizeof(NavPlace) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(sizeof(SNavPosition) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(SNavPosition, fAngle) == (sizeof(void*) == 8 ? 32 : 0x18));

#pragma once

#include <windows.h>
#include <string>
#include "EngineCommon/EngineMath.h"

// SEventObjMarker (no RTTI; name ours): the value of CMapLoader::m_mapObjectMarker (+0x28D4, keyed by
// the object's event name): a named event object of a region's object meshes, placed in the region.
// 0x38 bytes, WORD-packed (the position follows the region at +0x22). Filled by the client's navmesh
// builder path (CMapLoader::CollectObjectMarkers 0x429F50 / TransformObjectPlacement 0x429CB0); the
// game server only destroys the map (sub_9A7E60).
#pragma pack(push, 2)
struct SEventObjMarker
{
    std::string strName;    // +00 the event name without its "_r<degrees>" rotation suffix
    DWORD       dw1C;       // +1C 0
    WORD        wRegionID;  // +20 the region of vPos (normalised)
    Vector3     vPos;       // +22 the position in the region
    float       fYaw;       // +2E the rotation suffix (radians) plus the instance's yaw; 0 without one
    WORD        w32;        // +32
    DWORD       dwID;       // +34 the first free (n | 0xFFFF0000), n = 1, 2, ...
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SEventObjMarker, dw1C) == 0x1C);
C_ASSERT(FIELD_OFFSET(SEventObjMarker, wRegionID) == 0x20);
C_ASSERT(FIELD_OFFSET(SEventObjMarker, vPos) == 0x22);
C_ASSERT(FIELD_OFFSET(SEventObjMarker, fYaw) == 0x2E);
C_ASSERT(FIELD_OFFSET(SEventObjMarker, dwID) == 0x34);
C_ASSERT(sizeof(SEventObjMarker) == 0x38);

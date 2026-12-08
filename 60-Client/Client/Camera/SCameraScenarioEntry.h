#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>   // D3DXVECTOR3, D3DXMATRIX

// SCameraScenarioEntry: one key of a CCameraScenario (no RTTI, name ours): the camera at a time of the
// scenario. Allocated from the tracked size-class pool (0x6C bytes, AddEntry 0x4E7D60) and never
// constructed: every field AddEntry does not write stays as the pool returns it. sizeof 0x6C.
struct SCameraScenarioEntry
{
    DWORD       dwReserved00;   // +0x00 not written
    float       fTime;          // +0x04 the scenario time of the key (s)
    float       fExtra;         // +0x08 AddEntry's first argument (0 from S_CameraInsert; not read)
    WORD        wRegionId;      // +0x0C the region vPosition is relative to
    WORD        wPad0E;
    D3DXVECTOR3 vPosition;      // +0x10 the look-at point
    float       afTrack[4];     // +0x1C pitch, yaw, roll and distance
    D3DXMATRIX  matFrame;       // +0x2C the orientation of the key's frame (RebuildFrames)
};

C_ASSERT(offsetof(SCameraScenarioEntry, fTime)     == 0x04);
C_ASSERT(offsetof(SCameraScenarioEntry, fExtra)    == 0x08);
C_ASSERT(offsetof(SCameraScenarioEntry, wRegionId) == 0x0C);
C_ASSERT(offsetof(SCameraScenarioEntry, vPosition) == 0x10);
C_ASSERT(offsetof(SCameraScenarioEntry, afTrack)   == 0x1C);
C_ASSERT(offsetof(SCameraScenarioEntry, matFrame)  == 0x2C);
C_ASSERT(sizeof(SCameraScenarioEntry) == 0x6C);

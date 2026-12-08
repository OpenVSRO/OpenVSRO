#pragma once

#include <windows.h>          // WORD, BYTE
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3

// SIntroCameraKey: one key of the intro camera path of CIntro (heap records, 0x24 bytes, owned by
// CIntro::m_cameraKeys). A "S_CameraInsert" line of the [CAMERA] section of the camera script, or one
// of the built-in keys when the script is missing.
struct SIntroCameraKey
{
    // 0x56AD50: an all-zero key.
    SIntroCameraKey()
        : fTime(0.0f), wRegionId(0), vPosition(0.0f, 0.0f, 0.0f)
    {
        afTrack[0] = afTrack[1] = afTrack[2] = afTrack[3] = 0.0f;
    }

    // 0x56AD80
    SIntroCameraKey(float fKeyTime, WORD wKeyRegionId, float x, float y, float z, float fPitch, float fYaw,
                    float fRoll, float fDistance)
        : fTime(fKeyTime), wRegionId(wKeyRegionId), vPosition(x, y, z)
    {
        afTrack[0] = fPitch;
        afTrack[1] = fYaw;
        afTrack[2] = fRoll;
        afTrack[3] = fDistance;
    }

    // The low byte of the region id is the x sector, the high byte the z sector (bit 15: a dungeon).
    BYTE GetRegionX() const { return (BYTE)(wRegionId & 0xFF); }
    BYTE GetRegionZ() const { return (BYTE)(wRegionId >> 8); }

    float       fTime;        // +0x00 seconds from the start of the path
    WORD        wRegionId;    // +0x04 the region of vPosition
    WORD        wPad06;       // +0x06
    D3DXVECTOR3 vPosition;    // +0x08 the camera target inside the region
    float       afTrack[4];   // +0x14 pitch, yaw, roll, distance
};

C_ASSERT(sizeof(SIntroCameraKey) == 0x24);
C_ASSERT(offsetof(SIntroCameraKey, wRegionId) == 0x04);
C_ASSERT(offsetof(SIntroCameraKey, vPosition) == 0x08);
C_ASSERT(offsetof(SIntroCameraKey, afTrack)   == 0x14);

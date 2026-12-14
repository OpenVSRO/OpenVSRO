#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_CameraCreate (RTTI .?AVSC_CameraCreate@@): the S_CameraCreate command of a CGScript:
// `S_CameraCreate <normalize yaw>`: a new camera scenario (CGScript::m_pCameraTrack; a running one is
// ended first); 1 (the default) also wraps the game camera's yaw into 0 .. 2 pi and keeps it.
// Parsed by CGScript::Parse_S_CameraCreate (0x50AD90),
// run by CGScript::Process_S_CameraCreate (0x50EB10). sizeof 0x10.
class SC_CameraCreate : public CScriptCommandBase
{
public:
    // 0x503880 (inline); scalar deleting destructor 0x506550
    SC_CameraCreate()
        : m_bNormalizeYaw(1)
    {
    }

    DWORD m_bNormalizeYaw;                  // +0x0C
};

C_ASSERT(offsetof(SC_CameraCreate, m_bNormalizeYaw) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_CameraCreate) == (sizeof(void*) == 8 ? 32 : 0x10));

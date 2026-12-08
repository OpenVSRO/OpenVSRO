#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SCameraData: one camera preset of config\cameradata.txt (CNetProcessIn::LoadCameraData 0x8A85B0;
// operator new 0x10, zeroed). OnMyCharacterEntered copies it into the game camera (SGFXCamera +0x34:
// pitch, yaw, roll = 0, distance). No RTTI; name ours.
struct SCameraData
{
    float fPitch;       // +0x00 column 7 of the line, degrees -> radians
    float fYaw;         // +0x04 column 8, degrees -> radians
    float fRoll;        // +0x08 never read from the file (0)
    float fDistance;    // +0x0C column 9, the eye-to-focus distance
};
C_ASSERT(sizeof(SCameraData) == 0x10);
C_ASSERT(offsetof(SCameraData, fDistance) == 0x0C);

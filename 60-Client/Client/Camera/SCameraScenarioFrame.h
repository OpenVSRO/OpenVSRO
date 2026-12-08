#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>   // D3DXVECTOR3, D3DXMATRIX

// SCameraScenarioFrame: one sampled camera of a CCameraScenario's preview path (no RTTI, name ours;
// BuildFrame 0x4E7030): the look-at point, the line to the eye and the camera's orientation, drawn by
// the camera editor object (CCamerWorkingObject). Allocated from the tracked size-class pool (0x58
// bytes) and never constructed. sizeof 0x58.
struct SCameraScenarioFrame
{
    D3DXVECTOR3 vLookAt;       // +0x00
    D3DXVECTOR3 vToEye;        // +0x0C the direction to the eye times the camera distance
    D3DXMATRIX  matRotation;   // +0x18 the gizmo's world matrix: rotation x (pitch) * y (yaw) * z (roll),
                               //       scaled by 0.5 for the in-between frames; its translation row
                               //       (_41.._43, +0x48) is the eye, vLookAt + vToEye
};

C_ASSERT(offsetof(SCameraScenarioFrame, vToEye)      == 0x0C);
C_ASSERT(offsetof(SCameraScenarioFrame, matRotation) == 0x18);
C_ASSERT(offsetof(SCameraScenarioFrame, matRotation._41) == 0x48);
C_ASSERT(sizeof(SCameraScenarioFrame) == 0x58);

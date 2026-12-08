#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3, D3DXMATRIX

// SGFXCamera: the camera record of gfxmainframe (no vtable, no RTTI; name ours). Embedded by
// CGFXMainFrame (+0x33C, the game camera every system reads through the main frame), CGFXVideo3d
// (+0x35C, copied in by ApplyCameraTransforms) and the 3D preview windows (CIFRenderStatic and
// friends construct their own with 0xBAE0A0). sizeof 0x154: CGFXMainFrame ends exactly at
// 0x33C + 0x154 = 0x490, CGFXVideo3d's next member sits at 0x35C + 0x154 = 0x4B0.
//
// The copy assignment 0x80BEB0 (field by field, then the four matrices; a second copy 0x6D8000) is
// the implicit one. The
// rows 0xBAEDE0 / 0xBAEED0 that sit after the camera code are DXUtil media-path helpers of the
// DirectX SDK framework (lib:dxutil), not camera members.
struct SGFXCamera
{
    // 0xBAE0A0: mode 2, perspective on, near 1, far 500000, field of view 60 degrees. The vectors,
    // angles and matrices are left as they are (the embedders set what they use).
    SGFXCamera();

    // 0xBAE580 (index name ComputeCameraPose): the orbit pose. Rotates (0, 0, distance) -- 10000 for
    // an orthographic camera -- and the up axis by roll * pitch * yaw, sets vUp and
    // vEye = vLookAt - offset; *pOutRotation (optional) receives the rotation. The dwMode base
    // rotation is computed but overwritten (see the body).
    void UpdatePose(D3DXMATRIX* pOutRotation);

    // 0xBAE810 (index name Camera_UpdateMatrices): UpdatePose, then matView (look-at), matAux1
    // (identity), matProj (perspective from fFovDegrees and the aspect ratio, or orthographic with
    // fRoll as the view width), matAux2 (the look-at from the origin with vEye - vLookAt) and the
    // normalised vDirection. bUpdateAspect: take the aspect ratio from the video viewport first.
    void UpdateMatrices(BOOL bUpdateAspect);

    // 0x00ED836C: the perspective aspect ratio (width / height of the video viewport), shared by
    // every camera; 1.0 until the first UpdateMatrices(TRUE).
    static float s_fAspectRatio;

    DWORD       dwMode;         // +0x000 camera mode (2 by default, 6 for the main frame's game camera)
    D3DXVECTOR3 vEye;           // +0x004 eye position
    D3DXVECTOR3 vLookAt;        // +0x010 focus point
    D3DXVECTOR3 vUp;            // +0x01C up vector
    D3DXVECTOR3 vDirection;     // +0x028 view direction (copied into D3DLIGHT9.Direction by the previews)
    float       fPitch;         // +0x034 (the game clamps it to >= -1.0707964)
    float       fYaw;           // +0x038
    float       fRoll;          // +0x03C (orthographic camera: the view width)
    float       fDistance;      // +0x040 eye-to-focus distance
    BYTE        bPerspective;   // +0x044 1 = perspective projection, 0 = orthographic
    float       fNear;          // +0x048
    float       fFar;           // +0x04C
    float       fFovDegrees;    // +0x050
    D3DXMATRIX  matView;        // +0x054 set as D3DTS_VIEW
    D3DXMATRIX  matProj;        // +0x094 set as D3DTS_PROJECTION
    D3DXMATRIX  matAux1;        // +0x0D4 UpdateMatrices leaves the identity here
    D3DXMATRIX  matAux2;        // +0x114 the view matrix around the focus point (eye - focus looking
                                //        at the origin): the alternative view of ProjectVertices
};

C_ASSERT(sizeof(SGFXCamera) == 0x154);
C_ASSERT(offsetof(SGFXCamera, vEye)         == 0x004);
C_ASSERT(offsetof(SGFXCamera, vLookAt)      == 0x010);
C_ASSERT(offsetof(SGFXCamera, vUp)          == 0x01C);
C_ASSERT(offsetof(SGFXCamera, vDirection)   == 0x028);
C_ASSERT(offsetof(SGFXCamera, fPitch)       == 0x034);
C_ASSERT(offsetof(SGFXCamera, fYaw)         == 0x038);
C_ASSERT(offsetof(SGFXCamera, fRoll)        == 0x03C);
C_ASSERT(offsetof(SGFXCamera, fDistance)    == 0x040);
C_ASSERT(offsetof(SGFXCamera, bPerspective) == 0x044);
C_ASSERT(offsetof(SGFXCamera, fNear)        == 0x048);
C_ASSERT(offsetof(SGFXCamera, fFar)         == 0x04C);
C_ASSERT(offsetof(SGFXCamera, fFovDegrees)  == 0x050);
C_ASSERT(offsetof(SGFXCamera, matView)      == 0x054);
C_ASSERT(offsetof(SGFXCamera, matProj)      == 0x094);
C_ASSERT(offsetof(SGFXCamera, matAux1)      == 0x0D4);
C_ASSERT(offsetof(SGFXCamera, matAux2)      == 0x114);

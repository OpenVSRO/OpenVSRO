#include "SGFXCamera.h"
#include "CGFXVideo3d.h"   // g_pCamera (the video viewport size)

// 0xBAE0A0
SGFXCamera::SGFXCamera()
{
    fNear = 1.0f;
    dwMode = 2;
    bPerspective = 1;
    fFar = 500000.0f;
    fFovDegrees = 60.0f;
}

// 0x00ED836C
float SGFXCamera::s_fAspectRatio = 1.0f;

namespace
{
    // The degree-to-radian factor of UpdateMatrices (a double constant of the float pi / 180).
    const double kDegreesToRadians = 0.01745329238474369;
    // The eye distance of an orthographic camera.
    const float kOrthoEyeDistance = 10000.0f;
}

// 0xBAE580
void SGFXCamera::UpdatePose(D3DXMATRIX* pOutRotation)
{
    // The base rotation of the camera mode (1: turned around, 2 / 3: looking down / up, 4 / 5: turned
    // left / right).
    D3DXMATRIX matBase;
    D3DXMatrixIdentity(&matBase);
    switch (dwMode)
    {
    case 1: D3DXMatrixRotationY(&matBase, 3.1415927f); break;
    case 2: D3DXMatrixRotationX(&matBase, 1.5707964f); break;
    case 3: D3DXMatrixRotationX(&matBase, 4.712389f); break;
    case 4: D3DXMatrixRotationY(&matBase, 1.5707964f); break;
    case 5: D3DXMatrixRotationY(&matBase, 4.712389f); break;
    }

    D3DXMATRIX matPitch;
    D3DXMATRIX matYaw;
    D3DXMATRIX matRoll;
    D3DXMatrixRotationX(&matPitch, fPitch);
    if (bPerspective)
    {
        D3DXMatrixRotationY(&matYaw, fYaw);
        D3DXMatrixRotationZ(&matRoll, fRoll);
    }
    else
    {
        // The orthographic branch has no roll: identity (the original never builds matRoll and the
        // product below reads it uninitialised).
        D3DXMatrixRotationZ(&matYaw, -fYaw);
        D3DXMatrixIdentity(&matRoll);
        D3DXMatrixIdentity(&matBase);
    }

    // The product overwrites matBase: the mode rotation above has no effect.
    D3DXMatrixMultiply(&matBase, &matRoll, &matPitch);
    D3DXMATRIX matRotation;
    D3DXMatrixMultiply(&matRotation, &matBase, &matYaw);

    // The eye sits at the rotated (0, 0, distance) behind the focus point; the up vector turns along.
    D3DXVECTOR3 vBack(0.0f, 0.0f, bPerspective ? fDistance : kOrthoEyeDistance);
    D3DXVECTOR4 vOffset;
    D3DXVec3Transform(&vOffset, &vBack, &matRotation);
    D3DXVECTOR3 vUpAxis(0.0f, 1.0f, 0.0f);
    D3DXVECTOR4 vRotatedUp;
    D3DXVec3Transform(&vRotatedUp, &vUpAxis, &matRotation);

    vUp = D3DXVECTOR3(vRotatedUp.x, vRotatedUp.y, vRotatedUp.z);
    vEye.x = vLookAt.x - vOffset.x;
    vEye.y = vLookAt.y - vOffset.y;
    vEye.z = vLookAt.z - vOffset.z;
    if (pOutRotation)
        *pOutRotation = matRotation;
}

// 0xBAE810
void SGFXCamera::UpdateMatrices(BOOL bUpdateAspect)
{
    UpdatePose(&matAux1);
    D3DXMatrixLookAtLH(&matView, &vEye, &vLookAt, &vUp);

    SIZE viewport = g_pCamera->GetViewportSize();   // video slot 22
    D3DXMatrixIdentity(&matAux1);

    if (bPerspective)
    {
        if (bUpdateAspect)
            s_fAspectRatio = (float)((double)viewport.cx / (double)viewport.cy);
        D3DXMatrixPerspectiveFovLH(&matProj, (float)(fFovDegrees * kDegreesToRadians), s_fAspectRatio, fNear, fFar);
    }
    else
    {
        D3DXMatrixOrthoLH(&matProj, fRoll, (float)((double)viewport.cy / (double)viewport.cx * fRoll), fNear, fFar);
    }

    // The view around the focus point: from (eye - focus) towards the origin.
    D3DXVECTOR3 vEyeFromFocus(vEye.x - vLookAt.x, vEye.y - vLookAt.y, vEye.z - vLookAt.z);
    D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    D3DXMatrixLookAtLH(&matAux2, &vEyeFromFocus, &vOrigin, &vUp);

    vDirection = D3DXVECTOR3(vLookAt.x - vEye.x, vLookAt.y - vEye.y, vLookAt.z - vEye.z);
    D3DXVec3Normalize(&vDirection, &vDirection);   // the client's Vector3::Normalize copy 0x410CD0
}

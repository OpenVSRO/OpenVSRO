#include "SRenderStaticModel.h"
#include "Client/Object/CCObjAnimation.h"
#include "Client/Object/Character/CICharactor.h"
#include "Client/Data/SObjectDefinition.h"
#include <math.h>                               // cos, sin

namespace
{
    const int SCALE_PERCENT_NONE = 100;
}

// 0x55F100
SRenderStaticModel::SRenderStaticModel()
    : dw00(0),
      pModel(NULL),
      pEntity(NULL),
      fYaw(0.0f),
      fScale(1.0f),
      vPosition(0.0f, 0.0f, 0.0f),
      dw60(0)
{
    // The original sets the identity twice.
    D3DXMatrixIdentity(&matRotation);
}

// 0x55F470
void SRenderStaticModel::UpdateTransform()
{
    matRotation._41 = matRotation._31 * vPosition.z + matRotation._11 * vPosition.x;
    matRotation._42 = vPosition.y;
    matRotation._43 = matRotation._33 * vPosition.z + matRotation._13 * vPosition.x;

    D3DXMATRIX matScale;
    D3DXMatrixScaling(&matScale, fScale, fScale, fScale);
    D3DXMATRIX matWorld;
    D3DXMatrixMultiply(&matWorld, &matScale, &matRotation);   // 0x55EBD0
    pModel->SetModelTransform(&matWorld);
}

// 0x55F520
void SRenderStaticModel::SetRotation(float fNewYaw)
{
    fYaw = fNewYaw;
    const float fCos = (float)cos(fNewYaw);
    matRotation._11 = fCos;
    const float fSin = (float)sin(fNewYaw);
    matRotation._13 = fSin;
    matRotation._31 = -fSin;
    matRotation._33 = fCos;
    UpdateTransform();
}

// 0x55E550
void SRenderStaticModel::SetModelScale(float fNewScale)
{
    const DWORD dwPercent = pEntity->GetEffectiveReferenceData()->dwScale;
    if ( dwPercent == SCALE_PERCENT_NONE )
        fScale = fNewScale;
    else
        fScale = (float)((double)(int)pEntity->GetEffectiveReferenceData()->dwScale * fNewScale / 100.0);
}

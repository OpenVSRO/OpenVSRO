#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3, D3DXMATRIX

class CCObjAnimation;
class CICharactor;

// SRenderStaticModel: one model of a CIFRenderStatic preview (operator new(0x64), held by pointer in
// CIFRenderStatic::m_vecModels). No RTTI; name ours. A character entity created for the preview (its
// own model) or a bare model, placed at m_vPosition, turned by m_fYaw and scaled by m_fScale; the
// three make the model's world transform (UpdateTransform).
struct SRenderStaticModel
{
    // 0x55F100: no model, no entity, scale 1, at the origin, no rotation.
    SRenderStaticModel();

    // 0x55F470: the model's world transform: uniform scale * rotation, the rotation's translation
    // row taken from the position turned by the rotation (height unturned).
    void UpdateTransform();
    // 0x55F520: turn the model by fYaw (radians, around the vertical axis).
    void SetRotation(float fYaw);
    // 0x55E550: the scale: fScale times the entity record's Scale percent.
    void SetModelScale(float fScale);

    DWORD               dw00;           // +0x00 (0)
    CCObjAnimation*     pModel;         // +0x04 the model (the entity's own one)
    CICharactor*        pEntity;        // +0x08 the preview entity (CICUser / CICCos), NULL for a bare model
    float               fYaw;           // +0x0C
    float               fScale;         // +0x10
    D3DXVECTOR3         vPosition;      // +0x14
    D3DXMATRIX          matRotation;    // +0x20 the rotation (its translation row is the turned position)
    DWORD               dw60;           // +0x60 (0)
};

C_ASSERT(sizeof(SRenderStaticModel) == (sizeof(void*) == 8 ? 112 : 0x64));
C_ASSERT(offsetof(SRenderStaticModel, pModel) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SRenderStaticModel, pEntity) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SRenderStaticModel, fYaw) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SRenderStaticModel, vPosition) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SRenderStaticModel, matRotation) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(offsetof(SRenderStaticModel, dw60) == (sizeof(void*) == 8 ? 108 : 0x60));

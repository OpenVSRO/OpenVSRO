#include "SBillboardElement.h"

// 0xA62340
void SBillboardElement::SetCenteredRect(const D3DXVECTOR3& vSize)
{
    fOffsetX = -vSize.x * 0.5f;
    fOffsetY = 0.5f * -vSize.y;
    fWidth   = vSize.x;
    fHeight  = vSize.y;
}

// 0xA623D0
SBillboardElement::SBillboardElement()
{
    pTextureSecond = NULL;
    pTextureFirst  = NULL;
    dw14           = 0;
    fHeight        = 0.0f;
    fWidth         = 0.0f;
    dw08           = 0;
    fOffsetY       = 0.0f;
    fOffsetX       = 0.0f;
    vPosition      = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    fScaledWidth   = 0.0f;
    fScaledHeight  = 0.0f;
}

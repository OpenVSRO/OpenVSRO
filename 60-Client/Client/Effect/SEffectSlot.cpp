#include "SEffectSlot.h"
#include "Client/Skill/SSkillEffectTarget.h"
#include "Client/Object/ICompoundObj.h"

namespace
{
    const WORD   kAlphaOpaque           = 255;
    const float  kNoFadeSeconds         = 0.0001f;   // below the 1 ms of SEffectFade::Init: no fade
    const double kMillisecondsPerSecond = 1000.0;
}

// 0xA48D40
SEffectSlot::SEffectSlot()
{
    fade.fProgress = 1.0f;
    fade.wAlpha    = kAlphaOpaque;
    fade.wTo       = kAlphaOpaque;
    fade.wFrom     = kAlphaOpaque;
    fade.nRange    = 0;
    fade.bDone     = 1;
}

// 0xA480E0
void SEffectSlot::FadeIn(WORD wMilliseconds)
{
    if (wMilliseconds)
    {
        fade.Init(0, (float)(wMilliseconds / kMillisecondsPerSecond));
        const WORD wStart = fade.wAlpha;
        fade.fProgress = 0.0f;
        fade.bDone     = 0;
        fade.wTo       = kAlphaOpaque;
        fade.wFrom     = wStart;
        fade.nRange    = (short)(kAlphaOpaque - wStart);
        if (pEffect)
            pEffect->SetAlpha(0);
    }
    else
    {
        fade.Init(kAlphaOpaque, kNoFadeSeconds);
        if (pEffect)
            pEffect->SetAlpha(kAlphaOpaque);
    }
}

// 0xA48190
int SEffectSlot::FadeOut(WORD wMilliseconds)
{
    if (wMilliseconds)
    {
        fade.Init(kAlphaOpaque, (float)(wMilliseconds / kMillisecondsPerSecond));
        const WORD wStart = fade.wAlpha;
        fade.fProgress = 0.0f;
        fade.wFrom     = wStart;
        fade.bDone     = 0;
        fade.wTo       = 0;
        fade.nRange    = (short)-wStart;
    }
    return 1;
}

// 0xA47EE0
void ComputeAttachedEffectTransform(ICompoundObj* pModel, const SSkillEffectTarget* pTarget,
                                    D3DXMATRIX* pTransform)
{
    *pTransform = *static_cast<const D3DXMATRIX*>(pModel->GetTransform());
    const D3DXVECTOR3 vModelPos(pTransform->_41, pTransform->_42, pTransform->_43);
    pTransform->_41 = 0.0f;
    pTransform->_42 = 0.0f;
    pTransform->_43 = 0.0f;

    // The offset turned by the model's rotation (0x410C30).
    D3DXVECTOR3 vOffset;
    if (pTarget->pOffset)
        D3DXVec3TransformCoord(&vOffset, pTarget->pOffset, pTransform);

    if (pTarget->pName)
    {
        const D3DXMATRIX* pNode = static_cast<const D3DXMATRIX*>(pModel->FindNodeTransform(*pTarget->pName));
        if (pNode)
        {
            D3DXMATRIX matOnNode;
            D3DXMatrixMultiply(&matOnNode, pNode, pTransform);   // 0x55EBD0
            *pTransform = matOnNode;
            if (!(pTarget->wKind & SSkillEffectTarget::KIND_KEEP_NODE_ROTATION))
            {
                // Only the node's position: the rotation part becomes the identity.
                pTransform->_11 = 1.0f; pTransform->_12 = 0.0f; pTransform->_13 = 0.0f; pTransform->_14 = 0.0f;
                pTransform->_21 = 0.0f; pTransform->_22 = 1.0f; pTransform->_23 = 0.0f; pTransform->_24 = 0.0f;
                pTransform->_31 = 0.0f; pTransform->_32 = 0.0f; pTransform->_33 = 1.0f; pTransform->_34 = 0.0f;
            }
        }
    }

    if (pTarget->pOffset)
    {
        pTransform->_41 += vOffset.x;
        pTransform->_42 += vOffset.y;
        pTransform->_43 += vOffset.z;
    }
    pTransform->_41 += vModelPos.x;
    pTransform->_42 += vModelPos.y;
    pTransform->_43 += vModelPos.z;
}

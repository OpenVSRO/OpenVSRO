#include "SActiveEffect.h"
#include "Client/Skill/SSkillEffectPhase.h"
#include "Client/Skill/SSkillEffectTarget.h"
#include "Client/Object/ICompoundObj.h"
#include "Client/Object/CEntityManager.h"                     // g_pEntityManager: FindEntity / DeferEntityRemoval
#include "gfxmainframe/Time/FrameTime.h"         // g_fElapsedTime (0x0110F7FC), g_nFrameTickDelta (0x0110F7F4)
#include "Client/World/Navigation/NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)

// --- unported callees ---------------------------------------------------------------------------------------

// 0xA481F0
void SActiveEffect::StartRandomizedFade()
{
    wRandomValue = (WORD)RandomInRange(pPhase->wColumn12, pPhase->wColumn14);
    FadeIn(pPhase->wColumn0A);
}

// 0xA48690
int SActiveEffect::FadeOutAll()
{
    FadeOut(pPhase->wColumn0A);
    if (pChildren)
    {
        for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
            it->FadeOut(pPhase->wColumn0A);
    }
    return 0;
}

// 0xA48700
void SActiveEffect::StopChildEffects()
{
    if (!pChildren)
        return;
    for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
    {
        if (it->pEffect)
            it->pEffect->SetLoop(0);
    }
}

// 0xA48760
int SActiveEffect::UpdateChildEffects()
{
    if (!pChildren)
        return 0;

    int bRunning = 0;
    for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
    {
        SEffectSlot& child = *it;
        if (!child.fade.bDone)
        {
            child.fade.Update(g_fElapsedTime);
            if (child.pEffect)
                child.pEffect->SetAlpha((BYTE)child.fade.wAlpha);
            if (child.fade.bDone)
            {
                // Faded out: the effect is released.
                if (child.pEffect)
                {
                    child.pEffect->Release();
                    child.pEffect = NULL;
                }
                continue;
            }
        }
        if (!child.pEffect)
            continue;

        if (pModel)
        {
            D3DXMATRIX matTransform;
            D3DXMatrixIdentity(&matTransform);
            ComputeAttachedEffectTransform(pModel, child.pTarget, &matTransform);
            child.pEffect->SetTransform(&matTransform);
        }
        if (child.pEffect->Update(g_nFrameTickDelta))
            bRunning = 1;
        else
            child.pEffect = NULL;   // the effect ended (not released here)
    }
    return bRunning;
}

// 0xA48890
void SActiveEffect::RenderChildEffects()
{
    if (!pChildren)
        return;
    for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
    {
        if (it->pEffect)
            it->pEffect->Render();
    }
}

// 0xA488F0
void SActiveEffect::ClearChildEffects()
{
    if (dwEntityId)
    {
        // BUG(CL-1963): the entity is removed without checking that it still exists.
        g_pEntityManager->DeferEntityRemoval(g_pEntityManager->FindEntity(dwEntityId));
        dwEntityId = 0;
    }
    if (pChildren)
    {
        for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
        {
            if (it->pEffect)
                it->pEffect->Release();
        }
        delete pChildren;   // the vector's buffer (0x402AE0), then the vector object (free)
        pChildren = NULL;
    }
}

// 0xA4BC60
void SActiveEffect::EnsureChildStorage()
{
    if (!pChildren)
        pChildren = new LVector<SEffectSlot>::Type;   // operator new(0x10); NULL when it fails
}

#include "CEffectParticle.h"
#include <string.h>
#include "Client/Object/CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the frame counter and the frame time

// The particle-effect runtime at +0x54 (a foreign EasyFx object; CRTModParticle.cpp models its whole
// vtable). Slot 1 (render), slot 2 (stop) and slot 9 (set alpha) are reached from here.
struct SParticleRuntimeStopView
{
    struct Vtbl
    {
        void* reserved00;                                                          // +0x00 update
        int (__thiscall* Render)(SParticleRuntimeStopView* pRuntime);              // +0x04
        int (__thiscall* Stop)(SParticleRuntimeStopView* pRuntime);                // +0x08
        void* reserved0C[6];                                                       // +0x0C..+0x20
        void (__thiscall* SetAlpha)(SParticleRuntimeStopView* pRuntime, BYTE alpha);   // +0x24
    };
    const Vtbl* vtbl;
};

// 0x0C815B0: the original zero-fills the transform and sets it to identity, initialises the scalar
// state and the inline name, then redundantly zero-fills and re-identities the transform a second time.
// Both passes are preserved verbatim for byte-exactness.
CEffectParticle::CEffectParticle()
{
    memset(m_transform, 0, 0x40u);
    m_transform[15] = 1.0f;
    m_transform[10] = 1.0f;
    m_transform[5]  = 1.0f;
    m_transform[0]  = 1.0f;

    // m_name default-constructs to the empty inline state.
    m_field5C = 0;
    m_field54 = 0;
    m_field50 = 0;
    m_fieldAC = 0;
    m_fieldB0 = 0;
    m_fieldCC = 0;
    m_fieldB4 = 0;
    m_flag4C = 0;
    m_flag08 = 0;

    memset(m_transform, 0, 0x40u);
    m_transform[15] = 1.0f;
    m_transform[10] = 1.0f;
    m_transform[5]  = 1.0f;
    m_transform[0]  = 1.0f;

    m_fieldB8 = 0;
    m_fieldBC = 0;
    m_fieldC4 = 0;
    m_fieldC8 = 0;
}

// 0x0C81530: reinstall the vptr, release the referenced foreign object; the name's heap buffer is freed
// by m_name's implicit destructor after this body.
CEffectParticle::~CEffectParticle()
{
    ReleaseRuntime();
}

// 0xC80EF0
void CEffectParticle::ReleaseRuntime()
{
    m_fieldB4 = 0;
    if (m_field54)
    {
        SParticleRuntimeStopView* pRuntime = static_cast<SParticleRuntimeStopView*>(m_field54);
        pRuntime->vtbl->Stop(pRuntime);
        m_field54 = NULL;
    }
    gap_58 = 0;
    m_field50 = 0;
}

// 0xC81080
void CEffectParticle::UpdateVisibilityAlpha(BOOL bVisible)
{
    // Fade by 1.5 alpha steps per elapsed unit: in while visible, out while hidden (from the last frame).
    const int nStep = static_cast<int>(static_cast<double>(g_GlobalObj.GetOption1D8()) * 1.5);
    m_fieldBC = bVisible;
    if (bVisible)
    {
        const int nAlpha = m_flag4C + nStep;
        m_flag4C = static_cast<unsigned char>(nAlpha < 255 ? nAlpha : 255);
    }
    else
    {
        if (m_fieldB8 != static_cast<int>(g_GlobalObj.GetOption188()) - 1)
        {
            // Not drawn in the previous frame: hidden at once.
            m_flag4C = 0;
            m_fieldBC = 0;
            return;
        }
        const int nAlpha = m_flag4C - nStep;
        m_flag4C = static_cast<unsigned char>(nAlpha > 0 ? nAlpha : 0);
    }
    if (m_field54)
    {
        SParticleRuntimeStopView* pRuntime = static_cast<SParticleRuntimeStopView*>(m_field54);
        pRuntime->vtbl->SetAlpha(pRuntime, m_flag4C);
    }
    m_fieldB8 = static_cast<int>(g_GlobalObj.GetOption188());
}

// 0xC81130
void CEffectParticle::RenderVisibleRuntime()
{
    if (m_field54 && m_flag4C)
    {
        SParticleRuntimeStopView* pRuntime = static_cast<SParticleRuntimeStopView*>(m_field54);
        pRuntime->vtbl->Render(pRuntime);
    }
}

// 0xC81180
void CEffectParticle::TickVisibilityAlpha()
{
    UpdateVisibilityAlpha(m_fieldBC);
}

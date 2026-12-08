#include "sIFStaticFade.h"
#include "Client/Interface/CIFWnd.h"      // the faded window: its CTextBoard alpha

namespace
{
    // sFadeBase::GetPhase
    const int kPhaseFadeIn  = 0;
    const int kPhaseHold    = 1;
    const int kPhaseFadeOut = 2;
    const unsigned char kAlphaOpaque = 255;
}

// 0x507230
sIFStaticFade::sIFStaticFade()
{
    ResetTimings();
}

// 0x5048F0
sIFStaticFade::~sIFStaticFade()
{
}

// 0x504900 (slot 0)
int sIFStaticFade::ResetTimings()
{
    const int nResult = sFadeBase::ResetTimings();
    m_pStatic = NULL;
    return nResult;
}

// 0x504910 (slot 1)
void sIFStaticFade::OnFinished()
{
    if ( m_pStatic )
    {
        CGWnd::DestroyWnd(m_pStatic);
        m_pStatic = NULL;
    }
}

// 0x504930 (slot 2)
int sIFStaticFade::Update(int nDeltaMs)
{
    CIFWnd* pStatic = m_pStatic;
    if ( !pStatic )
        return 0;
    m_currentTime += nDeltaMs;
    CTextBoard* pBoard = pStatic;
    switch ( GetPhase() )
    {
    case kPhaseFadeIn:
        pBoard->SetAlpha(GetFadeInAlpha());
        return 1;
    case kPhaseHold:
        pBoard->SetAlpha(kAlphaOpaque);
        return 1;
    case kPhaseFadeOut:
        pBoard->SetAlpha(GetFadeOutAlpha());
        return 1;
    default:
        OnFinished();
        return 0;
    }
}

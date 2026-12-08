#include "sFadeBase.h"

// 0x504710 (vftable slot 0)
int sFadeBase::ResetTimings()
{
    m_currentTime = 0;
    m_fadeInDuration = 0;
    m_holdDuration = 0;
    m_fadeOutDuration = 0;
    return 0;
}

// nullsub 0x504720 (vftable slot 1)
void sFadeBase::OnFinished()
{
}

// 0x504730 (vftable slot 2): default implementation returns 1 and ignores the argument.
int sFadeBase::Update(int /*deltaTime*/)
{
    return 1;
}

// 0x507200
sFadeBase::sFadeBase()
{
    // The compiler installs the vptr, then the constructor tail-calls ResetTimings.
    ResetTimings();
}

// 0x504700: the original only reinstalls the vptr (no field cleanup, no free).
sFadeBase::~sFadeBase()
{
}

// 0x504740: alpha during the fade-in. When current progress is positive, alpha ramps from 0 to 255 as
// current time approaches the fade-in duration; the x87 conversion truncates toward zero. EAX is a byte.
char sFadeBase::GetFadeInAlpha()
{
    int fadeIn = m_fadeInDuration;
    if ( fadeIn - m_currentTime < fadeIn )
    {
        int alpha = 255 - (int)((double)(m_fadeInDuration - m_currentTime)
                                / (double)(unsigned int)fadeIn * 255.0);
        if ( alpha > 255 )
            alpha = (unsigned char)-1;
        return (char)alpha;
    }
    return (char)-1;
}

// 0x5047B0: alpha during the fade-out, derived from the remaining time past the fade-in and hold.
char sFadeBase::GetFadeOutAlpha()
{
    unsigned int fadeOut = (unsigned int)m_fadeOutDuration;
    int remaining = (int)(fadeOut + m_fadeInDuration + m_holdDuration - m_currentTime);
    if ( remaining < 0 )
        return -1;
    int alpha = (int)((double)remaining / (double)fadeOut * 255.0);
    return alpha < 0 ? 0 : (char)alpha;
}

// 0x504820: 0 before fade-in, 1 during hold, 2 during fade-out, 3 once fully elapsed.
int sFadeBase::GetPhase()
{
    unsigned int current = (unsigned int)m_currentTime;
    unsigned int fadeInEnd = (unsigned int)m_fadeInDuration;
    if ( current <= fadeInEnd )
        return 0;
    int hold = m_holdDuration;
    if ( current > (unsigned int)(hold + fadeInEnd) )
        return ((unsigned int)(fadeInEnd + hold + m_fadeOutDuration) < current) + 2;
    return 1;
}

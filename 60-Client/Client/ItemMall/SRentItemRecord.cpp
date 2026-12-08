#include "SRentItemRecord.h"

#include "Client/CGame.h"          // g_Game.GetCurrentServerTimeT

// 0x8BA920
bool SRentItemRecord::IsDurationRunning() const
{
    return (dwFlags & RENT_FLAG_DURATION) != 0 && dwState == RENT_STATE_ACTIVE;
}

// 0x8BA940
__int64 SRentItemRecord::DecreaseDuration(int nElapsedMs)
{
    if (!IsDurationRunning())
        return -1;
    if (IsCountingDown())
        n64Duration -= nElapsedMs;
    if (n64Duration < 0)
        n64Duration = 0;
    return n64Duration;
}

// 0x8BA990. quirk: a time exactly at tBegin (or at tEnd) leaves the period test undecided -- the
// state stays unlimited unless the duration term decides it.
void SRentItemRecord::UpdateState()
{
    __time32_t tNow = g_Game.GetCurrentServerTimeT();
    SetState(RENT_STATE_UNLIMITED);
    if (dwFlags & RENT_FLAG_PERIOD)
    {
        if (tNow < tBegin)
        {
            SetState(RENT_STATE_NOT_YET);
            return;
        }
        if (tNow > tBegin && tNow < tEnd)
        {
            SetState(RENT_STATE_ACTIVE);
        }
        else if (tNow > tEnd)
        {
            SetState(RENT_STATE_EXPIRED);
            return;
        }
    }
    if (dwFlags & RENT_FLAG_DURATION)
    {
        if (n64Duration > 0)
            SetState(RENT_STATE_ACTIVE);
        else
            SetState(RENT_STATE_EXPIRED);
    }
}

// 0x8BAA10
bool SRentItemRecord::IsSameTerms(const SRentItemRecord& other) const
{
    return dwFlags == other.dwFlags
        && (dwFlags & RENT_FLAG_DURATION) == 0
        && (dwFlags != RENT_FLAG_PERIOD || (tBegin == other.tBegin && tEnd == other.tEnd));
}

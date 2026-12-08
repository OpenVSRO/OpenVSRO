#include "SSkillResult.h"
#include <string.h>                             // memset / memcpy
#include "Client/Character/SHealthUpdate.h"
#include "Client/Net/MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes (0x4F7220)

namespace
{
    // The type byte: bit 7 marks the victim's death, the rest is the hit type.
    const BYTE kTypeKilledBit = 0x80;
    const BYTE kTypeMask      = 0x7F;
    // The hit types with a payload.
    enum
    {
        HIT_PLAIN     = 0,
        HIT_KNOCKBACK = SSkillResult::TYPE_KNOCKBACK,
        HIT_PUSH      = SSkillResult::TYPE_PUSH,
        HIT_NO_DAMAGE = SSkillResult::TYPE_NO_DAMAGE,
    };

    // A place of the packet: the region, then the position as three integers.
    void ReadPlace(CMsgStreamBuffer* pMsg, WORD* pwRegion, D3DXVECTOR3* pvPosition)
    {
        int anPosition[3] = { 0, 0, 0 };
        pMsg->ReadBytes(pwRegion, sizeof(WORD));
        pMsg->ReadBytes(anPosition, sizeof(anPosition));
        pvPosition->x = (float)anPosition[0];
        pvPosition->y = (float)anPosition[1];
        pvPosition->z = (float)anPosition[2];
    }
}

SSkillResult::SSkillResult()
{
    memset(this, 0, sizeof(*this));
}

SSkillResult::SSkillResult(const SSkillResult& other)
{
    memcpy(this, &other, sizeof(*this));
    if (pRef)
        ++pRef->nPendingHits;
}

SSkillResult& SSkillResult::operator=(const SSkillResult& other)
{
    if (this != &other)
    {
        if (other.pRef)
            ++other.pRef->nPendingHits;
        ReleaseHealthUpdate();
        memcpy(this, &other, sizeof(*this));
    }
    return *this;
}

SSkillResult::~SSkillResult()
{
    ReleaseHealthUpdate();
}

void SSkillResult::ReleaseHealthUpdate()
{
    if (!pRef)
        return;
    pRef->Release();
    pRef        = NULL;
    dwTargetGID = 0;
}

// 0xA55E00
void SSkillResult::Read(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&byType, sizeof(BYTE));
    byKilled = (byType & kTypeKilledBit) != 0;
    byType  &= kTypeMask;

    // The flags byte and the damage share one dword (flags in the low byte).
    DWORD dwFlagsAndDamage = 0;
    DWORD dwValue          = 0;   // BUG(CL-1967): the original reads into its argument slot (stale bits)
    switch (byType)
    {
    case HIT_PLAIN:
        pMsg->ReadBytes(&dwFlagsAndDamage, sizeof(DWORD));
        pMsg->ReadBytes(&dwValue, sizeof(DWORD));
        break;
    case HIT_KNOCKBACK:
        pMsg->ReadBytes(&dwFlagsAndDamage, sizeof(DWORD));
        pMsg->ReadBytes(&dwValue, sizeof(DWORD));
        ReadPlace(pMsg, &wKnockRegion, &vKnockPos);
        break;
    case HIT_PUSH:
        pMsg->ReadBytes(&dwFlagsAndDamage, sizeof(DWORD));
        pMsg->ReadBytes(&dwValue, sizeof(DWORD));
        ReadPlace(pMsg, &wPushRegion, &vPushPos);
        break;
    case HIT_NO_DAMAGE:
        // Two words into the same slot: only the second one stays (exact).
        pMsg->ReadBytes(&dwFlagsAndDamage, sizeof(DWORD));
        pMsg->ReadBytes(&dwValue, sizeof(WORD));
        pMsg->ReadBytes(&dwValue, sizeof(WORD));
        byKilled = 0;
        break;
    default:
        break;
    }
    byFlags = (BYTE)dwFlagsAndDamage;
    nDamage = (int)(dwFlagsAndDamage >> 8);
    dwExtra = dwValue;
}

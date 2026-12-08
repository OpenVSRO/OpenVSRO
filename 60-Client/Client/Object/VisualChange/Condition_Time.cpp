#include "Condition_Time.h"

#include "Client/Object/Character/CICharactor.h"       // the character the visual change applies to
#include "Client/Object/Deco/CIDecoSkill.h"
#include "Client/Effect/GlobalEffectManager.h"   // ResolveNameToId (0xA950A0)

// 0x4E8120
CharacterVisualChange::Condition_Time::Condition_Time()
{
    m_dwLastInRange = 0;
    m_wStartHour    = 0;
    m_wEndHour      = 0;
    m_dwResourceIdA = 0;
    m_dwResourceIdB = 0;
}

// 0x4E8EE0 (vftable slot 2)
bool CharacterVisualChange::Condition_Time::MatchesCondition(const Condition* pOther)
{
    if (!Condition_ItemCodeName::MatchesCondition(pOther))
        return false;
    const Condition_Time* pQuery = static_cast<const Condition_Time*>(pOther);
    return OverlapsHours(pQuery->m_wStartHour, pQuery->m_wEndHour);
}

// 0x4EB810 (vftable slot 3)
bool CharacterVisualChange::Condition_Time::LoadArguments(
    const LVector<int>::Type* pInts, const LVector<LWString>::Type* pTokens)
{
    if (!Condition_ItemCodeName::LoadArguments(pInts, pTokens))
        return false;
    if (pInts->size() < 2)        // quirk: requires 2 ints but reads only int[0]
        return false;
    if (pTokens->size() < 4)      // quirk: requires 4 tokens but reads only token[1] and token[2]
        return false;

    const LWString& strResA = (*pTokens)[1];
    if (!strResA.empty())
        m_dwResourceIdA = ResolveNameToId(strResA.c_str(), NULL);

    const LWString& strResB = (*pTokens)[2];
    if (!strResB.empty())
        m_dwResourceIdB = ResolveNameToId(strResB.c_str(), NULL);

    const int nPackedHours = (*pInts)[0];
    m_wStartHour = (WORD)((nPackedHours >> 8) & 0xFF);   // high byte
    m_wEndHour   = (WORD)(nPackedHours & 0xFF);          // low  byte
    return m_wStartHour <= 24 && m_wEndHour <= 24;
}

// 0x4E9340 (vftable slot 4)
int CharacterVisualChange::Condition_Time::EvaluatePrimary(CICharactor* pChar)
{
    if (ApplyVisualResource(pChar, m_dwResourceIdA) != 1)
        return 0;
    if (ApplyVisualResource(pChar, m_dwResourceIdB) != 1)
        return 0;
    return 1;
}

// 0x4E9380 (vftable slot 5)
int CharacterVisualChange::Condition_Time::EvaluateSecondary(CICharactor* pChar)
{
    // quirk: asymmetric — resource A is REMOVED but resource B is APPLIED (not removed). Preserved.
    if (RemoveVisualResource(pChar, m_dwResourceIdA) != 1)
        return 0;
    if (ApplyVisualResource(pChar, m_dwResourceIdB) != 1)
        return 0;
    return 1;
}

// 0x4E8F10 (non-virtual)
int CharacterVisualChange::Condition_Time::MatchesTimeRange(const Condition* pGameTime)
{
    if (!MatchesTag(pGameTime))
        return 0;
    const Condition_Time* pQuery = static_cast<const Condition_Time*>(pGameTime);
    return OverlapsHours(pQuery->m_wStartHour, pQuery->m_wEndHour) ? 1 : 0;
}

// 0x4E8660 helper
bool CharacterVisualChange::Condition_Time::OverlapsHours(WORD wQueryStart, WORD wQueryEnd) const
{
    const unsigned int maskThis  = HourMask(m_wStartHour, m_wEndHour);
    const unsigned int maskQuery = HourMask(wQueryStart, wQueryEnd);
    return (maskThis & maskQuery) != 0;
}

unsigned int CharacterVisualChange::Condition_Time::HourMask(WORD wFrom, WORD wTo)
{
    // BUG: the shift count is (hour - 1); hour 0 (accepted by LoadArguments, which allows <= 24) shifts
    // by -1, which x86 masks to 31, so 1 << 31. Reproduced as written; VC emits the same variable shl.
    const unsigned int uLow = (1u << (wFrom - 1)) - 1;
    if (wFrom <= wTo)
        return ((1u << wTo) - 1) ^ uLow;
    return ((1u << wTo) - 1) | (0xFFFFFFu ^ uLow);   // wrap-around window
}

// 0x4E86F0 (static)
int CharacterVisualChange::Condition_Time::RemoveVisualResource(CICharactor* pChar, int nResourceId)
{
    if (!pChar || !nResourceId)
        return 0;
    pChar->RemoveAttachedEntitiesWithId(nResourceId);
    return 1;
}

// 0x4E8F40 (static)
int CharacterVisualChange::Condition_Time::ApplyVisualResource(CICharactor* pChar, int nResourceId)
{
    if (!pChar)
        return 0;
    if (!nResourceId)
        return 0;
    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    if (!pDeco)
        return 0;
    pDeco->StartSkillActionById(0, pChar, nResourceId, 0, 0, 0);
    pChar->AddAttachedEntity(pDeco);
    return 1;
}

#include "Condition_TID.h"

// 0x4E7FD0
CharacterVisualChange::Condition_TID::Condition_TID()
{
    m_dwTypeId = 0;
}

// 0x4E8570 (vftable slot 2)
bool CharacterVisualChange::Condition_TID::MatchesCondition(const Condition* pOther)
{
    if (!Condition::MatchesCondition(pOther))
        return false;
    return m_dwTypeId == static_cast<const Condition_TID*>(pOther)->m_dwTypeId;
}

// 0x4EB540 (vftable slot 3)
bool CharacterVisualChange::Condition_TID::LoadArguments(const LVector<int>::Type* pInts,
                                                         const LVector<LWString>::Type* pTokens)
{
    if (pInts->size() < 1)
        return false;
    m_dwTypeId = (*pInts)[0];
    return true;
}

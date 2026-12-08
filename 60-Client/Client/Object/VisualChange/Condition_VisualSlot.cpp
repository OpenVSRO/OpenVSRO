#include "Condition_VisualSlot.h"

// 0x4E8020
CharacterVisualChange::Condition_VisualSlot::Condition_VisualSlot()
{
    m_dwVisualSlot = 0;
}

// 0x4E85A0 (vftable slot 2)
bool CharacterVisualChange::Condition_VisualSlot::MatchesCondition(const Condition* pOther)
{
    if (!Condition_TID::MatchesCondition(pOther))
        return false;
    return m_dwVisualSlot == static_cast<const Condition_VisualSlot*>(pOther)->m_dwVisualSlot;
}

// 0x4EB580 (vftable slot 3)
bool CharacterVisualChange::Condition_VisualSlot::LoadArguments(const LVector<int>::Type* pInts,
                                                                const LVector<LWString>::Type* pTokens)
{
    if (!Condition_TID::LoadArguments(pInts, pTokens))
        return false;
    if (pInts->size() < 2)
        return false;
    m_dwVisualSlot = (*pInts)[1];
    return true;
}

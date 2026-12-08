#include "Condition_ItemCodeName.h"

#include "Client/Data/RefShopLookups.h"   // g_GlobalDataManager.FindObjectRecordByCodeName (0x9461A0 / 0xEEDF08)

// 0x4E80D0
CharacterVisualChange::Condition_ItemCodeName::Condition_ItemCodeName()
{
    m_dwItemId = 0;
}

// 0x4E8630 (vftable slot 2)
bool CharacterVisualChange::Condition_ItemCodeName::MatchesCondition(const Condition* pOther)
{
    if (!Condition::MatchesCondition(pOther))
        return false;
    return m_dwItemId == static_cast<const Condition_ItemCodeName*>(pOther)->m_dwItemId;
}

// 0x4EB700 (vftable slot 3)
bool CharacterVisualChange::Condition_ItemCodeName::LoadArguments(
    const LVector<int>::Type* pInts, const LVector<LWString>::Type* pTokens)
{
    if (pTokens->size() < 2)
        return false;

    // The original copies token[0] into a temporary wide string (assign(str, 0, npos)); the SEH frame
    // tears it down on the way out. A real LWString copy reproduces both the copy and the teardown.
    LWString strCode((*pTokens)[0]);
    SObjectDefinition* pRef = g_GlobalDataManager.FindObjectRecordByCodeName(strCode);
    if (!pRef)
        return false;
    m_dwItemId = pRef->dwID;
    return true;
}

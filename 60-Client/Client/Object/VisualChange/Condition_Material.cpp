#include "Condition_Material.h"

// 0x4E81A0
CharacterVisualChange::Condition_Material::Condition_Material()
{
    m_dwMaterial = 0;
}

// 0x4E8720 (vftable slot 2)
bool CharacterVisualChange::Condition_Material::MatchesCondition(const Condition* pOther)
{
    if (!Condition::MatchesCondition(pOther))
        return false;
    return m_dwMaterial == static_cast<const Condition_Material*>(pOther)->m_dwMaterial;
}

// 0x4EB940 (vftable slot 3)
bool CharacterVisualChange::Condition_Material::LoadArguments(const LVector<int>::Type* pInts,
                                                              const LVector<LWString>::Type* pTokens)
{
    if (pInts->size() < 2)   // quirk: needs 2 ints but reads only int[0]
        return false;
    m_dwMaterial = (*pInts)[0];
    return true;
}

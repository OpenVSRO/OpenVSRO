#include "Condition_SkillCodeName.h"

#include "Client/Object/Character/CICharactor.h"       // the character the visual change applies to
#include "Client/Object/Deco/CIDecoSkill.h"
#include "Client/Effect/GlobalEffectManager.h"   // ResolveNameToId (0xA950A0)

// 0x4E8070
CharacterVisualChange::Condition_SkillCodeName::Condition_SkillCodeName()
{
    m_value        = 3;
    m_dwFlag       = 0;
    m_dwVisualId   = 0;
    m_dwSkillId    = 0;
    m_dwResourceId = 0;
}

// 0x4E85D0 (vftable slot 2)
bool CharacterVisualChange::Condition_SkillCodeName::MatchesCondition(const Condition* pOther)
{
    if (!Condition::MatchesCondition(pOther))
        return false;
    return m_dwSkillId == static_cast<const Condition_SkillCodeName*>(pOther)->m_dwSkillId;
}

// 0x4EB5D0 (vftable slot 3)
bool CharacterVisualChange::Condition_SkillCodeName::LoadArguments(
    const LVector<int>::Type* pInts, const LVector<LWString>::Type* pTokens)
{
    if (pInts->size() < 2)
        return false;
    if (pTokens->size() < 2)
        return false;

    if ((*pInts)[0] != 0)
        m_dwFlag = 1;

    const int nVisualId = (*pInts)[1];
    if (nVisualId != 0)
        m_dwVisualId = nVisualId;

    const LWString& strSkill = (*pTokens)[0];
    if (!strSkill.empty())
        m_dwSkillId = ResolveNameToId(strSkill.c_str(), NULL);

    const LWString& strResource = (*pTokens)[1];
    if (!strResource.empty())
        m_dwResourceId = ResolveNameToId(strResource.c_str(), NULL);

    return m_dwSkillId != 0;   // quirk: succeeds only when the skill code name resolved
}

// 0x4E92F0 (vftable slot 4)
int CharacterVisualChange::Condition_SkillCodeName::EvaluatePrimary(CICharactor* pChar)
{
    if (!pChar)
        return 0;
    if (m_dwVisualId)
    {
        pChar->AddActionFlags(1);
        pChar->m_dwVisualId = m_dwVisualId;
    }
    ApplyVisualResource(pChar, m_dwResourceId);
    return 1;
}

// 0x4E8E20 (vftable slot 5)
int CharacterVisualChange::Condition_SkillCodeName::EvaluateSecondary(CICharactor* pChar)
{
    if (!pChar)
        return 0;
    if (m_dwFlag == 1)
    {
        // Stop the model's colour fade (ICompoundObj slot 19).
        CCObjAnimation* pAnimation = pChar->m_pAnimation;
        if (pAnimation && pAnimation->m_pAnim)
            pAnimation->m_pAnim->StopMovementInterpolation();
    }
    if (m_dwVisualId)
    {
        pChar->ToggleActionFlags(1);
        pChar->m_dwVisualId = 0;
    }
    RemoveVisualResource(pChar, m_dwResourceId);
    return 1;
}

// 0x4E8600 (static)
int CharacterVisualChange::Condition_SkillCodeName::RemoveVisualResource(CICharactor* pChar, int nResourceId)
{
    if (!pChar || !nResourceId)
        return 0;
    pChar->RemoveAttachedEntitiesWithId(nResourceId);
    return 1;
}

// 0x4E8E90 (static)
int CharacterVisualChange::Condition_SkillCodeName::ApplyVisualResource(CICharactor* pChar, int nResourceId)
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

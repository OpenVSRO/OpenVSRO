#include "CObjTime.h"

#include "Client/Object/VisualChange/Condition_GameTime.h"             // the owned condition class (Condition_* batch)
#include "Client/Object/Character/CICharactor.h"                    // the CICharactor list (CClassLink<CICharactor> at +0x274)
#include "Client/Object/Character/CICUser.h"                        // g_CICUserRuntimeClass (0xEF1BC0)
#include "CCObjCharacter.h"                 // the character model (HasItemVisual, Add/RemoveAttachedVisual)

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E9D20
CharacterVisualChange::CObjTime::CObjTime()
{
}

// 0x4E9D40 (vftable slot 5)
Condition* CharacterVisualChange::CObjTime::CreateCondition()
{
    return new CharacterVisualChange::Condition_GameTime;   // 0x4E8390 ctor, m_value = 7 (null-guarded new)
}

// 0x4EA490 (vftable slot 6)
VisualData* CharacterVisualChange::CObjTime::CreateVisualData()
{
    return new VisualData;
}

// 0x4E93C0 (vftable slot 1): on a game-time range transition, apply or restore this object's visual
// across every live character in the global list. pGameTime is the current game-time condition.
int CharacterVisualChange::CObjTime::RejectRequest(const Condition* pGameTime)
{
    // A CObjTime always owns a Condition_GameTime (CreateCondition), a Condition_Time.
    CharacterVisualChange::Condition_Time* pCond = static_cast<CharacterVisualChange::Condition_Time*>(m_pCondition);

    // BUG: the binary evaluates the match before the null tests below, so a null m_pCondition would
    // crash inside MatchesTimeRange (MatchesTag reads this->m_value). In practice a CObjTime always
    // owns a Condition_GameTime, so m_pCondition is set. Kept for behaviour-equivalence.
    int nInRange = pCond->MatchesTimeRange(pGameTime);
    if (!pGameTime || !m_pCondition || pCond->m_dwLastInRange == (DWORD)nInRange)
        return 0;   // no transition -> nothing to do

    // Every player character (the CICharactor list, IsKindOf CICUser) whose model remembers a visual of
    // the condition's item gets this object's visual applied (in range) or restored.
    typedef CClassLink<CICharactor> CharLink;
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CICharactor* pEntity = CONTAINING_RECORD(pLink, CICharactor, m_charLink);
        if (!pEntity->IsKindOf(&g_CICUserRuntimeClass))   // 0xB94B90
            continue;
        CCObjCharacter* pChar = static_cast<CCObjCharacter*>(pEntity->m_pAnimation);
        if (pChar && pChar->HasItemVisual(pCond->m_dwItemId) == 1)
        {
            if (nInRange == 1)
                pChar->AddAttachedVisual(m_dwID, 0);      // apply the visual
            else
                pChar->RemoveAttachedVisual(m_dwID, 0);   // restore the visual
            pChar->RefreshAnimation();                    // vtable slot 8
            if (pEntity->m_bAnimationStopped == 1)
                pChar->SetAnimationBlendTime(1, 0.0f);    // 0xA5AC80
        }
    }

    pCond->m_dwLastInRange = nInRange;
    return 1;
}

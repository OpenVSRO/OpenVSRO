#pragma once

// CDataManager.h: CharacterVisualChange::CDataManager, the live visual-change table used by the client.
// It derives CDataManagerCore (the owning map + id vector + the Find/Collect/Apply/Load logic) and adds
// m_wGameTime plus seven EMBEDDED Condition_* probe objects. The convenience finders write the query
// value into the matching embedded probe and delegate to the base CDataManagerCore::FindMatchingVisual
// / CollectMatchingObjectIds. RTTI .?AVCDataManager@CharacterVisualChange@@, vftable 0x00D81E50 (2 slots:
// slot 0 the scalar deleting destructor 0x4EDAB0, slot 1 the inherited Core::ApplyVisualChanges 0x4EC1F0).
// Object extent 0xB4. Nested forward-declared in CharacterVisualChange.h; defined out-of-line here (the
// same pattern as CDataManagerCore). A single global instance is built by a static initializer near
// 0xD65150 — out of scope here, only the class is reconstructed.

#include "CDataManagerCore.h"          // the polymorphic base (map, id vector, Find/Collect/Apply/Load)
#include "Condition_Item.h"            // the seven embedded condition probes (complete types required)
#include "Condition_Skill.h"
#include "Condition_Avartar.h"
#include "Condition_GameTime.h"
#include "Condition_AddAttach.h"
#include "Condition_DefaultCloth.h"
#include "Condition_OptimizeCloth.h"

// The game object passed to the skill-visual helpers; its model (CIObject::m_pAnimation, a
// CCObjCharacter for a character) is what the apply/restore helpers operate on.
class CIObject;

class CharacterVisualChange::CDataManager : public CharacterVisualChange::CDataManagerCore
{
public:
    // 0x4EDB90: run the base ctor, install the CDataManager vptr, set m_wGameTime = 0xFFFF and
    // default-construct the seven embedded Condition_* probes (each sets its own vptr + m_value).
    CDataManager();

    // 0x4EDAB0 (vftable slot 0, scalar deleting destructor): compiler-emitted. Destroys the seven
    // embedded probes (reverse order), then chains ~CDataManagerCore (0x4ED9D0). Adds nothing of its own.
    virtual ~CDataManager();

    // 0x4EC300 (index name SetSkillCondition — misnamed): set the AddAttach probe's item id and return
    // the id of the first registered object whose condition matches it (0 on none).
    DWORD FindAddAttachVisual(DWORD dwValue);

    // 0x4EC320 (index name SetAttachCondition — misnamed): same, on the DefaultCloth probe (type id).
    DWORD FindDefaultClothVisual(DWORD dwValue);

    // 0x4EC340 (index name SetTimeCondition — misnamed): same, on the OptimizeCloth probe (material id).
    DWORD FindOptimizeClothVisual(DWORD dwValue);

    // 0x4EC260: resolve an equipped item to its visual-change object. Reads the item's packed type id;
    // avatar items (type bits 0x680) query the Avartar probe (type id + avatar visual slot), ordinary
    // equippable items query the Item probe. 0 when the item is missing or not a visual-change item.
    DWORD FindVisualForItem(DWORD dwItemId);

    // 0x4EC2E0: query the GameTime probe for the given character visual slot key, using the manager's
    // current game time (m_wGameTime) as both window bounds.
    DWORD FindVisualForGameTime(int nSlotKey);

    // 0x4E8890 (index SetRegion; CPSMission's clock): the game hour wHour. Unchanged: 0. Otherwise the
    // GameTime probe takes the hour as its window and the visual changes of that hour are applied
    // (ApplyVisualChanges, slot 1); its result.
    int SetGameTime(WORD wHour);

    // 0x4ECD30: for every object matching skill id nValue, APPLY its visual to pEntity's owned character,
    // then refresh the character model. TRUE when applied, FALSE on a null/visual-less entity or no match.
    BOOL ApplyMatchingSkillVisuals(CIObject* pEntity, int nValue);

    // 0x4ECE40: the mirror of ApplyMatchingSkillVisuals — RESTORE each matching object's visual instead.
    BOOL RemoveMatchingSkillVisuals(CIObject* pEntity, int nValue);

public:
    WORD                    m_wGameTime;          // +0x20  current game time (0xFFFF = unset); 0x22 pad
    Condition_Item          m_condItem;           // +0x24  item-type probe            (m_value = 1)
    Condition_Skill         m_condSkill;          // +0x34  skill probe                (m_value = 3)
    Condition_Avartar       m_condAvartar;        // +0x50  avatar-item probe          (m_value = 2)
    Condition_GameTime      m_condGameTime;       // +0x64  game-time-window probe     (m_value = 7)
    Condition_AddAttach     m_condAddAttach;      // +0x84  add-attach probe           (m_value = 4)
    Condition_DefaultCloth  m_condDefaultCloth;   // +0x94  default-cloth probe        (m_value = 2)
    Condition_OptimizeCloth m_condOptimizeCloth;  // +0xA4  optimize-cloth probe       (m_value = 5)
};

C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_wGameTime) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_condItem) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_condSkill) == (sizeof(void*) == 8 ? 80 : 0x34));
C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_condAvartar) == (sizeof(void*) == 8 ? 112 : 0x50));
C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_condGameTime) == (sizeof(void*) == 8 ? 144 : 0x64));
C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_condAddAttach) == (sizeof(void*) == 8 ? 184 : 0x84));
C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_condDefaultCloth) == (sizeof(void*) == 8 ? 208 : 0x94));
C_ASSERT(offsetof(CharacterVisualChange::CDataManager, m_condOptimizeCloth) == (sizeof(void*) == 8 ? 232 : 0xA4));
C_ASSERT(sizeof(CharacterVisualChange::CDataManager) == (sizeof(void*) == 8 ? 256 : 0xB4));

// 0xEE73C0: the one instance, the character visual-change table (CGame::LoadGameData fills it).
extern CharacterVisualChange::CDataManager g_charVisualChangeData;

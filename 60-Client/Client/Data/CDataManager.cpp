#include "CDataManager.h"

#include "RefShopLookups.h"            // g_GlobalDataManager + GetItemData / SItemRecord (0x93F5F0)
#include "Client/Object/CIObject.h"                       // the entity and its model (m_pAnimation)
#include "Client/Object/CCObjCharacter.h"                 // AddAttachedVisual / RemoveAttachedVisual / RefreshAnimation

typedef CharacterVisualChange::Condition  Condition;

// 0xEE73C0: the character visual-change table (CGame::LoadGameData fills it).
CharacterVisualChange::CDataManager g_charVisualChangeData;

// 0x4EDB90: CDataManagerCore ctor (0x4EDB00) runs first, then the CDataManager vptr is installed and the
// members initialise. m_wGameTime starts 0xFFFF; each embedded Condition_* probe is default-constructed
// in declaration order (its ctor installs its own vptr and m_value). The two pad bytes at +0x22 are left
// as the compiler lays them out, matching the binary's embedded-member layout (sizeof 0xB4).
CharacterVisualChange::CDataManager::CDataManager()
    : m_wGameTime(0xFFFF)
{
}

// 0x4EDAB0 (vftable slot 0): compiler-emitted scalar deleting destructor. The embedded probes and the
// CDataManagerCore base tear themselves down; CDataManager owns no extra resource.
CharacterVisualChange::CDataManager::~CDataManager()
{
}

// 0x4EC300: set the AddAttach probe's matched item id, then return the first matching object's id.
DWORD CharacterVisualChange::CDataManager::FindAddAttachVisual(DWORD dwValue)
{
    m_condAddAttach.m_dwItemId = dwValue;          // Condition_ItemCodeName field (+0x90 = probe+0x0C)
    return FindMatchingVisual(&m_condAddAttach);
}

// 0x4EC320: set the DefaultCloth probe's matched type id, then return the first matching object's id.
DWORD CharacterVisualChange::CDataManager::FindDefaultClothVisual(DWORD dwValue)
{
    m_condDefaultCloth.m_dwTypeId = dwValue;       // Condition_TID field (+0xA0 = probe+0x0C)
    return FindMatchingVisual(&m_condDefaultCloth);
}

// 0x4EC340: set the OptimizeCloth probe's matched material id, then return the first matching object's id.
DWORD CharacterVisualChange::CDataManager::FindOptimizeClothVisual(DWORD dwValue)
{
    m_condOptimizeCloth.m_dwMaterial = dwValue;    // Condition_Material field (+0xB0 = probe+0x0C)
    return FindMatchingVisual(&m_condOptimizeCloth);
}

// 0x4EC260: resolve an item ref-id to its visual-change object id. Only equippable, non-stackable items
// of the right kind qualify; avatar items (type bits 0x680) use the Avartar probe (type id + avatar
// visual slot), every other qualifying item uses the Item probe.
DWORD CharacterVisualChange::CDataManager::FindVisualForItem(DWORD dwItemId)
{
    SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);   // 0x93F5F0 on g_GlobalDataManager
    if (!pItem)
        return 0;

    WORD wType = pItem->wTypeBits;             // packed TID bitfield at item+0x00
    if ((wType & 2) != 0 || (wType & 0x1C) != 0xC || (wType & 0x60) != 0x20)
        return 0;                                   // not an equippable visual-change item

    if ((wType & 0x780) == 0x680)                   // avatar item
    {
        m_condAvartar.m_dwTypeId     = wType;
        m_condAvartar.m_dwVisualSlot = pItem->dwItemCategoryMask;   // item+0x544
        return FindMatchingVisual(&m_condAvartar);
    }

    m_condItem.m_dwTypeId = wType;
    return FindMatchingVisual(&m_condItem);
}

// 0x4E8890
int CharacterVisualChange::CDataManager::SetGameTime(WORD wHour)
{
    if (wHour == m_wGameTime)
        return 0;
    m_wGameTime = wHour;
    m_condGameTime.m_wStartHour = wHour;
    m_condGameTime.m_wEndHour   = wHour;
    m_condGameTime.m_dwItemId   = 0;
    return ApplyVisualChanges(&m_condGameTime);
}

// 0x4EC2E0: query the GameTime probe for a character visual slot key, with the manager's current game
// time as both the window start and end hour.
DWORD CharacterVisualChange::CDataManager::FindVisualForGameTime(int nSlotKey)
{
    m_condGameTime.m_dwItemId   = nSlotKey;        // Condition_ItemCodeName field (+0x70 = probe+0x0C)
    m_condGameTime.m_wStartHour = m_wGameTime;     // probe+0x14
    m_condGameTime.m_wEndHour   = m_wGameTime;     // probe+0x16
    return FindMatchingVisual(&m_condGameTime);
}

// 0x4ECD30: collect every object whose condition matches skill id nValue and APPLY its visual to the
// entity's owned character, then run the character's refresh (vtable slot 8). FALSE when the entity has
// no character or nothing matches.
BOOL CharacterVisualChange::CDataManager::ApplyMatchingSkillVisuals(CIObject* pEntity, int nValue)
{
    if (!pEntity || !pEntity->m_pAnimation)
        return FALSE;

    m_condSkill.m_dwSkillId = nValue;              // Condition_SkillCodeName field (+0x48 = probe+0x14)

    ItemIdVector ids;
    CollectMatchingObjectIds(&m_condSkill, &ids);
    if (ids.empty())
        return FALSE;

    CCObjCharacter* pChar = static_cast<CCObjCharacter*>(pEntity->m_pAnimation);
    for (ItemIdVector::iterator it = ids.begin(); it != ids.end(); ++it)
        if (*it)
            pChar->AddAttachedVisual(*it, 0);      // apply this object's visual to the character

    pChar->RefreshAnimation();                     // vtable slot 8
    return TRUE;
}

// 0x4ECE40: the mirror of ApplyMatchingSkillVisuals, restoring each matching object's visual instead.
BOOL CharacterVisualChange::CDataManager::RemoveMatchingSkillVisuals(CIObject* pEntity, int nValue)
{
    if (!pEntity || !pEntity->m_pAnimation)
        return FALSE;

    m_condSkill.m_dwSkillId = nValue;              // Condition_SkillCodeName field (+0x48 = probe+0x14)

    ItemIdVector ids;
    CollectMatchingObjectIds(&m_condSkill, &ids);
    if (ids.empty())
        return FALSE;

    CCObjCharacter* pChar = static_cast<CCObjCharacter*>(pEntity->m_pAnimation);
    for (ItemIdVector::iterator it = ids.begin(); it != ids.end(); ++it)
        if (*it)
            pChar->RemoveAttachedVisual(*it, 0);   // restore this object's visual on the character

    pChar->RefreshAnimation();                     // vtable slot 8
    return TRUE;
}

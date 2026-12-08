#include "CItemEffect.h"

#include "Client/Object/Character/CICharactor.h"         // AddAttachedEntity
#include "Client/Object/Deco/CIDecoSkill.h"
#include "GlobalEffectManager.h"         // ResolveNameToId (0xA950A0)

class CIEntity;

// --- foreign (unported) entry points ----------------------------------------------------------------

// 0x95E3D0
CItemEffect::CItemEffect()
{
}

// 0x95E360
CItemEffect::~CItemEffect()
{
}

// 0x95E450
CItemEffect* CItemEffect::GetInstance()
{
    static CItemEffect s_itemEffect;        // 0xEEEAA8 (guard bit 0xEEEB78)
    return &s_itemEffect;
}

// 0x95E230
void CItemEffect::AddByItemCodeName(const SItemEffectEntry& entry, BYTE byCategory)
{
    m_hashByItemCodeName[byCategory].insert(std::make_pair(entry.strItemCodeName, entry));
}

// 0x95D610
void CItemEffect::AddByTypeID(const SItemEffectEntry& entry, BYTE byCategory)
{
    m_mapByTypeID[byCategory].insert(std::make_pair(entry.wTypeID, entry));
}

// 0x95D950. The code-name table wins over the TypeID table.
BOOL CItemEffect::AttachEffect(BYTE byCategory, LWString strItemCodeName, WORD wTypeID, CICharactor* pCharacter)
{
    if (!pCharacter)
        return FALSE;

    SItemEffectEntry entry;
    EntriesByName::iterator itName = m_hashByItemCodeName[byCategory].find(strItemCodeName);
    if (itName != m_hashByItemCodeName[byCategory].end())
    {
        entry = itName->second;
    }
    else
    {
        EntriesByTypeID::iterator itType = m_mapByTypeID[byCategory].find(wTypeID);
        if (itType == m_mapByTypeID[byCategory].end())
            return FALSE;
        entry = itType->second;
    }

    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    pDeco->StartSkillActionById(0, pCharacter, (DWORD)ResolveNameToId(entry.strEffectName.c_str(), NULL), 0, 1, 0);
    pCharacter->AddAttachedEntity(pDeco);
    return TRUE;
}

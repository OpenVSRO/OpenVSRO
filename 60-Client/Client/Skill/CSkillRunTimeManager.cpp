#include "CSkillRunTimeManager.h"
#include "Client/Object/Character/CICPlayer.h"                          // g_pLocalPlayer, CollectAttachedEffectInfos
#include "Client/Object/CIGIDObject.h"                        // GetGidObjectChecked
#include "Client/CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Client/Data/CSkillData.h"                    // the skill's 'lnks' parameter
#include "Client/Effect/SAttachedEffectInfo.h"

namespace
{
    const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\SkillRunTimeManager.cpp";

    // The local player's running script-started effects of the skill dwSkillId.
    int CountRunningScriptEffects(DWORD dwSkillId)
    {
        LVector<SAttachedEffectInfo>::Type vecEffects;
        g_pLocalPlayer->CollectAttachedEffectInfos(&vecEffects);
        int nCount = 0;
        for ( LVector<SAttachedEffectInfo>::Type::const_iterator it = vecEffects.begin(); it != vecEffects.end(); ++it )
        {
            if ( it->byKind && (DWORD)it->nSkillId == dwSkillId )
                ++nCount;
        }
        return nCount;
    }
}

// 0x9C0320
CSkillRunTimeManager::CSkillRunTimeManager()
    : m_dw04(0),
      m_dw08(0)
{
}

// 0x9C0270 (scalar deleting 0x9C03C0)
CSkillRunTimeManager::~CSkillRunTimeManager()
{
}

// 0x9BEFD0
void CSkillRunTimeManager::ResetSkillCounts()
{
    for ( UsageMap::iterator it = m_mapUsage.begin(); it != m_mapUsage.end(); ++it )
        it->second.nCount = 0;
}

// 0x9BF9E0
void CSkillRunTimeManager::RegisterSkillUsage(DWORD dwSkillId)
{
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    // BUG(CL-2032): the original tests the parameter block (skill + 4), never NULL.
    if ( !pSkill )
        return;
    const DWORD* pLinks = pSkill->m_params.pLnks;
    if ( !pLinks || !pLinks[2] )
        return;
    SSkillUsage usage;
    usage.dwSkillId = dwSkillId;
    usage.nMaxCount = pLinks[2];
    usage.nCount = CountRunningScriptEffects(dwSkillId);
    m_mapUsage.insert(UsageMap::value_type(dwSkillId, usage));
}

// 0x9BFB00
void CSkillRunTimeManager::RemoveSkill(DWORD dwSkillId)
{
    UsageMap::iterator it = m_mapUsage.find(dwSkillId);
    if ( it != m_mapUsage.end() )
        m_mapUsage.erase(it);
}

// 0x9BFB50
bool CSkillRunTimeManager::HasSkill(DWORD dwSkillId)
{
    return m_mapUsage.find(dwSkillId) != m_mapUsage.end();
}

// 0x9BFB90
void CSkillRunTimeManager::RefreshSkillCount(DWORD dwSkillId)
{
    UsageMap::iterator it = m_mapUsage.find(dwSkillId);
    if ( it == m_mapUsage.end() )
        return;
    const int nCount = CountRunningScriptEffects(it->second.dwSkillId);
    if ( nCount <= 0 )
        RemoveSkill(dwSkillId);
    else
        it->second.nCount = nCount;
}

// 0x9BFCB0
SSkillUsage* CSkillRunTimeManager::FindSkill(DWORD dwSkillId)
{
    UsageMap::iterator it = m_mapUsage.find(dwSkillId);
    if ( it == m_mapUsage.end() )
        return NULL;
    return &it->second;
}

// 0x9BFD10
void CSkillRunTimeManager::RegisterSkillEntry(DWORD dwGID, DWORD dwToken, const LString* pstrName)
{
    if ( m_mapEntries.find(dwGID) != m_mapEntries.end() )
        return;
    SSkillRunTimeEntry entry;
    entry.dwGID = dwGID;
    entry.dwToken = dwToken;
    entry.strName.assign(*pstrName, 0, LString::npos);
    CIGIDObject* pObject = CIGIDObject::GetGidObjectChecked(dwGID, s_szSourceFile, 170);
    if ( pObject )
    {
        entry.wRegionId = pObject->m_wRegionId;
        entry.vPos = pObject->m_vLocalPos;
        entry.fAngle = pObject->m_fYaw;
    }
    m_mapEntries.insert(EntryMap::value_type(dwGID, entry));
}

// 0x9BFED0
void CSkillRunTimeManager::RemoveSkillById(DWORD dwToken)
{
    for ( EntryMap::iterator it = m_mapEntries.begin(); it != m_mapEntries.end(); ++it )
    {
        if ( it->second.dwToken == dwToken )
        {
            m_mapEntries.erase(it);
            return;
        }
    }
}

// 0x9BFF40
void CSkillRunTimeManager::SetSkillPosition(DWORD dwGID, WORD wRegionId, D3DXVECTOR3 vPos, float fAngle)
{
    EntryMap::iterator it = m_mapEntries.find(dwGID);
    if ( it == m_mapEntries.end() )
        return;
    it->second.fAngle = fAngle;
    it->second.vPos = vPos;
    it->second.wRegionId = wRegionId;
}

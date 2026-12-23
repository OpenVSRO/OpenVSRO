#include "CMentorRegDataMgr.h"

#include "client/StringConvert.h"           // MultiToWide (0x4FC700)
#include "CCharacterDependentData.h"        // g_charDependentData: the training camp
#include "STrainingCampInfo.h"
#include "STrainingCampMember.h"
#include "CICPlayer.h"                      // g_pLocalPlayer
#include "Data/SObjectDefinition.h"         // SObjectDefinition::byCountry

// 0xEEBF68
CMemPool<0x4D454E544F520000ui64, CMentorRegData, 100, 1> g_poolMentorRegData;

// 0x776470
CMentorRegDataMgr::CMentorRegDataMgr()
{
    // m_entry (0x772F00) and m_mapPages (its tree head) are built by their member initializers.
    Clear();    // 0x776200
}

// 0x7760B0. The pooled pages still in the map are returned to their pool (the original left
// them to leak at exit); the implicit member destructors then free the map nodes and strings.
CMentorRegDataMgr::~CMentorRegDataMgr()
{
    // Not in the original (fix): like CPartyRegDataMgr (CL-0987) the pages left in m_mapPages go back to their pool
    // (the original destructor was empty, so only the map nodes and the entry's strings were freed).
    Clear();
}

// 0x776200
void CMentorRegDataMgr::Clear()
{
    m_byPage = 0;
    m_byPageCount = 0;
    m_entry.Reset();                            // 0x7742E0
    for ( PageMap::iterator it = m_mapPages.begin(); it != m_mapPages.end(); ++it )
        g_poolMentorRegData.Delete(it->second); // CheckFree, ~CMentorRegData (0x776000), PushFree
    m_mapPages.clear();
}

// 0x7747C0
void CMentorRegDataMgr::SetEntry(const SMentorRegEntry* pEntry)
{
    if ( pEntry )
        m_entry = *pEntry;                      // 0x773160
    else
        m_entry.Reset();
}

// 0x775B00
CMentorRegData* CMentorRegDataMgr::FindPageRegistrations(BYTE byPage)
{
    PageMap::iterator it = m_mapPages.find(byPage);
    if ( it == m_mapPages.end() )
        return NULL;
    return it->second;
}

// 0x775BC0
void CMentorRegDataMgr::SetRegistration(const SMentorRegPacket* pPacket)
{
    if ( !pPacket )
    {
        m_entry.Reset();
        return;
    }
    m_entry.dwRegId = pPacket->dwRegId;
    m_entry.dwCampId = 0;
    m_entry.byCountry = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;

    // The local character's camp member record (the original does not check it for NULL).
    STrainingCampMember* pSelf = g_charDependentData.FindTrainingCampMemberByName(g_pLocalPlayer->GetCharName());
    m_entry.byLevel = pSelf->byValue58;
    m_entry.byMaxLevel = pSelf->byValue59;

    // The camp's guardians (grade 1) and students (grade 2).
    m_entry.dwStudentCount = 0;
    m_entry.dwGuardianCount = 0;
    STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();
    for ( LMap<DWORD, STrainingCampMember*>::Type::iterator it = pCamp->mapMembers.begin();
          it != pCamp->mapMembers.end(); ++it )
    {
        const BYTE byGrade = it->second->byValue44;
        if ( byGrade == 1 )
            ++m_entry.dwGuardianCount;
        else if ( byGrade == 2 )
            ++m_entry.dwStudentCount;
    }
    m_entry.byHonorLevel = g_charDependentData.GetTrainingCamp()->byValue34;
    m_entry.strName = g_pLocalPlayer->GetCharName();
    MultiToWide(pPacket->strMessage.c_str(), &m_entry.strMessage);   // 0x4FC700
    m_entry.byRecruitKind = pPacket->byRecruitKind;
}

// 0x776360
void CMentorRegDataMgr::SetPageRegistrations(BYTE byPage, CMentorRegData* pRegData)
{
    PageMap::iterator it = m_mapPages.find(byPage);
    if ( it != m_mapPages.end() )
    {
        g_poolMentorRegData.Delete(it->second);   // 0x7761A0
        m_mapPages.erase(it);
    }
    if ( !pRegData )
    {
        m_entry.Reset();
        return;
    }
    m_mapPages.insert(PageMap::value_type(byPage, pRegData));
}

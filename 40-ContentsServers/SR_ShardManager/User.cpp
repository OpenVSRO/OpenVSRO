#include "User.h"

#include "BSNet/Msg/Msg.h"
#include "ShardExtern.h"
#include "SR_ShardManager/Guild/Guild.h"
#include "SR_ShardManager/Community/TrainingCamp.h"
#include "SR_ShardManager/Community/Messenger.h"
#include "SR_ShardManager/Community/PartyManager.h"
#include "SR_ShardManager/GameWorld/GameWorld.h"

namespace
{

template <class T>
T* Asserted(T* p)
{
    if (!p)
        BSAssertFail();
    return p;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// sUserLoginInfo

sUserLoginInfo::sUserLoginInfo()
{
    dwCharID = 0;
    dwJID = 0;
    wAgentBodyID = 0;
    dwClientSessionID = 0;
    dwAgentSessionID = 0;
    b015 = 0;
    b014 = 0;
    b016 = 0;
    dw018 = 0;
    dw170 = 0;
    w174 = 0;
    Reset();
}

sUserLoginInfo::~sUserLoginInfo()
{
}

void sUserLoginInfo::Reset()
{
    dwCharID = 0;
    dwJID = 0;
    wAgentBodyID = 0;
    dwClientSessionID = 0;
    dwAgentSessionID = 0;
    b015 = 0;
    b014 = 0;
    b016 = 0;
    dw018 = 0;
    strCharName.clear();
    dwAgentSessionID = 0;
    wGameServerBodyID = 0;
    dwGameServerSession = 0;
    dw150 = 0;
    wPlayTime = 0;
}

// ---------------------------------------------------------------------------------------------
// GameWorldContextEX (GameWorldContext: ServerCommon/GameWorldCommon.cpp)

GameWorldContextEX::GameWorldContextEX()
{
    m_pGameWorld = NULL;
    Reset();
}

// ---------------------------------------------------------------------------------------------
// COverlappedJobProxy

bool COverlappedJobProxy::AddPending(DWORD dwJID, WORD wOpcode)
{
    if (m_nCurrent >= 0)
        return false;
    for (std::vector<PENDING_JOB>::iterator it = m_vecPending.begin();
         it != m_vecPending.end(); ++it)
    {
        if (it->dwJID == dwJID && it->wOpcode == wOpcode)
            return false;
    }
    PENDING_JOB Job;
    Job.dwJID = dwJID;
    Job.wOpcode = wOpcode;
    m_vecPending.push_back(Job);
    return true;
}

void COverlappedJobProxy::RemovePending(DWORD dwJID, WORD wOpcode)
{
    // The index is a WORD in the original.
    WORD wCount = (WORD)m_vecPending.size();
    for (WORD i = 0; i < wCount; ++i)
    {
        if (m_vecPending.at(i).dwJID == dwJID && m_vecPending.at(i).wOpcode == wOpcode)
        {
            if (m_nCurrent == (int)i)
                m_nCurrent = -1;
            m_vecPending.erase(m_vecPending.begin() + i);
            return;
        }
    }
}

int COverlappedJobProxy::HasPendingOpcode(WORD wOpcode) const
{
    for (std::vector<PENDING_JOB>::const_iterator it = m_vecPending.begin();
         it != m_vecPending.end(); ++it)
    {
        if (it->wOpcode == wOpcode)
            return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CUser: life cycle

CUser::CUser()
{
    m_dwState = MAKELONG(0xFFFF, 0);
    m_pCreateData = NULL;
    m_dwGuildID = 0;
    m_dwRefObjID = 0;
    m_dwTrainingCampID = 0;
    m_dwCampRegID = 0;
    m_byCountry = 0;
    m_dwMatchEntryID = 0;
    Reset();
}

CUser::~CUser()
{
    Reset();
}

void CUser::Reset()
{
    if (m_PartyMember.m_dwPartyID)
    {
        DWORD dwJID = m_LoginInfo.dwJID;
        Asserted(g_pPartyManager)->RemoveMember(m_PartyMember.m_dwPartyID, dwJID, 1);
    }
    m_PartyMember.Clear();
    if (m_dwMatchEntryID)
    {
        Asserted(g_pPartyManager)->OnCharLogout(this, m_dwMatchEntryID);
        m_dwMatchEntryID = 0;
    }
    if (m_dwCampRegID)
    {
        Asserted(g_pTrainingCampManager)->UnregisterOnLogout(this);
        m_dwCampRegID = 0;
    }
    if (m_dwGuildID)
    {
        CGuild* pGuild = Asserted(g_pGuildManager)->FindGuildT(m_dwGuildID);
        if (pGuild)
            pGuild->RefreshMemberStatus(m_LoginInfo.dwCharID, 2, 1, this);
        m_dwGuildID = 0;
    }
    if (m_dwTrainingCampID)
    {
        CTrainingCamp* pCamp = Asserted(g_pTrainingCampManager)->FindTrainingCamp(m_dwTrainingCampID);
        if (pCamp)
            pCamp->RefreshMemberStatus(m_LoginInfo.dwCharID, 1, 1, this);
        m_dwTrainingCampID = 0;
    }
    if (m_LoginInfo.dwJID)
    {
        Asserted(g_pGameWorldMgr)->OnUserLogout(this);
        DWORD dwJID = m_LoginInfo.dwJID;
        Asserted(g_pMessengerMgr)->OnCharLogout(dwJID);
    }
    m_LoginInfo.Reset();
    m_dwState = MAKELONG(0xFFFF, 0);
    m_GameWorld.Reset();
    m_dwStateTime = 0;
    m_dwLoginTime = 0;
    ReleaseAllCharacters();
    if (m_pCreateData)
    {
        sCharCreateData_Delete(m_pCreateData);
        m_pCreateData = NULL;
    }
}

// CUser: the characters of the account (loading, creating, deleting, selecting one for the
// game world).

#include "SR_ShardManager/User.h"

#include <string.h>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_ShardManager/ClientManager.h"
#include "SR_ShardManager/MainProcess.h"
#include "SR_ShardManager/GameWorld.h"
#include "SR_ShardManager/ShardExtern.h"
#include "SR_ShardManager/Guild.h"
#include "SR_ShardManager/TrainingCamp.h"
#include "SR_ShardManager/ClientManagerWorld1.h"

namespace
{

enum
{
    MAX_CHARACTERS_PER_USER = 4,

    SELECT_ERR_CHARACTER    = 0x408,
    SELECT_ERR_NO_SERVER    = 0x409,
    SELECT_ERR_SERVER       = 0x40A,
};

template <class T>
T* Asserted(T* p)
{
    if (!p)
        BSAssertFail();
    return p;
}

// CUser_LoadCharacterByID (0x429b10): a pooled character with the records of dwCharID, NULL
// for CharID 0 or when it does not load.
CCharacter* LoadCharacterByID(DWORD dwCharID)
{
    if (!dwCharID)
        return NULL;
    CCharacter* pChar = GetSingleton_CClientManager()->m_CharPool.Alloc();
    if (!pChar)
        return NULL;
    if (pChar->DBLoad(dwCharID))
        return pChar;
    pChar->ReleaseDBRecords();
    GetSingleton_CClientManager()->m_CharPool.Free(pChar);
    return NULL;
}

} // namespace

BOOL CUser::LoadCharacters(const CDBRecordList& lstCharID, const sUserLoginInfo& Info)
{
    m_LoginInfo = Info;
    for (CDBRecordList::const_iterator it = lstCharID.begin(); it != lstCharID.end(); ++it)
    {
        CInstanceUser* pRecord = (CInstanceUser*)*it;
        if (!pRecord)
        {
            LogPrintf(0x2000000, "char id record loaded but has null char id! [JID: %d]",
                      Info.dwJID);
            return FALSE;
        }
        CCharacter* pChar = LoadCharacterByID(pRecord->CharID);
        if (!pChar)
        {
            LogPrintf(0x2000000, "failed to load character! [JID: %d, CharID: %d]",
                      Info.dwJID, pRecord->CharID);
            return FALSE;
        }
        m_lstChar.push_back(pChar);
    }
    m_dwLoginTime = GetLocalTimeAsSmallDateTime();
    m_dwStateTime = 0;
    m_dwState = MAKELONG(0, 0);
    return TRUE;
}

BOOL CUser::CreateCharacter()
{
    if ((int)GetCharCount() >= MAX_CHARACTERS_PER_USER)
        return FALSE;
    int nCharID = CCharacter_DBAddNewChar(this);
    if (nCharID <= 0)
    {
        LogPrintf(0x2000000, "Failed To create new character! [jid: %d, error code: %d]",
                  m_LoginInfo.dwJID, nCharID);
        return FALSE;
    }
    CCharacter* pChar = GetSingleton_CClientManager()->m_CharPool.Alloc();
    if (!pChar->DBLoad(nCharID))
    {
        pChar->ReleaseDBRecords();
        GetSingleton_CClientManager()->m_CharPool.Free(pChar);
        return FALSE;
    }
    DB_AddLogChar(nCharID, m_LoginInfo.dwJID, pChar->GetName(), 1, m_LoginInfo.dw018);
    m_lstChar.push_back(pChar);
    return TRUE;
}

CCharacter* CUser::FindCharacterByName(const char* pszName)
{
    if (!pszName || !lstrlenA(pszName))
        return NULL;
    for (CharacterList::iterator it = m_lstChar.begin(); it != m_lstChar.end(); ++it)
    {
        CCharacter* pChar = *it;
        if (!pChar)
            continue;
        const char* pszCharName = pChar->GetName();
        int nLen = lstrlenA(pszName);
        if (CompareStringA(0x400, 0, pszCharName, lstrlenA(pszCharName), pszName, nLen) == 2)
            return pChar;
    }
    return NULL;
}

void CUser::WriteCharList(CMsg* pMsg)
{
    BYTE byCount = (BYTE)GetCharCount();
    pMsg->WriteBytes(&byCount, 1);
    for (CharacterList::iterator it = m_lstChar.begin(); it != m_lstChar.end(); ++it)
        (*it)->WriteLobbyInfo(pMsg);
}

int CUser::RemoveCharacterByID(DWORD dwCharID, std::string& strName)
{
    CharacterList::iterator it = m_lstChar.begin();
    for (; it != m_lstChar.end(); ++it)
    {
        if (*it && (DWORD)(*it)->m_pRecord->CharID == dwCharID)
            break;
    }
    if (it == m_lstChar.end())
        return 0;
    CCharacter* pChar = *it;
    if (!pChar->m_pRecord->Deleted)
        BSAssertFail();
    strName.assign(pChar->GetName());
    pChar->ReleaseDBRecords();
    GetSingleton_CClientManager()->m_CharPool.Free(pChar);
    m_lstChar.erase(it);
    return 1;
}

void CUser::CancelCharDeletion(DWORD dwCharID)
{
    for (CharacterList::iterator it = m_lstChar.begin(); it != m_lstChar.end(); ++it)
    {
        CCharacter* pChar = *it;
        if (!pChar || (DWORD)pChar->m_pRecord->CharID != dwCharID)
            continue;
        if (!pChar->m_pRecord->Deleted)
            BSAssertFail();
        pChar->SetDeleteState(0);
        return;
    }
}

void CUser::ReleaseAllCharacters()
{
    for (CharacterList::iterator it = m_lstChar.begin(); it != m_lstChar.end(); ++it)
    {
        CCharacter* pChar = *it;
        pChar->ReleaseDBRecords();
        GetSingleton_CClientManager()->m_CharPool.Free(pChar);
    }
    m_lstChar.clear();
}

BOOL CUser::DeleteCharTemporal(const char* pszCharName)
{
    CCharacter* pChar = FindCharacterByName(pszCharName);
    if (!pChar || pChar->m_pRecord->Deleted)
        return FALSE;
    char szQuery[0xC00];
    if (StringCchPrintfA_wrap(szQuery, 0xC00, "{?=CALL _DeleteCharTemporal (%d, %d)}",
                              m_LoginInfo.dwJID, pChar->m_pRecord->CharID))
    {
        BSAssertFail();
        return FALSE;
    }
    // Flag 3 binds a signed SQL_C_SLONG. Negative procedure results must fail.
    int nResult = 0;
    if (CDatabase::ExecDirectWithReturnValue(GetSingleton_CShardDB()->GetSession(), 0,
                                             szQuery, 3, &nResult) & ~1)
        return FALSE;
    if (nResult <= 0)
    {
        LogPrintf(0x2000001,
                  "Failed to DELETE CHARACTER TEMPORARY [JID: %d, CharID: %d, ErrorCode: %d]",
                  m_LoginInfo.dwJID, pChar->m_pRecord->CharID, nResult);
        return FALSE;
    }
    DB_AddLogChar(pChar->m_pRecord->CharID, m_LoginInfo.dwJID, pChar->GetName(), 2,
                  m_LoginInfo.dw018);
    pChar->SetDeleteState(1);
    return TRUE;
}

BOOL CUser::SelectCharacter(const char* pszCharName, CMsg* pExtra, BYTE byMode, WORD* pwResult)
{
    if (byMode == 1)
    {
        CCharacter* pChar = FindCharacterByName(pszCharName);
        if (!pChar)
        {
            *pwResult = SELECT_ERR_CHARACTER;
            return FALSE;
        }
        // A character or a guild renamed by a shard integration ('@' in the name) has to be
        // renamed before it may enter.
        std::string strName(pChar->GetName());
        if (Util_StrContainsAtSign(strName))
        {
            *pwResult = SELECT_ERR_CHARACTER;
            return FALSE;
        }
        DWORD dwGuildID = pChar->m_pRecord->GuildID;
        Asserted(g_pGuildManager);
        CGuild* pGuild = g_pGuildManager->FindGuildT(dwGuildID);
        if (pGuild && pGuild->IsMemberMaster(pChar->m_pRecord->CharID) == 1)
        {
            strName.clear();
            pGuild->GetName(strName);
            if (Util_StrContainsAtSign(strName))
            {
                *pwResult = SELECT_ERR_CHARACTER;
                return FALSE;
            }
        }
        m_dwRefObjID = pChar->m_pRecord->RefObjID;
        RefObjCommon* pRefObj = Asserted(g_pReferenceData)->FindRefObj(pChar->m_pRecord->RefObjID);
        if (!pRefObj)
            BSAssertFail();
        m_byCountry = pRefObj->Country;
        if (m_LoginInfo.dwGameServerSession)
            BSAssertFail();
        if (m_LoginInfo.strCharName.size())
            BSAssertFail();
        m_LoginInfo.dwCharID = pChar->m_pRecord->CharID;
        m_LoginInfo.strCharName.assign(pChar->GetName());
        m_dwGuildID = pChar->m_pRecord->GuildID;
        m_dwTrainingCampID = pChar->GetTrainingCampID();
        m_GameWorld.Reset();
        m_GameWorld.m_wWorldID = 1;
        m_GameWorld.m_wLayerID = 1;
        m_GameWorld.m_wRegionID = pChar->m_pRecord->LatestRegion;
        m_GameWorld.m_fX = pChar->m_pRecord->PosX;
        m_GameWorld.m_fY = pChar->m_pRecord->PosY;
        m_GameWorld.m_fZ = pChar->m_pRecord->PosZ;
        WORD wWorldID = pChar->m_pRecord->WorldID;
        // The world row is used without a check.
        if (!Asserted(g_pReferenceData)->FindGameWorld(wWorldID)->Type)
        {
            m_GameWorld.m_wWorldID = pChar->m_pRecord->WorldID;
            m_GameWorld.m_wLayerID = 1;
        }
        else if (pChar->m_pWorldPos)
        {
            Asserted(g_pGameWorldMgr);
            if (CGameWorldMgr::IsCharInLayer(pChar->m_pWorldPos))
                m_GameWorld.SetFromCharPos(pChar->m_pWorldPos);
        }
    }
    else if (byMode > 1 && byMode <= 3)
    {
        m_GameWorld.Read(pExtra);
    }
    else
    {
        BSAssertFail();
        return FALSE;
    }
    m_GameWorld.Write(pExtra);

    RefRegionRow* pRegion = Asserted(g_pReferenceData)->FindRegion(m_GameWorld.m_wRegionID);
    if (!pRegion || pRegion->AssocServer <= 0 || pRegion->AssocServer > 255)
    {
        LogPrintf(0x1000000, "REGION[%d] has NO managing GAMESERVER!!!", m_GameWorld.m_wRegionID);
        *pwResult = SELECT_ERR_NO_SERVER;
        return FALSE;
    }
    WORD wServerID = CMainProcess::GetGameServerIDByIndex((BYTE)pRegion->AssocServer);
    if (wServerID == 0xFFFF)
    {
        LogPrintf(0x2000001, "Index[%d] GameServer is not set.. RegionID[%d]",
                  pRegion->AssocServer, m_GameWorld.m_wRegionID);
        *pwResult = SELECT_ERR_SERVER;
        return FALSE;
    }
    if (!m_LoginInfo.BindServerBody(wServerID))
    {
        LogPrintf(0x2000000, "Failed to set UserContext Assoc-ServerID!!");
        *pwResult = SELECT_ERR_SERVER;
        return FALSE;
    }
    LogPrintf(0, "Character region routing: region=%u ownerGS=%u destinationBody=%u",
              m_GameWorld.m_wRegionID, pRegion->AssocServer, wServerID);
    ReleaseAllCharacters();
    return TRUE;
}

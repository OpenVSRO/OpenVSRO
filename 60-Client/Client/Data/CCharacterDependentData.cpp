#include "CCharacterDependentData.h"
#include "Client/Guild/CGuildManager.h"

#include <string.h>                 // memset
#include "BSLib/BSDebug.h"          // BSAssertDialog
#include "Client/Graphics/Font/CGFontTexture.h"          // the party / camp name labels
#include "Client/Object/Character/CICPlayer.h"              // g_pLocalPlayer
#include "Client/CGlobalDataManager.h"     // g_GlobalDataManager (IsFortressWarActive)
#include "Client/Guild/SHostileGuildWar.h"       // the hostile guild entries
#include "Client/Util/StringConvert.h"          // MultiToWide / MultiToLWString
#include "Client/Object/CIGIDObject.h"            // GetGidObjectByName
#include "Client/Object/Character/CICharactor.h"            // GetStealthKind (the life state)
#include "Client/CGFXMainFrame.h"          // g_pMainFrame (the default camera)
#include "Client/CTextStringManager.h"     // g_TextStringManager (the fortress role titles)
#include "Client/Util/WStringFromQuotedLine.h"
#include "Client/Net/MsgStreamBuffer.h"        // the packet readers
#include "Client/Guild/SGuildVote.h"
#include "Client/Guild/SGuildVoteChoice.h"

// 0x00EEEBD8: the one instance (CRT initialiser 0xD75D85, atexit destructor 0xD7CD30).
CCharacterDependentData g_charDependentData;

namespace
{
    const char s_szFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\CharacterDependentData.cpp";
    const char s_szVoteFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\CharacterDependentData_Vote.cpp";

    // The member functions of the party list assert a named member at the given source line; two
    // of the original texts spell it "Incorrent".
    void CheckPartyMemberName(const SPartyMember& member, int nLine, const char* pszText)
    {
        if (member.strName.empty() && !BSAssertDialog(nLine, s_szFile, pszText))
            __debugbreak();
    }
    const char s_szNameSizeZero[]  = "Incorrect Party Player Info (Name Size == 0)";
    const char s_szNameSizeZero2[] = "Incorrent Party Player Info (Name Size == 0)";

    void Assert(bool bCondition, int nLine, const char* pszText)
    {
        if (!bCondition && !BSAssertDialog(nLine, s_szFile, pszText))
            __debugbreak();
    }
}

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
LSet<DWORD>::Type g_guildWarMap;   // 0x00EEDC04

// 0x99C1C0: the members construct themselves (the party, the party matching manager, the dungeon
// block set, the guild, the containers); the scalars below are the original's explicit stores.
CCharacterDependentData::CCharacterDependentData()
    : m_dwAllianceMasterGuildId(0), m_dwAllianceId(0), m_dw248(0), m_bStoredEntriesLoaded(0),
      m_dw2F0(0), m_dw300(0), m_dw310(0)
{
    // The original leaves +0x200 .. +0x223 uninitialised; zeroed here.
    memset(&m_derivedStats, 0, sizeof(m_derivedStats));
    memset(m_abyReserved259, 0, sizeof(m_abyReserved259));
}

// 0x99BAF0: empties the party list and the camp value map first (the values of that map leak,
// BUG(CL-2011)), runs ClearPartyMembers, then the members destroy themselves.
CCharacterDependentData::~CCharacterDependentData()
{
    m_party.listMembers.clear();
    m_mapCampValues.clear();
    ClearPartyMembers();
}

// 0x98C8E0
void CCharacterDependentData::SetLocalName(const wchar_t* pszName)
{
    m_strLocalName.assign(pszName, wcslen(pszName));
}

// 0x986F60
void CCharacterDependentData::SetPartySettings(BYTE bySetting1, BYTE bySetting2, BYTE bySetting4)
{
    m_party.dw08 = bySetting4;
    m_party.bActive = 1;
    m_party.nMemberCount = 0;
    m_party.dw00 = bySetting1;
    m_party.dw04 = bySetting2;
    m_party.by0C = g_pLocalPlayer->GetObjectKind() != CICharactor::KIND_DEFAULT;
}

// 0x986FC0
void CCharacterDependentData::SetDefaultCameraParameters()
{
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    camera.fFovDegrees = 60.0f;
    camera.vLookAt.x   = 0.0f;
    camera.vLookAt.y   = 0.0f;
    camera.vLookAt.z   = 80.0f;
    camera.fPitch      = 0.19f;
    camera.fYaw        = 3.14f;
    camera.fRoll       = 0.0f;
    camera.fDistance   = 40.0f;
}

// 0x99A290
void CCharacterDependentData::ResetCharacterData()
{
    m_party.dw00 = 1;
    m_party.dw04 = 0;
    ClearPartyMembers();
    ClearAllGuildData();
    ClearFriends();
    ClearStoredEntries();
    ResetTrainingCampState();
    ClearInvitations();
    m_partyReg.ClearRegistrations();
}

// --- party ---------------------------------------------------------------------------------------

// 0x998BE0
void CCharacterDependentData::ClearPartyMembers()
{
    while (!m_party.listMembers.empty())
    {
        SPartyMember& member = m_party.listMembers.front();
        LHashMap<LWString, CGFontTexture*>::Type::iterator itLabel = m_party.hashNameLabels.find(member.strName);
        if (itLabel != m_party.hashNameLabels.end())
        {
            delete itLabel->second;
            m_party.hashNameLabels.erase(itLabel);
        }
        m_party.listMembers.pop_front();
    }
    m_party.dwLeaderId     = 0;
    m_party.nMemberCount   = 0;
    m_party.bActive        = 0;
    m_party.bLocalIsLeader = 0;
}

// 0x991E80
void CCharacterDependentData::SetPartyMemberModelId(DWORD dwPlayerId, DWORD dwModelId)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 345, s_szNameSizeZero);
        if (it->dwPlayerId == dwPlayerId)
            it->dwModelId = dwModelId;
    }
}

// 0x991EF0
void CCharacterDependentData::SetPartyMemberLevel(DWORD dwPlayerId, DWORD dwLevel)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 363, s_szNameSizeZero);
        if (it->dwPlayerId == dwPlayerId)
            it->dwLevel = dwLevel;
    }
}

// 0x991F60: -1 leaves a pair unchanged; a health of 0 marks the member dead.
void CCharacterDependentData::SetPartyMemberVitals(DWORD dwPlayerId, int nHealth, int nMaxHealth, int nMana,
                                                   int nMaxMana)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 380, s_szNameSizeZero);
        if (it->dwPlayerId != dwPlayerId)
            continue;
        if (nHealth != -1)
        {
            if (nHealth)
            {
                it->bDead      = 0;
                it->nHealth    = nHealth - 1;
                it->nMaxHealth = nMaxHealth - 1;
            }
            else
            {
                it->bDead      = 1;
                it->nHealth    = 0;
                it->nMaxHealth = nMaxHealth;
            }
        }
        if (nMana != -1)
        {
            it->nMana    = nMana;
            it->nMaxMana = nMaxMana;
        }
    }
}

// 0x992020
void CCharacterDependentData::SetPartyMemberGuildName(DWORD dwPlayerId, const LWString& strGuildName)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 423, s_szNameSizeZero);
        if (it->dwPlayerId == dwPlayerId)
            it->strGuildName = strGuildName;
    }
}

// 0x9920A0
void CCharacterDependentData::SetPartyMemberPosition(DWORD dwPlayerId, short nRegionId, short nX, short nY,
                                                     short nZ, DWORD dwExtra)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 441, s_szNameSizeZero);
        if (it->dwPlayerId == dwPlayerId)
        {
            it->wRegionId       = (WORD)nRegionId;
            it->fPosX           = (float)nX;
            it->dwPositionExtra = dwExtra;
            it->fPosY           = (float)nY;
            it->fPosZ           = (float)nZ;
        }
    }
}

// 0x992160
void CCharacterDependentData::SetPartyMemberState(DWORD dwPlayerId, DWORD dwState1, DWORD dwState2)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 463, s_szNameSizeZero);
        if (it->dwPlayerId == dwPlayerId)
        {
            it->dwState1 = dwState1;
            it->dwState2 = dwState2;
        }
    }
}

// 0x9921E0
SPartyMember* CCharacterDependentData::FindPartyPlayerById(DWORD dwPlayerId)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 512, s_szNameSizeZero2);
        if (it->dwPlayerId == dwPlayerId)
            return &*it;
    }
    return NULL;
}

// 0x992260
SPartyMember* CCharacterDependentData::FindPartyPlayerByName(const LWString& strName)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 531, s_szNameSizeZero2);
        if (it->strName == strName)
            return &*it;
    }
    return NULL;
}

// 0x992380
SPartyMember* CCharacterDependentData::FindPartyPlayerByIndex(int nSlotIndex)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 550, s_szNameSizeZero2);
        if (it->nSlotIndex == nSlotIndex)
            return &*it;
    }
    return NULL;
}

// 0x992400
SPartyMember* CCharacterDependentData::GetPartyMemberByIndex(int nIndex)
{
    int nPos = 0;
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end();
         ++it, ++nPos)
    {
        CheckPartyMemberName(*it, 576, s_szNameSizeZero2);
        if (nPos == nIndex)
            return &*it;
    }
    return NULL;
}

// 0x992710
int CCharacterDependentData::FindPartyMemberIndexByName(LWString strName)
{
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 701, s_szNameSizeZero2);
        if (it->strName == strName)
            return it->nSlotIndex;
    }
    return -1;
}

// 0x9928F0
bool CCharacterDependentData::HasPartyMember(DWORD dwPlayerId)
{
    if (!m_party.bActive)
        return false;
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        if (it->dwPlayerId == dwPlayerId)
            return true;
    }
    return false;
}

// 0x992940
bool CCharacterDependentData::HasPartyMemberNamed(const LWString& strName)
{
    if (!m_party.bActive)
        return false;
    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        if (it->strName == strName)
            return true;
    }
    return false;
}

// 0x9958A0: the original copies the member, erases its node and inserts the copy at the front.
void CCharacterDependentData::SetPartyLeader(DWORD dwLeaderId)
{
    m_party.dwLeaderId = dwLeaderId;
    if (dwLeaderId == g_pLocalPlayer->GetAccountId())
        m_party.bLocalIsLeader = 1;

    for (LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin(); it != m_party.listMembers.end(); ++it)
    {
        if (it->dwPlayerId == dwLeaderId)
        {
            m_party.listMembers.splice(m_party.listMembers.begin(), m_party.listMembers, it);
            return;
        }
    }
    // BUG(CL-2012): the original goes on with the end iterator when the leader is not a member
    // (checked-iterator failure); the port leaves the list unchanged.
}

// 0x99A2E0
void CCharacterDependentData::AddPartyMember(SPartyMemberPacket packet, int nMaxHealth, int nMaxMana)
{
    SPartyMember member;
    member.dwPlayerId = packet.dwPlayerId;
    member.dwLevel    = packet.byLevel;
    member.nHealth    = packet.byHealthMana & 0x0F;
    member.nMaxHealth = nMaxHealth;
    member.nMana      = packet.byHealthMana >> 4;
    member.nMaxMana   = nMaxMana;
    MultiToWide(packet.strName.c_str(), &member.strName);
    MultiToWide(packet.strGuildName.c_str(), &member.strGuildName);
    member.fPosX           = (float)packet.nPosX;
    member.fPosY           = (float)packet.nPosY;
    member.fPosZ           = (float)packet.nPosZ;
    member.wRegionId       = packet.wRegionId;
    member.dwPositionExtra = packet.dwPositionExtra;
    member.dwState1        = packet.dwState1;
    member.dwState2        = packet.dwState2;
    member.nSlotIndex      = m_party.nMemberCount;
    ++m_party.nMemberCount;
    Assert(m_party.nMemberCount <= 8, 226, "party usernum > 8");
    m_party.listMembers.push_back(member);

    LString strLabelText;
    if (m_party.by0C)
        strLabelText = LString("*") + packet.strName;
    else
        strLabelText = packet.strName;

    CGFontTexture* pLabel = new CGFontTexture;
    pLabel->SetTextFromString(strLabelText);
    m_party.hashNameLabels.insert(LHashMap<LWString, CGFontTexture*>::Type::value_type(
        MultiToLWString(packet.strName.c_str()), pLabel));

    m_party.mapMemberNames[member.dwPlayerId] = member.strName;
}

// 0x998CB0
void CCharacterDependentData::RemovePartyMember(DWORD dwPlayerId)
{
    LList<SPartyMember>::Type::iterator it = m_party.listMembers.begin();
    for (; it != m_party.listMembers.end(); ++it)
    {
        CheckPartyMemberName(*it, 262, s_szNameSizeZero);
        if (it->dwPlayerId == dwPlayerId)
            break;
    }

    if (it != m_party.listMembers.end())
    {
        LHashMap<LWString, CGFontTexture*>::Type::iterator itLabel = m_party.hashNameLabels.find(it->strName);
        delete itLabel->second;
        m_party.hashNameLabels.erase(itLabel);

        int nRemovedSlot = it->nSlotIndex;
        --m_party.nMemberCount;
        m_party.listMembers.erase(it);
        for (LList<SPartyMember>::Type::iterator itRest = m_party.listMembers.begin();
             itRest != m_party.listMembers.end(); ++itRest)
        {
            CheckPartyMemberName(*itRest, 292, s_szNameSizeZero);
            if (itRest->nSlotIndex > nRemovedSlot)
                --itRest->nSlotIndex;
        }
    }
    else
    {
        // 0xDE14EC (CP949): "a member who is not there left, JID:%d".
        if (!BSAssertDialog(304, s_szFile,
                            "\xbe\xf8\xb4\xc2 \xbb\xe7\xb6\xf7\xc0\xcc \xc5\xbb\xc5\xf0\xc7\xdf\xb4\xd9\xb0\xed \xc7\xd1\xb4\xd9 JID:%d",
                            dwPlayerId))
            __debugbreak();
    }

    LMap<DWORD, LWString>::Type::iterator itName = m_party.mapMemberNames.find(dwPlayerId);
    if (itName != m_party.mapMemberNames.end())
        m_party.mapMemberNames.erase(itName);
}

// 0x992490: the original walks copies of the members (for the name check).
bool CCharacterDependentData::SwapPartyMemberSlots(DWORD dwPlayerId1, DWORD dwPlayerId2)
{
    LList<SPartyMember>::Type::iterator itFirst = m_party.listMembers.begin();
    for (; itFirst != m_party.listMembers.end(); ++itFirst)
    {
        CheckPartyMemberName(*itFirst, 599, s_szNameSizeZero2);
        if (itFirst->dwPlayerId == dwPlayerId1)
            break;
    }
    if (itFirst == m_party.listMembers.end())
        return false;

    LList<SPartyMember>::Type::iterator itSecond = m_party.listMembers.begin();
    for (; itSecond != m_party.listMembers.end(); ++itSecond)
    {
        CheckPartyMemberName(*itSecond, 614, s_szNameSizeZero2);
        if (itSecond->dwPlayerId == dwPlayerId2)
            break;
    }
    if (itSecond == m_party.listMembers.end())
        return false;

    int nSlot = itFirst->nSlotIndex;
    itFirst->nSlotIndex  = itSecond->nSlotIndex;
    itSecond->nSlotIndex = nSlot;
    return true;
}

// 0x998F70
void CCharacterDependentData::CollectPartyObjects(LVector<CIGIDObject*>::Type* pOut)
{
    pOut->clear();
    for (LMap<DWORD, LWString>::Type::iterator it = m_party.mapMemberNames.begin();
         it != m_party.mapMemberNames.end(); ++it)
    {
        LWString strName = it->second;
        CIGIDObject* pObject = CIGIDObject::GetGidObjectByName(strName);
        if (pObject)
        {
            BYTE byLifeState = static_cast<CICharactor*>(pObject)->GetStealthKind();
            if (byLifeState == 3 || byLifeState == 2)
                pOut->push_back(pObject);
        }
    }
}

// --- friends --------------------------------------------------------------------------------------

// 0x9970E0
void CCharacterDependentData::ClearFriends()
{
    for (LMap<DWORD, SFriend*>::Type::iterator it = m_mapFriends.begin(); it != m_mapFriends.end(); ++it)
        delete it->second;
    m_mapFriends.clear();
}

// 0x9971C0: an existing key keeps its entry (the new one leaks, as in the original).
void CCharacterDependentData::AddFriend(DWORD dwFriendId, const LWString& strName, DWORD dwRefObjId, BYTE byStatus)
{
    SFriend* pFriend   = new SFriend;
    pFriend->dwFriendId = dwFriendId;
    pFriend->strName    = strName;
    pFriend->dwRefObjId = dwRefObjId;
    pFriend->byStatus   = byStatus;
    m_mapFriends.insert(LMap<DWORD, SFriend*>::Type::value_type(dwFriendId, pFriend));
}

// 0x997290
void CCharacterDependentData::RemoveFriend(DWORD dwFriendId)
{
    LMap<DWORD, SFriend*>::Type::iterator it = m_mapFriends.find(dwFriendId);
    Assert(it != m_mapFriends.end(), 1973, "You can't delete friend");
    if (it == m_mapFriends.end())
        return;
    delete it->second;
    m_mapFriends.erase(it);
}

// 0x997350
void CCharacterDependentData::SetFriendStatus(DWORD dwFriendId, BYTE byStatus)
{
    LMap<DWORD, SFriend*>::Type::iterator it = m_mapFriends.find(dwFriendId);
    if (it != m_mapFriends.end())
        it->second->byStatus = byStatus;
}

// 0x997410
bool CCharacterDependentData::HasFriendName(const LWString& strName)
{
    for (LMap<DWORD, SFriend*>::Type::iterator it = m_mapFriends.begin(); it != m_mapFriends.end(); ++it)
    {
        if (it->second->strName == strName)
            return true;
    }
    return false;
}

// 0x997510
SFriend* CCharacterDependentData::FindFriend(DWORD dwFriendId)
{
    LMap<DWORD, SFriend*>::Type::iterator it = m_mapFriends.find(dwFriendId);
    return (it != m_mapFriends.end()) ? it->second : NULL;
}

// 0x997570
void CCharacterDependentData::CopyFriends(LMap<DWORD, SFriend*>::Type& mapOut)
{
    for (LMap<DWORD, SFriend*>::Type::iterator it = m_mapFriends.begin(); it != m_mapFriends.end(); ++it)
        mapOut.insert(*it);
}

// --- stored entries ---------------------------------------------------------------------------------

// 0x992C10
void CCharacterDependentData::ClearStoredEntries()
{
    for (LList<SStoredEntry*>::Type::iterator it = m_listStoredEntries.begin(); it != m_listStoredEntries.end(); ++it)
        delete *it;
    m_listStoredEntries.clear();
    m_bStoredEntriesLoaded = 0;
}

// 0x992CA0
void CCharacterDependentData::AddStoredEntry(const LWString& strSender, DWORD dwValue1C, DWORD dwPackedTime,
                                             BYTE byReadState)
{
    SStoredEntry* pEntry = new SStoredEntry;
    pEntry->strSender    = strSender;
    pEntry->dwValue1C    = dwValue1C;
    pEntry->dwPackedTime = dwPackedTime;
    pEntry->byReadState  = byReadState;
    m_listStoredEntries.push_back(pEntry);
}

// 0x992E00
SStoredEntry* CCharacterDependentData::GetStoredEntry(BYTE byIndex)
{
    BYTE byPos = 0;
    for (LList<SStoredEntry*>::Type::iterator it = m_listStoredEntries.begin(); it != m_listStoredEntries.end();
         ++it, ++byPos)
    {
        if (byPos == byIndex)
            return *it;
    }
    return NULL;
}

// 0x992E50
void CCharacterDependentData::CopyStoredEntries(LList<SStoredEntry*>::Type& listOut)
{
    for (LList<SStoredEntry*>::Type::iterator it = m_listStoredEntries.begin(); it != m_listStoredEntries.end(); ++it)
        listOut.push_back(*it);
}

// 0x997840: BUG(CL-2013): no check for a missing entry (NULL dereference).
void CCharacterDependentData::SetStoredEntryText(BYTE byIndex, const LWString& strText)
{
    SStoredEntry* pEntry = GetStoredEntry(byIndex);
    pEntry->strText = strText;
    if (!pEntry->byReadState)
        pEntry->byReadState = 1;
}

// 0x997870
void CCharacterDependentData::RemoveStoredEntry(BYTE byIndex)
{
    BYTE byPos = 0;
    for (LList<SStoredEntry*>::Type::iterator it = m_listStoredEntries.begin(); it != m_listStoredEntries.end();
         ++it, ++byPos)
    {
        if (byPos == byIndex)
        {
            delete *it;
            m_listStoredEntries.erase(it);
            return;
        }
    }
}

// --- invitations -----------------------------------------------------------------------------------

// 0x993230
void CCharacterDependentData::AddInvitation(DWORD dwValue00, BYTE byValue04, LWString strName, BYTE byValue24,
                                            BYTE byValue25, DWORD dwValue28, LWString strText)
{
    SInvitation* pInvitation = new SInvitation;
    pInvitation->dwValue00 = dwValue00;
    pInvitation->byValue04 = byValue04;
    pInvitation->strName   = strName;
    pInvitation->byValue24 = byValue24;
    pInvitation->byValue25 = byValue25;
    pInvitation->dwValue28 = dwValue28;
    pInvitation->strText   = strText;
    m_listInvitations.push_back(pInvitation);
}

// 0x993360
void CCharacterDependentData::ClearInvitations()
{
    for (LList<SInvitation*>::Type::iterator it = m_listInvitations.begin(); it != m_listInvitations.end(); ++it)
        delete *it;
    m_listInvitations.clear();
}

// 0x9933E0
void CCharacterDependentData::CopyInvitations(LList<SInvitation*>::Type& listOut)
{
    for (LList<SInvitation*>::Type::iterator it = m_listInvitations.begin(); it != m_listInvitations.end(); ++it)
        listOut.push_back(*it);
}

// --- guild ------------------------------------------------------------------------------------------

// 0x995BC0
void CCharacterDependentData::RefreshAllianceGuildDisplay()
{
    for (LMap<DWORD, SAllianceGuild*>::Type::iterator it = m_guild.mapAllianceGuilds.begin();
         it != m_guild.mapAllianceGuilds.end(); ++it)
    {
        g_guildManager.UpdateGuildEmblems(&it->second->strName, it->second->dwGuildId,
                                         (DWORD)-1, 0, 0);
    }
}

// 0x996C50
void CCharacterDependentData::ClearAllianceData()
{
    m_dwAllianceMasterGuildId = 0;
    m_dwAllianceId            = 0;
    m_guild.ClearAllianceGuilds();
}

// 0x9990F0
void CCharacterDependentData::ClearAllGuildData()
{
    m_guild.ClearMembers();
    ClearAllianceData();
    m_guild.ClearHostileGuilds();
    m_guild.ClearVotes();
}

// 0x995D00
DWORD CCharacterDependentData::FindGuildMemberWithRole16()
{
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.begin(); it != m_guild.mapMembers.end(); ++it)
    {
        if (it->second->byAuthority == 16)
            return it->second->dwMemberId;
    }
    return 0;
}

// 0x995D70
DWORD CCharacterDependentData::FindGuildMemberWithRole8()
{
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.begin(); it != m_guild.mapMembers.end(); ++it)
    {
        if (it->second->byAuthority == 8)
            return it->second->dwMemberId;
    }
    return 0;
}

// 0x995DE0
void CCharacterDependentData::CopyGuildMembers(LMap<DWORD, SGuildMember*>::Type& mapOut)
{
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.begin(); it != m_guild.mapMembers.end(); ++it)
        mapOut.insert(*it);
}

// 0x995ED0
bool CCharacterDependentData::HasGuildMemberName(const LWString& strName)
{
    return FindGuildMemberByName(strName) != NULL;
}

// 0x995FD0
LWString* CCharacterDependentData::GetGuildMemberName(DWORD dwMemberId)
{
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.begin(); it != m_guild.mapMembers.end(); ++it)
    {
        if (it->first == dwMemberId)
            return &it->second->strName;
    }
    return NULL;
}

// 0x996040
SGuildMember* CCharacterDependentData::FindGuildMember(DWORD dwMemberId)
{
    LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.find(dwMemberId);
    return (it != m_guild.mapMembers.end()) ? it->second : NULL;
}

// 0x9960A0
SGuildMember* CCharacterDependentData::FindGuildMemberByName(const LWString& strName)
{
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.begin(); it != m_guild.mapMembers.end(); ++it)
    {
        if (it->second->strName == strName)
            return it->second;
    }
    return NULL;
}

// 0x996540
void CCharacterDependentData::RemoveGuildMember(DWORD dwMemberId)
{
    LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.find(dwMemberId);
    Assert(it != m_guild.mapMembers.end(), 1264, "You can't delete non-guild member");
    if (it == m_guild.mapMembers.end())
        return;
    delete it->second;
    m_guild.mapMembers.erase(it);
}

// 0x996C20
void CCharacterDependentData::SetGuildMaster(DWORD dwMemberId)
{
    SGuildMember* pMember = FindGuildMember(dwMemberId);
    if (pMember)
        GetGuild()->strMasterName = pMember->strName;
}

// 0x9961A0
void CCharacterDependentData::AddGuildMember(DWORD dwMemberId, const LWString& strName, DWORD dwRefObjId, BYTE by24,
                                             BYTE by25, DWORD dw28, DWORD dw2C, BYTE by26, DWORD dwDonatedPoints,
                                             DWORD dw34, DWORD dw38, LWString strNickName, BYTE byAuthority)
{
    SGuildMember* pMember   = new SGuildMember;
    pMember->dwMemberId      = dwMemberId;
    pMember->strName         = strName;
    pMember->byPosition      = by25;
    pMember->dw28            = dw28;
    pMember->byLevel         = by24;
    pMember->byStatus        = by26;
    pMember->dwDonatedPoints = dwDonatedPoints;
    pMember->dwGrantRights   = dw2C;
    pMember->dwWarDeaths     = dw38;
    pMember->dwWarKills      = dw34;
    pMember->strNickName     = strNickName;
    pMember->dwRefObjId      = dwRefObjId;
    pMember->byAuthority     = byAuthority;

    const wchar_t* pszTitleKey = NULL;
    switch (byAuthority)
    {
    case 0:  pMember->strSiegeAuthority = L"";                      break;
    case 1:  pszTitleKey = L"UIIT_STT_FORT_GUILD_COMMANDER";         break;
    case 2:  pszTitleKey = L"UIIT_STT_FORT_GUILD_SUBCOMMANDER";      break;
    case 4:  pszTitleKey = L"UIIT_STT_FORT_GUILD_BATTLEMANAGER";     break;
    case 8:  pszTitleKey = L"UIIT_STT_FORT_GUILD_PRODUCTMANAGER";    break;
    case 16: pszTitleKey = L"UIIT_STT_FORT_GUILD_TRAINERMANAGER";    break;
    case 32: pszTitleKey = L"UIIT_STT_FORT_GUILD_ENGINEER";          break;
    default: break;
    }
    if (pszTitleKey)
        pMember->strSiegeAuthority = WStringFromQuotedLine(g_TextStringManager.GetText(pszTitleKey)->c_str());

    pMember->bConnectNoticed = (pMember->byStatus == 0);
    GetGuild()->mapMembers.insert(LMap<DWORD, SGuildMember*>::Type::value_type(dwMemberId, pMember));
}

// 0x99C3E0: the original walks a multimap of the members by points from its end.
void CCharacterDependentData::RecomputeGuildMemberRanks()
{
    LMultiMap<DWORD, SGuildMember*>::Type membersByPoints;
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = GetGuild()->mapMembers.begin();
         it != GetGuild()->mapMembers.end(); ++it)
    {
        membersByPoints.insert(LMultiMap<DWORD, SGuildMember*>::Type::value_type(it->second->dwDonatedPoints,
                                                                                 it->second));
    }

    SGuildMember* pPrevious = NULL;
    for (LMultiMap<DWORD, SGuildMember*>::Type::reverse_iterator it = membersByPoints.rbegin();
         it != membersByPoints.rend(); ++it)
    {
        SGuildMember* pMember = it->second;
        if (!pPrevious)
            pMember->dwRank = 1;
        else if (pPrevious->dwDonatedPoints == pMember->dwDonatedPoints)
            pMember->dwRank = pPrevious->dwRank;
        else
            pMember->dwRank = pPrevious->dwRank + 1;
        pPrevious = pMember;
    }
}

// 0x997EA0 / 0x997ED0 / 0x997F00
bool CCharacterDependentData::IsGuildMemberWithRole1(const LWString& strName)
{
    const SGuildMember* pMember = FindGuildMemberByName(strName);
    return pMember && pMember->byAuthority == 1;
}

bool CCharacterDependentData::IsGuildMemberWithRole2(const LWString& strName)
{
    const SGuildMember* pMember = FindGuildMemberByName(strName);
    return pMember && pMember->byAuthority == 2;
}

bool CCharacterDependentData::IsGuildMemberWithRole4(const LWString& strName)
{
    const SGuildMember* pMember = FindGuildMemberByName(strName);
    return pMember && pMember->byAuthority == 4;
}

// 0x997F30
bool CCharacterDependentData::IsGuildMemberWithRole8(const LWString& strName)
{
    const SGuildMember* pMember = FindGuildMemberByName(strName);
    return pMember && pMember->byAuthority == 8;
}

// 0x997F60
bool CCharacterDependentData::IsGuildMemberWithRole16(const LWString& strName)
{
    const SGuildMember* pMember = FindGuildMemberByName(strName);
    return pMember && pMember->byAuthority == 16;
}

// 0x997F90
bool CCharacterDependentData::IsGuildMemberWithRole32(const LWString& strName)
{
    const SGuildMember* pMember = FindGuildMemberByName(strName);
    return pMember && pMember->byAuthority == 32;
}

int CCharacterDependentData::CountGuildMembersWithRole(BYTE byRole)
{
    int nCount = 0;
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = m_guild.mapMembers.begin(); it != m_guild.mapMembers.end(); ++it)
    {
        if (it->second->byAuthority == byRole)
            ++nCount;
    }
    return nCount;
}

// 0x999120
void CCharacterDependentData::AddAllianceGuild(DWORD dwGuildId, BYTE byLevel, const LWString& strName,
                                               const LWString& strMasterName, DWORD dwMasterRefObjId, BYTE byMemberCount)
{
    Assert(!IsAllianceGuild(dwGuildId), 1568, "!IsAllianceGuild(dwGuildID)");
    SAllianceGuild* pGuild = new SAllianceGuild;
    pGuild->dwGuildId     = dwGuildId;
    pGuild->byLevel       = byLevel;
    pGuild->strName       = strName;
    pGuild->strMasterName = strMasterName;
    pGuild->byMemberCount = byMemberCount;
    pGuild->dwMasterRefObjId = dwMasterRefObjId;
    m_guild.mapAllianceGuilds.insert(LMap<DWORD, SAllianceGuild*>::Type::value_type(dwGuildId, pGuild));
}

// 0x996C70
void CCharacterDependentData::RemoveAllianceGuild(DWORD dwGuildId)
{
    LMap<DWORD, SAllianceGuild*>::Type::iterator it = m_guild.mapAllianceGuilds.find(dwGuildId);
    Assert(it != m_guild.mapAllianceGuilds.end(), 1589, "itMap != pMap->end()");
    if (it == m_guild.mapAllianceGuilds.end())
        return;
    delete it->second;
    m_guild.mapAllianceGuilds.erase(it);
}

// 0x996D10
bool CCharacterDependentData::IsAllianceGuild(DWORD dwGuildId)
{
    return m_guild.mapAllianceGuilds.find(dwGuildId) != m_guild.mapAllianceGuilds.end();
}

// 0x996D60
bool CCharacterDependentData::IsAllianceGuildName(const LWString& strName)
{
    for (LMap<DWORD, SAllianceGuild*>::Type::iterator it = m_guild.mapAllianceGuilds.begin();
         it != m_guild.mapAllianceGuilds.end(); ++it)
    {
        if (it->second->strName == strName)
            return true;
    }
    return false;
}

// 0x996E70
SAllianceGuild* CCharacterDependentData::FindAllianceGuild(DWORD dwGuildId)
{
    LMap<DWORD, SAllianceGuild*>::Type::iterator it = m_guild.mapAllianceGuilds.find(dwGuildId);
    return (it != m_guild.mapAllianceGuilds.end()) ? it->second : NULL;
}

// 0x996ED0
SAllianceGuild* CCharacterDependentData::FindAllianceMasterGuild()
{
    return FindAllianceGuild(m_dwAllianceMasterGuildId);
}

// 0x996F30
bool CCharacterDependentData::SetAllianceGuildMasterName(DWORD dwGuildId, const LWString& strMasterName)
{
    SAllianceGuild* pGuild = FindAllianceGuild(dwGuildId);
    if (!pGuild)
        return false;
    pGuild->strMasterName = strMasterName;
    return true;
}

// 0x996F60
bool CCharacterDependentData::SetAllianceGuildLevel(DWORD dwGuildId, BYTE byLevel)
{
    SAllianceGuild* pGuild = FindAllianceGuild(dwGuildId);
    if (!pGuild)
        return false;
    pGuild->byLevel = byLevel;
    return true;
}

// 0x996F80
bool CCharacterDependentData::SetAllianceGuildMemberCount(DWORD dwGuildId, BYTE byCount)
{
    SAllianceGuild* pGuild = FindAllianceGuild(dwGuildId);
    if (!pGuild)
        return false;
    pGuild->byMemberCount = byCount;
    return true;
}

// 0x999260: the entry takes the side of the war that is not the local guild; a war the local guild
// is not part of is dropped.
void CCharacterDependentData::AddHostileGuild(const SGuildWarDef& def, const LWString& strName)
{
    Assert(!IsHostileGuild(def.dwGuildWarID), 1784, "!IsHostileGuild(sGuildWarDef.dwGuildWarID)");

    SHostileGuildWar* pWar = new SHostileGuildWar;
    pWar->bActive             = 1;
    pWar->dwGuildWarID        = def.dwGuildWarID;
    pWar->strHostileGuildName = strName;

    const DWORD dwLocalGuildId = m_guild.dwGuildId;
    if (def.dwGuildIdA == dwLocalGuildId)
    {
        pWar->dwScoreMine      = def.dwScoreA;
        pWar->dwHostileGuildID = def.dwGuildIdB;
        pWar->dwScoreOther     = def.dwScoreB;
    }
    else if (def.dwGuildIdB == dwLocalGuildId)
    {
        pWar->dwScoreMine      = def.dwScoreB;
        pWar->dwHostileGuildID = def.dwGuildIdA;
        pWar->dwScoreOther     = def.dwScoreA;
    }
    else
    {
        delete pWar;
        return;
    }
    pWar->byWarFlag = def.byWarFlag;
    pWar->dwField38 = def.dwValue0C;
    pWar->dwField3C = def.dwValue04;
    m_guild.mapHostileGuilds.insert(LMap<DWORD, SHostileGuildInfo*>::Type::value_type(def.dwGuildWarID, pWar));
}

// 0x996FA0
void CCharacterDependentData::RemoveHostileGuild(DWORD dwWarId)
{
    LMap<DWORD, SHostileGuildInfo*>::Type::iterator it = m_guild.mapHostileGuilds.find(dwWarId);
    Assert(it != m_guild.mapHostileGuilds.end(), 1826, "itMap != pMap->end()");
    if (it == m_guild.mapHostileGuilds.end())
        return;
    delete it->second;
    m_guild.mapHostileGuilds.erase(it);
}

// 0x997030
bool CCharacterDependentData::IsHostileGuild(DWORD dwWarId)
{
    return m_guild.mapHostileGuilds.find(dwWarId) != m_guild.mapHostileGuilds.end();
}

// 0x997080
SHostileGuildInfo* CCharacterDependentData::FindHostileGuild(DWORD dwWarId)
{
    LMap<DWORD, SHostileGuildInfo*>::Type::iterator it = m_guild.mapHostileGuilds.find(dwWarId);
    return (it != m_guild.mapHostileGuilds.end()) ? it->second : NULL;
}

// 0x992BA0
SHostileGuildInfo* CCharacterDependentData::FindHostileGuildById(DWORD dwGuildId)
{
    for (LMap<DWORD, SHostileGuildInfo*>::Type::iterator it = m_guild.mapHostileGuilds.begin();
         it != m_guild.mapHostileGuilds.end(); ++it)
    {
        if (it->second->dwHostileGuildID == dwGuildId)
            return it->second;
    }
    return NULL;
}

// 0x992A90
bool CCharacterDependentData::IsHostileGuildName(const LWString& strName)
{
    for (LMap<DWORD, SHostileGuildInfo*>::Type::iterator it = m_guild.mapHostileGuilds.begin();
         it != m_guild.mapHostileGuilds.end(); ++it)
    {
        if (it->second->strHostileGuildName == strName)
            return true;
    }
    return false;
}

// 0x98B200
void CCharacterDependentData::ClearSiegeGuilds()
{
    m_setSiegeGuilds.clear();
}

// 0x9981F0
bool CCharacterDependentData::AddSiegeGuild(DWORD dwGuildId)
{
    if (!dwGuildId)
        return false;
    m_setSiegeGuilds.insert(dwGuildId);
    return true;
}

// 0x998230
bool CCharacterDependentData::IsSiegeGuild(DWORD dwGuildId)
{
    if (!dwGuildId)
        return false;
    return m_setSiegeGuilds.find(dwGuildId) != m_setSiegeGuilds.end();
}

// 0x998280
int CCharacterDependentData::GetGuildRelationshipCode(DWORD dwGuildId)
{
    if (!g_GlobalDataManager.IsFortressWarActive(g_pLocalPlayer->QuerySiegeFortress()))
        return 0xCD;
    if (!dwGuildId || !m_guild.dwGuildId)
        return 0xC8;
    if (IsSiegeGuild(m_guild.dwGuildId))
        return IsSiegeGuild(dwGuildId) ? 0xC9 : 0xCC;
    if (IsSiegeGuild(dwGuildId))
        return 0xCA;
    if (IsAllianceGuild(dwGuildId) || m_guild.dwGuildId == dwGuildId)
        return 0xCB;
    return 0xCC;
}

// --- guild votes -----------------------------------------------------------------------------------

// 0x99D640
SGuildVote* CCharacterDependentData::FindVoteByType(BYTE byType)
{
    for (LMap<DWORD, SGuildVote*>::Type::iterator it = m_guild.mapVotes.begin(); it != m_guild.mapVotes.end(); ++it)
    {
        if (it->second->byType == byType)
            return it->second;
    }
    return NULL;
}

// 0x99D7E0
void CCharacterDependentData::AddVote(DWORD dwVoteId, BYTE byType, DWORD dwValue0C)
{
    SGuildVote* pVote = new SGuildVote;
    pVote->dwVoteId  = dwVoteId;
    pVote->byType    = byType;
    pVote->dwValue0C = dwValue0C;
    m_guild.mapVotes.insert(LMap<DWORD, SGuildVote*>::Type::value_type(dwVoteId, pVote));
}

// 0x99D8A0
void CCharacterDependentData::RemoveVote(DWORD dwVoteId)
{
    LMap<DWORD, SGuildVote*>::Type::iterator it = m_guild.mapVotes.find(dwVoteId);
    if (it == m_guild.mapVotes.end())
        return;
    delete it->second;
    m_guild.mapVotes.erase(it);
}

// 0x99DA70
DWORD CCharacterDependentData::GetPendingVoteValue()
{
    const SGuildVote* pVote = FindVoteByType(0);
    return pVote ? pVote->dwVoteId : 0;
}

// 0x99DA90
SGuildVote* CCharacterDependentData::FindVote(DWORD dwVoteId)
{
    LMap<DWORD, SGuildVote*>::Type::iterator it = m_guild.mapVotes.find(dwVoteId);
    return (it != m_guild.mapVotes.end()) ? it->second : NULL;
}

// 0x99DAF0: BUG(CL-2014): no check for a missing vote (NULL dereference).
char CCharacterDependentData::ChangeVoteChoice(DWORD dwVoteId, char nOldIndex, char nNewIndex)
{
    SGuildVote* pVote = FindVote(dwVoteId);
    if (nOldIndex != -1)
        pVote->DecrementVoteCount(nOldIndex);
    return pVote->IncrementVoteCount(nNewIndex);
}

// 0x99DB20
SGuildVote* CCharacterDependentData::SetVoteValue0C(DWORD dwVoteId, DWORD dwValue)
{
    SGuildVote* pVote = FindVote(dwVoteId);
    if (pVote)
        pVote->dwValue0C = dwValue;
    return pVote;
}

// --- guild positions --------------------------------------------------------------------------------

// 0x998480: the record of the local character's name.
SGuildPositionRecord* CCharacterDependentData::FindLocalGuildPosition()
{
    LMap<LWString, SGuildPositionRecord*>::Type::iterator it = m_mapGuildPositions.find(g_pLocalPlayer->GetCharName());
    return (it != m_mapGuildPositions.end()) ? it->second : NULL;
}

// 0x99C5B0
bool CCharacterDependentData::RankGuildPositions()
{
    LMultiMap<DWORD, SGuildPositionRecord*>::Type recordsByValue;
    LSet<DWORD>::Type                             values;
    for (LMap<LWString, SGuildPositionRecord*>::Type::iterator it = m_mapGuildPositions.begin();
         it != m_mapGuildPositions.end(); ++it)
    {
        values.insert(it->second->dwValue);
        recordsByValue.insert(LMultiMap<DWORD, SGuildPositionRecord*>::Type::value_type(it->second->dwValue,
                                                                                        it->second));
    }

    m_vecRankedPositions.clear();
    int nPlace = 1;
    for (LSet<DWORD>::Type::iterator itValue = values.begin(); itValue != values.end(); ++itValue)
    {
        std::pair<LMultiMap<DWORD, SGuildPositionRecord*>::Type::iterator,
                  LMultiMap<DWORD, SGuildPositionRecord*>::Type::iterator> range = recordsByValue.equal_range(*itValue);

        LMap<LWString, SGuildPositionRecord*>::Type recordsByName;
        BYTE byRank = (BYTE)nPlace;
        for (LMultiMap<DWORD, SGuildPositionRecord*>::Type::iterator it = range.first; it != range.second; ++it)
        {
            it->second->byRank = byRank;
            LWString strName = it->second->strName;
            recordsByName.insert(LMap<LWString, SGuildPositionRecord*>::Type::value_type(strName, it->second));
            ++nPlace;
        }
        for (LMap<LWString, SGuildPositionRecord*>::Type::iterator it = recordsByName.begin();
             it != recordsByName.end(); ++it)
        {
            m_vecRankedPositions.push_back(it->second);
        }
    }
    return true;
}

// --- reference flags --------------------------------------------------------------------------------

// 0x998640
void CCharacterDependentData::ClearReferenceFlags()
{
    m_mapReferenceFlags.clear();
}

// 0x998590: flag n (1-based) is bit (n - 1) % 32 of word (n - 1) / 32.
bool CCharacterDependentData::TestReferenceFlag(DWORD dwKey, DWORD nFlag)
{
    if (!nFlag)
        return false;
    LMap<DWORD, LVector<DWORD>::Type>::Type::iterator it = m_mapReferenceFlags.find(dwKey);
    if (it == m_mapReferenceFlags.end())
        return false;
    const DWORD nWord = (nFlag - 1) >> 5;
    return (it->second.at(nWord) & (1u << ((nFlag - 1) & 31))) != 0;
}

// 0x99BFF0
void CCharacterDependentData::AppendReferenceFlagWord(DWORD dwKey, DWORD dwWord)
{
    m_mapReferenceFlags[dwKey].push_back(dwWord);
}

// 0x99C130: a missing key appends dwBits as its first word (and reports false).
bool CCharacterDependentData::SetReferenceFlags(DWORD dwKey, DWORD nWordIndex, DWORD dwBits)
{
    LMap<DWORD, LVector<DWORD>::Type>::Type::iterator it = m_mapReferenceFlags.find(dwKey);
    if (it == m_mapReferenceFlags.end())
    {
        AppendReferenceFlagWord(dwKey, dwBits);
        return false;
    }
    if (nWordIndex >= it->second.size())
        return false;
    it->second[nWordIndex] |= dwBits;
    return true;
}

// --- training camp ----------------------------------------------------------------------------------

// 0x98B1C0: BUG(CL-2011): empties the value map without freeing the values.
void CCharacterDependentData::ClearTrainingCampValueMap()
{
    m_mapCampValues.clear();
}

// 0x992EC0
void CCharacterDependentData::ClearTrainingCampMembers()
{
    LMap<DWORD, STrainingCampMember*>::Type& members = m_camp.mapMembers;
    for (LMap<DWORD, STrainingCampMember*>::Type::iterator it = members.begin(); it != members.end(); ++it)
    {
        delete it->second->pNameLabel;
        delete it->second;
    }
    members.clear();
}

// 0x992FE0
void CCharacterDependentData::ResetTrainingCampState()
{
    ClearTrainingCampMembers();
    m_camp.dwCampId  = 0;
    m_camp.byValue20 = 0;
    m_camp.byValue34 = 0;
    m_camp.strName.clear();
    m_camp.strText38.clear();
    m_camp.strText54.clear();
}

// 0x993040: grade 1 holds two members, grade 2 five.
bool CCharacterDependentData::IsCategoryFull(BYTE byGrade)
{
    int nCount = 0;
    for (LMap<DWORD, STrainingCampMember*>::Type::iterator it = m_camp.mapMembers.begin();
         it != m_camp.mapMembers.end(); ++it)
    {
        if (it->second->byValue44 == byGrade)
            ++nCount;
    }
    if (byGrade == 1)
        return nCount == 2;
    if (byGrade == 2)
        return nCount == 5;
    return false;
}

// 0x993120
STrainingCampMember* CCharacterDependentData::FindTrainingCampMemberByName(const LWString& strName)
{
    for (LMap<DWORD, STrainingCampMember*>::Type::iterator it = m_camp.mapMembers.begin();
         it != m_camp.mapMembers.end(); ++it)
    {
        if (it->second->strName == strName)
            return it->second;
    }
    return NULL;
}

// 0x997AC0
STrainingCampMember* CCharacterDependentData::FindTrainingCampMemberByKey(DWORD dwMemberId)
{
    LMap<DWORD, STrainingCampMember*>::Type::iterator it = m_camp.mapMembers.find(dwMemberId);
    return (it != m_camp.mapMembers.end()) ? it->second : NULL;
}

// 0x997900
void CCharacterDependentData::AddTrainingCampMember(DWORD dwValue00, DWORD dwMemberId, DWORD dwValue08,
                                                    const LWString& strName, BYTE byValue44, BYTE byValue46,
                                                    DWORD dwValue48, DWORD dwValue4C, DWORD dwValue50,
                                                    DWORD dwValue54, BYTE byValue58, BYTE byValue59,
                                                    DWORD dwValue5C, BYTE byValue74, DWORD dwValue78,
                                                    WORD wValue7C, WORD wValue7E, WORD wValue80, WORD wValue82,
                                                    const LWString& strText)
{
    STrainingCampMember* pMember = new STrainingCampMember;
    pMember->dwValue08  = dwValue08;
    pMember->dwValue00  = dwValue00;
    pMember->dwMemberId = dwMemberId;
    pMember->strName.assign(strName.c_str(), wcslen(strName.c_str()));
    pMember->byValue44  = byValue44;
    pMember->dwValue48  = dwValue48;
    pMember->byValue46  = byValue46;
    pMember->dwValue4C  = dwValue4C;
    pMember->dwValue50  = dwValue50;
    pMember->byValue58  = byValue58;
    pMember->dwValue54  = dwValue54;
    pMember->byValue59  = byValue59;
    pMember->byValue74  = byValue74;
    pMember->dwValue5C  = dwValue5C;
    pMember->dwValue78  = dwValue78;
    pMember->wValue7E   = wValue7E;
    pMember->wValue7C   = wValue7C;
    pMember->wValue80   = wValue80;
    pMember->wValue82   = wValue82;
    pMember->strText    = strText;
    m_camp.mapMembers.insert(LMap<DWORD, STrainingCampMember*>::Type::value_type(dwMemberId, pMember));

    CGFontTexture* pLabel = new CGFontTexture;
    pMember->pNameLabel = pLabel;
    pLabel->SetTextWithDefaultFont(&strName);
    ComputeRankFromValue(pMember);
}

// 0x98CB60
void CCharacterDependentData::SetTrainingCampName(const LWString& strName)
{
    m_camp.strName.assign(strName.c_str(), wcslen(strName.c_str()));
}

// 0x98CBB0
void CCharacterDependentData::SetTrainingCampNotice(const LWString& strTitle, const LWString& strText)
{
    m_camp.strText38.assign(strTitle, 0, LWString::npos);
    m_camp.strText54.assign(strText, 0, LWString::npos);
}

// 0x98E120
void CCharacterDependentData::ComputeRankFromValue(STrainingCampMember* pMember)
{
    const BYTE byLevel = pMember->byValue59;
    switch (pMember->byValue44)
    {
    case 0:
        if (byLevel >= 60)
        {
            SetTrainingCampName(pMember->strName);
            pMember->byRank = 7;
        }
        break;
    case 1:
        if (byLevel >= 50)
            pMember->byRank = 6;
        else if (byLevel >= 40)
            pMember->byRank = 5;
        break;
    case 2:
        if (byLevel == 0)
            break;
        if (byLevel <= 10)
            pMember->byRank = 1;
        else if (byLevel <= 20)
            pMember->byRank = 2;
        else if (byLevel <= 30)
            pMember->byRank = 3;
        else
            pMember->byRank = 4;
        break;
    }
}

// 0x997B20
void CCharacterDependentData::UpdateTrainingCampMember(DWORD dwMemberId, LWString strText, WORD wValue7C,
                                                       WORD wValue7E, WORD wValue80, WORD wValue82,
                                                       DWORD dwValue78)
{
    STrainingCampMember* pMember = FindTrainingCampMemberByKey(dwMemberId);
    if (!pMember)
        return;
    pMember->strText   = strText;
    pMember->dwValue78 = dwValue78;
    pMember->wValue7C  = wValue7C;
    pMember->wValue7E  = wValue7E;
    pMember->wValue80  = wValue80;
    pMember->wValue82  = wValue82;
}

// 0x997C10
void CCharacterDependentData::RemoveTrainingCampMember(DWORD dwMemberId)
{
    LMap<DWORD, STrainingCampMember*>::Type::iterator it = m_camp.mapMembers.find(dwMemberId);
    if (it == m_camp.mapMembers.end())
        return;
    delete it->second->pNameLabel;
    delete it->second;
    m_camp.mapMembers.erase(it);
}

// 0x997CA0: a missing key is logged (format 0xDE1440) and reported false.
bool CCharacterDependentData::SetTrainingCampMemberValue(DWORD dwKey, DWORD dwValue)
{
    LMap<DWORD, STrainingCampValue*>::Type::iterator it = m_mapCampValues.find(dwKey);
    if (it == m_mapCampValues.end())
        return false;
    it->second->dwValue = dwValue;
    return true;
}

// 0x997D30: BUG(CL-2011): erases the entry without freeing its value.
void CCharacterDependentData::EraseTrainingCampValue(DWORD dwKey)
{
    LMap<DWORD, STrainingCampValue*>::Type::iterator it = m_mapCampValues.find(dwKey);
    if (it != m_mapCampValues.end())
        m_mapCampValues.erase(it);
}

// 0x997DB0
void CCharacterDependentData::CopyTrainingCampValues(LMap<DWORD, STrainingCampValue*>::Type& mapOut)
{
    for (LMap<DWORD, STrainingCampValue*>::Type::iterator it = m_mapCampValues.begin(); it != m_mapCampValues.end(); ++it)
        mapOut.insert(*it);
}

// 0x997E40
STrainingCampValue* CCharacterDependentData::FindTrainingCampValue(DWORD dwKey)
{
    LMap<DWORD, STrainingCampValue*>::Type::iterator it = m_mapCampValues.find(dwKey);
    return (it != m_mapCampValues.end()) ? it->second : NULL;
}

// 0x999960: an existing key is erased first.
void CCharacterDependentData::AddTrainingCampMemberValue(DWORD dwKey, DWORD dwValue)
{
    if (m_mapCampValues.find(dwKey) != m_mapCampValues.end())
        EraseTrainingCampValue(dwKey);
    STrainingCampValue* pValue = new STrainingCampValue;
    pValue->dwKey   = dwKey;
    pValue->dwValue = dwValue;
    m_mapCampValues.insert(LMap<DWORD, STrainingCampValue*>::Type::value_type(dwKey, pValue));
}

// --- packet readers --------------------------------------------------------------------------------

// 0x9965E0
void CCharacterDependentData::ReadGuildData(CMsgStreamBuffer* pMsg)
{
    DWORD   dwGuildId = 0;
    LString strName;
    BYTE    by05 = 0;
    DWORD   dw0C = 0;
    LString strText50;
    LString strText6C;
    *pMsg >> dwGuildId;
    *pMsg >> strName;
    *pMsg >> by05;
    *pMsg >> dw0C;
    *pMsg >> strText50;
    *pMsg >> strText6C;

    SGuildInfo* pGuild = GetGuild();
    MultiToWide(strText50.c_str(), &pGuild->strNoticeTitle);
    MultiToWide(strText6C.c_str(), &pGuild->strNoticeText);

    DWORD dw08 = 0;
    BYTE  by10 = 0;
    BYTE  byMemberCount = 0;
    *pMsg >> dw08;
    *pMsg >> by10;
    *pMsg >> byMemberCount;

    pGuild->dwGuildId = dwGuildId;
    pGuild->by04      = 1;
    MultiToWide(strName.c_str(), &pGuild->strName);
    pGuild->byLevel       = by05;
    pGuild->dwGuildPoints = dw0C;
    pGuild->dw08      = dw08;
    pGuild->bySoldierAbilities = by10;

    for (BYTE byIndex = 0; byIndex < byMemberCount; ++byIndex)
    {
        DWORD   dwMemberId = 0;
        LString strMemberName;
        BYTE    by25 = 0;
        BYTE    by24 = 0;
        DWORD   dw28 = 0;
        DWORD   dw2C = 0;
        DWORD   dwDonatedPoints = 0;
        DWORD   dw34 = 0;
        DWORD   dw38 = 0;
        LString strNickName;
        DWORD   dwRefObjId = 0;
        BYTE    byAuthority = 0;
        BYTE    by26 = 0;
        *pMsg >> dwMemberId;
        *pMsg >> strMemberName;
        *pMsg >> by25;
        *pMsg >> by24;
        *pMsg >> dw28;
        *pMsg >> dw2C;
        *pMsg >> dwDonatedPoints;
        *pMsg >> dw34;
        *pMsg >> dw38;
        *pMsg >> strNickName;
        *pMsg >> dwRefObjId;
        *pMsg >> byAuthority;
        *pMsg >> by26;

        LWString strWideName = MultiToLWString(strMemberName);
        AddGuildMember(dwMemberId, strWideName, dwRefObjId, by24, by25, dw28, dw2C, by26, dwDonatedPoints, dw34,
                       dw38, MultiToLWString(strNickName), byAuthority);
        if (!by25)
            pGuild->strMasterName = strWideName;
    }

    BYTE byVoteCount = 0;
    *pMsg >> byVoteCount;
    for (BYTE byIndex = 0; byIndex < byVoteCount; ++byIndex)
    {
        DWORD dwVoteId  = 0;
        BYTE  byType    = 0;
        DWORD dwValue0C = 0;
        *pMsg >> dwVoteId;
        *pMsg >> byType;
        *pMsg >> dwValue0C;
        AddVote(dwVoteId, byType, dwValue0C);
    }
}

// 0x9993B0
void CCharacterDependentData::ReadFriends(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    for (BYTE byIndex = 0; byIndex < byCount; ++byIndex)
    {
        DWORD   dwFriendId = 0;
        LString strName;
        DWORD   dwRefObjId = 0;
        BYTE    byStatus   = 0;
        *pMsg >> dwFriendId;
        *pMsg >> strName;
        *pMsg >> dwRefObjId;
        *pMsg >> byStatus;
        AddFriend(dwFriendId, MultiToLWString(strName), dwRefObjId, byStatus);
    }
}

// 0x9976A0
void CCharacterDependentData::ReadStoredEntries(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    for (BYTE byIndex = 0; byIndex < byCount; ++byIndex)
    {
        LString strSender;
        DWORD   dwValue1C    = 0;
        DWORD   dwPackedTime = 0;
        BYTE    byReadState  = 0;
        *pMsg >> strSender;
        *pMsg >> dwValue1C;
        *pMsg >> dwPackedTime;
        *pMsg >> byReadState;
        AddStoredEntry(MultiToLWString(strSender), dwValue1C, dwPackedTime, byReadState);
    }
    m_bStoredEntriesLoaded = 1;
}

// 0x99A810
void CCharacterDependentData::ReadAllianceGuilds(CMsgStreamBuffer* pMsg)
{
    *pMsg >> m_dw248;
    *pMsg >> m_dwAllianceId;
    DWORD dwMasterGuildId = 0;
    BYTE  byCount = 0;
    *pMsg >> dwMasterGuildId;
    *pMsg >> byCount;
    SetAllianceMasterGuildId(dwMasterGuildId);

    for (BYTE byIndex = 0; byIndex < byCount; ++byIndex)
    {
        DWORD   dwGuildId = 0;
        LString strName;
        BYTE    byLevel = 0;
        LString strMasterName;
        DWORD   dwMasterRefObjId = 0;
        BYTE    byMemberCount = 0;
        *pMsg >> dwGuildId;
        *pMsg >> strName;
        *pMsg >> byLevel;
        *pMsg >> strMasterName;
        *pMsg >> dwMasterRefObjId;
        *pMsg >> byMemberCount;

        LWString strWideName = MultiToLWString(strName);
        AddAllianceGuild(dwGuildId, byLevel, strWideName, MultiToLWString(strMasterName), dwMasterRefObjId, byMemberCount);
        g_guildManager.UpdateGuildEmblems(&strWideName, dwGuildId, (DWORD)-1, m_dw248,
                                         m_dwAllianceId);
    }
}

// 0x99AB20
void CCharacterDependentData::ReadHostileGuilds(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    for (BYTE byIndex = 0; byIndex < byCount; ++byIndex)
    {
        SGuildWarDef def;
        def.Read(pMsg);
        if (!def.dwGuildWarID)
            continue;
        LString strName;
        *pMsg >> strName;
        AddHostileGuild(def, MultiToLWString(strName));
    }
    // A non-empty list puts the local guild into the war set.
    if (byCount)
        g_guildWarMap.insert(GetGuild()->dwGuildId);
}

// 0x999550: the two strings live across the loop in the original.
void CCharacterDependentData::ReadTrainingCampMembers(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    Assert(byCount <= 8, 2388, "TraningCampMember is Over than 8");

    LString strName;
    LString strText;
    for (BYTE byIndex = 0; byIndex < byCount; ++byIndex)
    {
        DWORD dwValue00 = 0, dwMemberId = 0, dwValue08 = 0;
        BYTE  byValue44 = 0, byValue46 = 0;
        DWORD dwValue48 = 0, dwValue4C = 0, dwValue50 = 0, dwValue54 = 0;
        BYTE  byValue58 = 0, byValue59 = 0;
        DWORD dwValue5C = 0;
        BYTE  byValue74 = 0;
        DWORD dwValue78 = 0;
        WORD  wValue7C = 0, wValue7E = 0, wValue80 = 0, wValue82 = 0;
        *pMsg >> dwValue00;
        *pMsg >> dwMemberId;
        *pMsg >> dwValue08;
        *pMsg >> strName;
        *pMsg >> byValue44;
        *pMsg >> byValue46;
        *pMsg >> dwValue48;
        *pMsg >> dwValue4C;
        *pMsg >> dwValue50;
        *pMsg >> dwValue54;
        *pMsg >> byValue58;
        *pMsg >> byValue59;
        *pMsg >> dwValue5C;
        *pMsg >> byValue74;
        *pMsg >> dwValue78;
        *pMsg >> wValue7C;
        *pMsg >> wValue7E;
        *pMsg >> wValue80;
        *pMsg >> wValue82;
        *pMsg >> strText;
        AddTrainingCampMember(dwValue00, dwMemberId, dwValue08, MultiToLWString(strName), byValue44, byValue46,
                              dwValue48, dwValue4C, dwValue50, dwValue54, byValue58, byValue59, dwValue5C,
                              byValue74, dwValue78, wValue7C, wValue7E, wValue80, wValue82,
                              MultiToLWString(strText));
    }
}

// 0x99ACE0
void CCharacterDependentData::ReadTrainingCampData(CMsgStreamBuffer* pMsg)
{
    DWORD   dwCampId = 0;
    DWORD   adwValues[4];
    BYTE    byValue34 = 0;
    LString strText38;
    LString strText54;
    *pMsg >> dwCampId;
    pMsg->ReadBytes(adwValues, sizeof(adwValues));
    *pMsg >> byValue34;
    *pMsg >> strText38;
    *pMsg >> strText54;

    STrainingCampInfo* pCamp = GetTrainingCamp();
    MultiToWide(strText38.c_str(), &pCamp->strText38);
    MultiToWide(strText54.c_str(), &pCamp->strText54);
    pCamp->dwCampId  = dwCampId;
    pCamp->byValue20 = 1;
    pCamp->dwValue24 = adwValues[0];
    pCamp->dwValue28 = adwValues[1];
    pCamp->dwValue2C = adwValues[2];
    pCamp->dwValue30 = adwValues[3];
    pCamp->byValue34 = byValue34;
    ReadTrainingCampMembers(pMsg);
}

// 0x99D920
void CCharacterDependentData::ReadVoteResult(CMsgStreamBuffer* pMsg)
{
    DWORD dwVoteId    = 0;
    DWORD dwValue0C   = 0;
    BYTE  byChoiceCount = 0;
    *pMsg >> dwVoteId;
    *pMsg >> dwValue0C;
    *pMsg >> byChoiceCount;

    LMap<DWORD, SGuildVote*>::Type::iterator it = GetGuild()->mapVotes.find(dwVoteId);
    if (it == GetGuild()->mapVotes.end())
    {
        // 0xDE1604 (CP949): "wrong vote ID [%d]".
        if (!BSAssertDialog(124, s_szVoteFile, "\xc0\xdf\xb8\xf8\xb5\xc8 \xc5\xf5\xc7\xa5ID [%d]", dwVoteId))
            __debugbreak();
        // BUG(CL-2015): the original goes on with the end iterator (checked-iterator failure); the
        // port skips the update (the choices stay unread).
        return;
    }

    SGuildVote* pVote = it->second;
    pVote->dwValue0C = dwValue0C;
    pVote->byState   = 1;
    pVote->dwValue10 = byChoiceCount;
    for (BYTE byIndex = 0; byIndex < byChoiceCount; ++byIndex)
    {
        SGuildVoteChoice choice;
        choice.dwChoiceId = 0;
        choice.byCount    = 0;
        *pMsg >> choice.dwChoiceId;
        *pMsg >> choice.byCount;
        pVote->listChoices.push_back(choice);
    }
}

// --- free ------------------------------------------------------------------------------------------

// 0x98CAA0
LString GetKindredIconPath(BYTE byCountry, BOOL bSmall)
{
    LString strPath;
    if (byCountry == 0)
        strPath = bSmall ? "interface\\ifcommon\\com_kindred_china16.ddj" : "interface\\ifcommon\\com_kindred_china.ddj";
    else if (byCountry == 1)
        strPath = bSmall ? "interface\\ifcommon\\com_kindred_europe16.ddj" : "interface\\ifcommon\\com_kindred_europe.ddj";
    return strPath;
}

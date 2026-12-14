#include "SR_GameServer/CmdSrcNet.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjChar.h"
#include "ServerCommon/GMLevelManager.h"

extern IBSNet* g_pBSNet;


// The dynamic initializers of this file run in the original order (table 0xAD94B8 .. 0xAD94C0):
// the map (0x40B0F0) first, then the four filters (0x40B520), then the opcodes of kind 2
// (0xACB050). The map must be defined before the init objects: its constructor would otherwise
// run after the registration and drop the filters.
COpcodeFilterMap g_mapOpcodeFilter;

namespace
{

// 0x40b520: the dynamic initializer of the static object 0xCC3F88 (no data of its own).
struct COpcodeFilterInit
{
    COpcodeFilterInit()
    {
        (new COpcodeFilter(&COpcodeFilter::IsListed))->Register(0);
        (new COpcodeFilter(&COpcodeFilter::IsNotListed))->Register(1);
        (new COpcodeFilter(&COpcodeFilter::IsListed))->Register(2);
        (new COpcodeFilter(&COpcodeFilter::IsListed))->Register(3);
    }
};

COpcodeFilterInit s_OpcodeFilterInit;

// 0xACB050: the dynamic initializer after it (no object, no atexit): filter kind 2 lists 0x3053
// and 0x7025.
struct COpcodeFilterKind2Init
{
    COpcodeFilterKind2Init()
    {
        COpcodeFilter::GetKind2()->Add(0x3053);
        COpcodeFilter::GetKind2()->Add(0x7025);
    }
};

COpcodeFilterKind2Init s_OpcodeFilterKind2Init;

}  // namespace

// ---------------------------------------------------------------------------------------------
// CCmdSource

CCmdSource::~CCmdSource()
{
    m_pOwner = NULL;
    if (m_CmdQue.GetSize())
        BSAssertFail();
}

BOOL CCmdSource::PushCmd(CMsg* pMsg)
{
    if (m_CmdQue.m_nMaxSize != -1 && m_CmdQue.m_Que.size() >= (unsigned)m_CmdQue.m_nMaxSize)
        return FALSE;
    m_CmdQue.m_Que.push_back(pMsg);
    return TRUE;
}

void CCmdSource::ProcessCmds()
{
    CMsg* pMsg = NULL;
    while (m_CmdQue.Pop(pMsg) == TRUE)
    {
        if (m_pOwner)
            m_pOwner->OnCmd(pMsg);
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        ReleaseCmdMsg(pMsg);
    }
}

// ---------------------------------------------------------------------------------------------
// CCmdSrcNet

CCmdSrcNet::CCmdSrcNet()
{
    m_Info.Clear();
    m_dwCreateTick = GetTickCount();
    m_Info.Clear();
}

CCmdSrcNet::~CCmdSrcNet()
{
    m_pOwner = NULL;
    CCmdSource::ProcessCmds();
    if (m_Info.dwJID)
        GetSingleton_CCmdDispatcher()->Remove(m_Info.dwJID);
    m_Info.Clear();
}

CMsg* CCmdSrcNet::AllocCmdMsg(WORD wOpcode)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(wOpcode);
    return pMsg;
}

LONG CCmdSrcNet::ReleaseCmdMsg(CMsg* pMsg)
{
    return g_pBSNet->ReleaseMsg(pMsg);
}

void CCmdSrcNet::Destroy()
{
    // The original tests the object (the callers never pass NULL).
    if (this)
        delete this;
}

BOOL CCmdSrcNet::Register()
{
    return GetSingleton_CCmdDispatcher()->Add(m_Info.dwJID, this);
}

BOOL CCmdSrcNet::Unregister()
{
    return GetSingleton_CCmdDispatcher()->Remove(m_Info.dwJID) != NULL;
}

BOOL CCmdSrcNet::Init(CGObjChar* pOwner, const GAME_USER_INFO* pInfo)
{
    if (GObj_Cast(pOwner)->IsPC() != 1)
        BSAssertFail();
    m_pOwner = pOwner;
    memcpy(&m_Info, pInfo, sizeof(m_Info));
    return TRUE;
}

void CCmdSrcNet::SetExtra(BYTE byKind, const DWORD* pValue)
{
    if (byKind > 4)
        BSAssertFail();
    GAME_USER_EXTRA& extra = m_Info.aExtra[byKind - 3];
    extra.adwValue[0] = pValue[0];
    extra.adwValue[1] = pValue[1];
    extra.adwValue[2] = pValue[2];
    extra.bSet = 1;
    extra.adwValue[3] = pValue[3];
}

void CCmdSrcNet::ClearExtra(BYTE byKind)
{
    if (byKind > 4)
        BSAssertFail();
    m_Info.aExtra[byKind - 3].bSet = 0;
}

BOOL CCmdSrcNet::GetExtra(BYTE byKind, DWORD* pValue)
{
    if (byKind > 4)
        BSAssertFail();
    const GAME_USER_EXTRA& extra = m_Info.aExtra[byKind - 3];
    if (!extra.bSet)
        return FALSE;
    pValue[0] = extra.adwValue[0];
    pValue[1] = extra.adwValue[1];
    pValue[2] = extra.adwValue[2];
    pValue[3] = extra.adwValue[3];
    return TRUE;
}

BOOL CCmdSrcNet::IsGMByLevel()
{
    return GetSingleton_CGMLevelManager()->HasGMLevelForIP(m_Info.bySecLevel);
}

BOOL CCmdSrcNet::HasGMPermission(WORD wCommand)
{
    return GetSingleton_CGMLevelManager()->HasCommandLevel(wCommand, m_Info.bySecLevel);
}

BOOL CCmdDispatcher::Add(DWORD dwJID, CCmdSrcNet* pSource)
{
    if (Find(dwJID))
        return FALSE;
    m_mapSource.insert(CmdSrcNetMap::value_type(dwJID, pSource));
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// The opcode filters

void COpcodeFilter::Add(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcode.size(); ++i)
    {
        if (m_vecOpcode[i] == wOpcode)
            return;
    }
    m_vecOpcode.push_back(wOpcode);
}

BOOL COpcodeFilter::IsNotListed(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcode.size(); ++i)
    {
        if (m_vecOpcode[i] == wOpcode)
            return FALSE;
    }
    return TRUE;
}

BOOL COpcodeFilter::IsListed(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcode.size(); ++i)
    {
        if (m_vecOpcode[i] == wOpcode)
            return TRUE;
    }
    return FALSE;
}

COpcodeFilterMap::~COpcodeFilterMap()
{
    for (iterator it = begin(); it != end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    clear();
}

BOOL COpcodeFilter::Register(BYTE byKind)
{
    if (g_mapOpcodeFilter.find(byKind) != g_mapOpcodeFilter.end())
        return FALSE;
    g_mapOpcodeFilter[byKind] = this;
    return TRUE;
}

COpcodeFilter* COpcodeFilter::GetKind2()
{
    OpcodeFilterMap::iterator it = g_mapOpcodeFilter.find(2);
    if (it == g_mapOpcodeFilter.end())
        BSAssertFail();
    return it->second;
}

// ---------------------------------------------------------------------------------------------
// CGMLevelManager (game server only)

// 0x82a070. The checked iterator of the original throws "invalid map/set<T> iterator" (sub_82A660)
// on a dereference of end(), which the end() test before it rules out.
BOOL CGMLevelManager::HasCommandLevel(WORD wCommand, BYTE bySecLevel)
{
    GMCommandLevelMap::iterator it = m_mapCommandLevel.find(wCommand);
    if (it == m_mapCommandLevel.end())
    {
        LogPrintf(0x2000000, "GM command rejected: unknown command %u", unsigned(wCommand));
        return FALSE;
    }
    const BYTE rank = FindGMLevelByIP(bySecLevel);
    if (rank >= it->second)
        return TRUE;
    LogPrintf(0x2000000, "GM command rejected: command=%u content_group=%u rank=%u required=%u",
              unsigned(wCommand), unsigned(bySecLevel), unsigned(rank), unsigned(it->second));
    return FALSE;
}

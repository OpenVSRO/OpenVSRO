#include "QuestGameServer.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/RefData/ReferenceData.h"         // CReferenceData::m_mapQuest
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/GameExtern.h"              // GameReferenceData_FindObj(ByCodeName)
#include "EngineCommon/EngineMath.h"                // RegionID::GetOffset
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorld.h"
#include "SR_GameServer/SiegeFortress/GameWorld_Siege.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"         // GameWorld_FindRegion, CGameWorldMgr::SpawnMonster
#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/Item/GItemExpendable.h"
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/GameWorld/MapFind.h"
#include "QuestManager.h"
#include "NavMesh_New/RegionManagerBody.h"
#include "ServerCommon/ShardDB.h"

#include "BSNet/Msg/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/Object/GObjPC_Calls.h"
#include "SR_GameServer/Object/GObjPCProvidedA.h"
#include "NavMesh_New/RegionID.h"
#include "SR_GameServer/AI/GameAI.h"
#include "ServerCommon/RefData/RefDataObj.h"
#include "BSLib/DB/Database.h"
#include "SR_GameServer/Event/EventArg.h"

// ---------------------------------------------------------------------------------------------
// Defined elsewhere

// sub_44B4B0 (GItemExpendable.h): the TypeID of a summonable COS.
// TypeID_Is44B4B0: RefTypeID_Is (bionic, 1, 2, 3; sub_44B4B0 is its instance, rizin: bit 1, 0x1C = 4, 0x60 = 0x40, 0x780 = 0x180; LINKGAP pass 3).

// sub_501AC0 (GObjPC_COSManager.h): the row of the key in the map (here the tactics +0x238 of
// the game reference data), NULL without one.
void* RefDataMap238_Find(void* pMap, DWORD dwKey);

// The game AI entry of a reference object (sub_54C0E0, GObjPC_COSManager.h).
struct RefObjCommon;

// ---------------------------------------------------------------------------------------------
// Provided by GS77: sub_5F75F0 (manager in ecx, key in edi).
// CGameWorldMgr::Sub5F75F0: GameWorldMgr.h.
// sub_6BC0E0 / sub_6BC3B0: CReferenceData::PickTrapMonster / PickEventItem (ReferenceData.h).

namespace
{

typedef CClassLink<CGObjChar> CharLink;

inline CGObjChar* CharFromLink(CharLink* pLink)
{
    return (CGObjChar*)((BYTE*)pLink - FIELD_OFFSET(CGObjChar, m_Link));
}

// An NPC (slot 9) whose code name equals the name (CompareStringA, case-insensitive).
BOOL IsNPCOfCodeName(CGObjChar* pChar, const char* pszCodeName)
{
    if (!pChar->IsNPCNPC())
        return FALSE;
    const char* pszName = pChar->GetCodeName();
    int nLength = lstrlenA(pszCodeName);
    return CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszName, lstrlenA(pszName),
                          pszCodeName, nLength) == CSTR_EQUAL;
}

// The stack counts of the item on the object (slot 137): kind 2 all of them, kind 1 the count of
// the stack from the slot on (-1: the first), kind 0 the slot of that stack.
inline int InquireItem(IGObj* pObj, DWORD dwItem, int nKind, int nSlot)
{
    return pObj->InquireSameItem(0, dwItem, nKind, nSlot, 1);
}

// Slot 140: the count removed from the stack of the slot; the result (a WORD 1 on success) goes
// to the out parameter, the last argument 1 for the check pass.
inline BOOL DelItem(IGObj* pObj, int nSlot, int nCount, DWORD* pdwResult, int nCheck)
{
    pObj->DelItem_EXT(0, nSlot, nCount, (DWORD)(DWORD_PTR)pdwResult, 0, nCheck);
    return (WORD)*pdwResult == 1;
}

// One pass of slot 47: the count from the stacks of the item in turn.
BOOL DelItemsMode0Pass(IGObj* pObj, DWORD dwItem, int nCount, DWORD* pdwResult, int nCheck)
{
    while (nCount > 0)
    {
        int nStack = InquireItem(pObj, dwItem, 1, -1);
        if (!nStack)
            return FALSE;
        int nSlot = InquireItem(pObj, dwItem, 0, -1);
        if (nStack >= nCount)
            return DelItem(pObj, nSlot, nCount, pdwResult, nCheck);
        if (!DelItem(pObj, nSlot, nStack, pdwResult, nCheck))
            return FALSE;
        nCount -= nStack;
    }
    return TRUE;
}

// One pass of slot 50: the count from the items in turn, each up to what it has, slot by slot.
BOOL DelItemsMode3Pass(IGObj* pObj, const DWORD* pdwItem, int nItemCount, int nCount,
                       DWORD* pdwResult, int nCheck)
{
    for (int i = 0; i < nItemCount; ++i, ++pdwItem)
    {
        if (nCount <= 0)
            break;
        int nHave = InquireItem(pObj, *pdwItem, 2, -1);
        if (!nHave)
            continue;
        int nTake = nCount;
        if (nCount >= nHave)
            nTake = nHave;
        int nSlot = 0;
        while (nTake > 0)
        {
            int nStack = InquireItem(pObj, *pdwItem, 1, nSlot);
            if (!nStack)
                break;
            nSlot = InquireItem(pObj, *pdwItem, 0, nSlot);
            if (nTake > nStack)
            {
                if (!DelItem(pObj, nSlot, nStack, pdwResult, nCheck))
                    return FALSE;
                nTake -= nStack;
            }
            else
            {
                if (!DelItem(pObj, nSlot, nTake, pdwResult, nCheck))
                    return FALSE;
                nTake = 0;
            }
        }
        if (nCount > nHave)
            nCount -= nHave;
        else
            nCount = 0;
    }
    return TRUE;
}

// The position of a spot as the client gets it: three ints in one 12-byte write (sub_57A8F0,
// stream in esi: one bounds check for the twelve bytes).
struct SPOT_POSITION
{
    int     x;
    int     y;
    int     z;
};

C_ASSERT(sizeof(SPOT_POSITION) == 12);

inline SPOT_POSITION Spot_GetPosition(const sSpot* pSpot)
{
    SPOT_POSITION pos;
    pos.x = (int)pSpot->m_Place.x;
    pos.y = (int)pSpot->m_Place.y;
    pos.z = (int)pSpot->m_Place.z;
    return pos;
}

inline DWORD Spot_GetID(const sSpot* pSpot)
{
    return (DWORD)(DWORD_PTR)pSpot;
}

// The 0x30D7 notice of a removed spot, when the owner gets a message.
void SpotMgr_SendRemoved(CGObjPC_SpotManager* pMgr, sSpot* pSpot)
{
    CMsg* pMsg = pMgr->m_pOwner->AllocMsgForPeer(0x30D7);
    if (pMsg)
    {
        DWORD dwID = Spot_GetID(pSpot);
        pMsg->WriteBytes(&dwID, 4);
        pMgr->m_pOwner->SendMsgToPeer(pMsg);
    }
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// sSpot

void sSpot::Release()
{
    PoolObject_Release(this, "sSpot");
}

sSpot* Spot_New()
{
    return PoolObject_Alloc<sSpot>();
}

void Spot_Delete(sSpot** pp)
{
    PoolObject_FreePtr(*pp);
}

void Spot_WriteToMsg(const sSpot* pSpot, CMsg* pMsg)
{
    SPOT_POSITION pos = Spot_GetPosition(pSpot);
    DWORD dwID = Spot_GetID(pSpot);
    pMsg->WriteBytes(&dwID, 4);
    pMsg->WriteBytes(&pSpot->m_byKind, 1);
    pMsg->WriteBytes(&pSpot->m_by28, 1);
    pMsg->WriteBytes(&pSpot->m_Place.wRegionID, 2);
    pMsg->WriteBytes(&pos, 12);
    if (pSpot->m_byKind & 2)
        pMsg->WriteBytes(&pSpot->m_dwObjID, 4);
}

CByteStream* Spot_WriteToStream(const sSpot* pSpot, CByteStream* pStream)
{
    SPOT_POSITION pos = Spot_GetPosition(pSpot);
    pStream->Write<DWORD>(Spot_GetID(pSpot))
        .Write<BYTE>(pSpot->m_byKind)
        .Write<BYTE>(pSpot->m_by28)
        .Write<WORD>(pSpot->m_Place.wRegionID)
        .Write<SPOT_POSITION>(pos);
    if (pSpot->m_byKind & 2)
        return &pStream->Write<DWORD>(pSpot->m_dwObjID);
    return pStream;
}

// ---------------------------------------------------------------------------------------------
// CGObjPC_SpotManager

CGObjPC_SpotManager::CGObjPC_SpotManager()
{
}

CGObjPC_SpotManager::~CGObjPC_SpotManager()
{
}

// sub_5797E0 (quest ID in eax; manager, kind, +28, the object ID, the flag and the place
// pushed): with the flag the spots of the quest go first; the new spot is announced (0x30D6).
// Returns the spot.
int SpotMgr_RegisterSpot(DWORD dwArg1, CGObjPC_SpotManager* pMgr, BYTE byKind, DWORD dwArg3,
                         DWORD dwObjID, DWORD dwArg5, GOBJ_PLACE place)
{
    if (dwArg5)
        SpotMgr_UnregisterSpotByQuest(pMgr, dwArg1);
    sSpot* pSpot = Spot_New();
    pSpot->m_byKind = byKind;
    pSpot->m_Place = place;
    pSpot->m_dwObjID = dwObjID;
    pSpot->m_dwQuestID = dwArg1;
    pSpot->m_by28 = (BYTE)dwArg3;
    pMgr->m_listSpot.push_back(pSpot);

    CMsg* pMsg = pMgr->m_pOwner->AllocMsgForPeer(0x30D6);
    if (pMsg)
    {
        Spot_WriteToMsg(pSpot, pMsg);
        pMgr->m_pOwner->SendMsgToPeer(pMsg);
    }
    return (int)(INT_PTR)pSpot;
}

// sub_5798B0 (ID in ecx, manager pushed): the spot of the ID removed (0x30D7). eax: the list's
// head node when there is no such spot, else the address of the erase's iterator temporary (a
// stack address; the address of a local here).
BOOL SpotMgr_UnregisterSpot(DWORD dwSpotID, CGObjPC_SpotManager* pMgr)
{
    CGObjPC_SpotManager::SpotList& list = pMgr->m_listSpot;
    for (CGObjPC_SpotManager::SpotList::iterator it = list.begin(); it != list.end(); ++it)
    {
        sSpot* pSpot = *it;
        if (Spot_GetID(pSpot) != dwSpotID)
            continue;
        SpotMgr_SendRemoved(pMgr, pSpot);
        Spot_Delete(&pSpot);
        CGObjPC_SpotManager::SpotList::iterator itNext = list.erase(it);
        return (BOOL)(INT_PTR)&itNext;
    }
    return (BOOL)(INT_PTR)list.end()._Mynode();
}

// sub_579950 (__stdcall manager, quest ID): every spot of the quest removed (0x30D7 each).
// Returns the address of the list (+04).
BOOL SpotMgr_UnregisterSpotByQuest(CGObjPC_SpotManager* pMgr, DWORD dwQuestID)
{
    CGObjPC_SpotManager::SpotList& list = pMgr->m_listSpot;
    CGObjPC_SpotManager::SpotList::iterator it = list.begin();
    while (it != list.end())
    {
        sSpot* pSpot = *it;
        if (pSpot->m_dwQuestID != dwQuestID)
        {
            ++it;
            continue;
        }
        SpotMgr_SendRemoved(pMgr, pSpot);
        Spot_Delete(&pSpot);
        it = list.erase(it);
    }
    return (BOOL)(INT_PTR)&list;
}

// sub_579A60 (stream in eax, manager in ecx; CGObjPC::vf294): the count (a BYTE) and every
// spot. Returns the stream.
CByteStream* SpotManager_WriteToStream(CByteStream* pStream, CGObjPC_SpotManager* pMgr)
{
    CByteStream* pResult = &pStream->Write<BYTE>((BYTE)pMgr->m_listSpot.size());
    for (CGObjPC_SpotManager::SpotList::iterator it = pMgr->m_listSpot.begin();
         it != pMgr->m_listSpot.end(); ++it)
    {
        pResult = Spot_WriteToStream(*it, pStream);
    }
    return pResult;
}

// sub_579AC0 (__stdcall; CGObjPC::vf214): every spot given back (no notice), the list emptied,
// the owner NULL. Returns the list's head node.
int SpotManager_Clear(CGObjPC_SpotManager* pMgr)
{
    for (CGObjPC_SpotManager::SpotList::iterator it = pMgr->m_listSpot.begin();
         it != pMgr->m_listSpot.end(); ++it)
    {
        sSpot* pSpot = *it;
        Spot_Delete(&pSpot);
    }
    pMgr->m_listSpot.clear();
    pMgr->m_pOwner = NULL;
    return (int)(INT_PTR)pMgr->m_listSpot.end()._Mynode();
}

// ---------------------------------------------------------------------------------------------
// The pool (initializer 0x579BA0, atexit 0x579C60).

CChunkAllocatorST<sSpot> sSpot::s_Pool(NULL, 0, 500, "sSpot");

// ---------------------------------------------------------------------------------------------
// Quest::sTimer

void Quest::sTimer::Release()
{
    PoolObject_Release(this, "sTimer");
}

Quest::sTimer* Quest::Timer_New()
{
    return PoolObject_Alloc<sTimer>();
}

void Quest::Timer_Delete(sTimer** pp)
{
    PoolObject_FreePtr(*pp);
}

// ---------------------------------------------------------------------------------------------
// Quest::CGameServer

Quest::CGameServer::CGameServer()
{
    g_pQuestGameServer = this;
}

int Quest::CGameServer::UpdateTimers()
{
    for (TimerList::iterator it = m_listTimer.begin(); it != m_listTimer.end(); ++it)
    {
        sTimer* pTimer = *it;
        if (GetTick() - pTimer->m_dwLastTick > pTimer->m_dwInterval)
        {
            GetSingleton_CQuestManager()->OnQuestDataJob(pTimer->m_dwQuestID, NULL,
                                        0, NULL, 2, 0);
            pTimer->m_dwLastTick = GetTick();
        }
    }
    return (int)(INT_PTR)&m_listTimer;
}

int Quest::CGameServer::Log(DWORD dwFlags, const char* pszFormat, ...)
{
    char szText[0x400];
    va_list args;
    va_start(args, pszFormat);
    int nLength = _vsnprintf_s(szText, 0x400, 0x3FF, pszFormat, args);
    va_end(args);
    if ((unsigned int)nLength >= 0x400)
    {
        szText[0x3FF] = 0;
        BSAssertFail();
    }
    else if (nLength == 0x3FF)
    {
        szText[0x3FF] = 0;
    }
    // BUG(GS-1151): the formatted text is passed as the format of LogPrintf.
    return LogPrintf(dwFlags, szText);
}

int Quest::CGameServer::AddTimer(DWORD dwQuestID, DWORD dwInterval)
{
    sTimer* pTimer = Timer_New();
    pTimer->m_dwQuestID = dwQuestID;
    pTimer->m_dwInterval = dwInterval;
    pTimer->m_dwLastTick = GetTick();
    int nEax;
    if (m_listTimer.empty())
        nEax = (int)(INT_PTR)m_listTimer.end()._Mynode();
    else
        nEax = (int)(INT_PTR)(--m_listTimer.end())._Mynode();
    m_listTimer.push_back(pTimer);
    return nEax;
}

int Quest::CGameServer::ClearTimers()
{
    for (TimerList::iterator it = m_listTimer.begin(); it != m_listTimer.end(); ++it)
        Timer_Delete(&*it);
    m_listTimer.clear();
    return (int)(INT_PTR)m_listTimer.end()._Mynode();
}

int Quest::CGameServer::Rand()
{
    return rand();
}

// The reference object must be a monster for kind 0 (TypeID 1-2-1-1 .. as the masks say),
// TypeID_Is1_2_1 for kind 1, a summonable COS with an owner for kind 2 (the owner must be a
// player: else an assert and 0); other kinds are not checked. The region of the place must be
// loaded; a place without a cell is resolved first. The angle is in degrees.
int Quest::CGameServer::SpawnMonster(const DWORD* pdwWorldInstance, BYTE byKind,
                                     DWORD dwRefObjID, DWORD dwTacticsID, GOBJ_PLACE place,
                                     DWORD dwAngle, float fRadius, IGObj* pOwner, BYTE byFlags)
{
    const BYTE* pRefObj = (const BYTE*)((CReferenceData*)((GetSingleton_CGameReferenceData())))->FindRefObj(dwRefObjID);
    if (!pRefObj)
        return 0;
    WORD wTypeID = *(const WORD*)(pRefObj + 0x80);
    if (byKind == 0)
    {
        if (!(wTypeID & 0x02) || (wTypeID & 0x1C) != 0x04 || (wTypeID & 0x60) != 0x40 ||
            (wTypeID & 0x780) != 0x100)
            return 0;
    }
    else if (byKind == 1)
    {
        BOOL bResult = TypeID_Is1_2_1(&wTypeID);
        if (!bResult)
            return bResult;
    }
    else if (byKind == 2)
    {
        if (!RefTypeID_Is(wTypeID, 1, 1, 2, 3) || !pOwner)
            return 0;
    }

    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld((WORD)*pdwWorldInstance);
    // BUG(GS-1150): the world is not checked; a world ID without a world crashes here.
    const BYTE* pRegion = GameWorld_FindRegion(pWorld->GetWorldMap(),
                                               place.wRegionID);
    if (!pRegion || !*(const DWORD*)(pRegion + 0x0C))
        return 0;
    if (!place.dw00)
    {
        g_pRegionManager->ResolveCell(&place, 0);
        if (!place.dw00)
            return 0;
    }
    void* pTactics = RefDataMap238_Find((BYTE*)GetSingleton_CGameReferenceData() + 0x238,
                                        dwTacticsID);
    float fAngle = (float)((double)(WORD)dwAngle * 0.01745329238474369);
    IGObj* pSpawnOwner = NULL;
    if (byKind == 2)
    {
        pSpawnOwner = pOwner;
        if (!pOwner || !pOwner->IsPC())
        {
            BSAssertFail();
            return 0;
        }
    }
    // The BYTE argument goes out in a DWORD whose upper bytes are left from the TypeID (kinds
    // 0 .. 2) or from the stack.
    return (int)(INT_PTR)GetSingleton_CGameWorldMgr()->SpawnMonster(
        &place, *pdwWorldInstance, (int)(INT_PTR)pSpawnOwner, pRefObj, 0, (int)(INT_PTR)pTactics,
        fAngle, fRadius, (BYTE)(byFlags & 0x0F), 0, 0, 0.0f, 1);
}

CGObjChar* Quest::CGameServer::FindObject(DWORD dwID)
{
    return CGame::FindObjectByID(dwID);
}

CGObjChar* Quest::CGameServer::FindNPCByCodeName(const char* pszCodeName)
{
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CGObjChar* pChar = CharFromLink(pLink);
        if (IsNPCOfCodeName(pChar, pszCodeName))
            return pChar;
    }
    return NULL;
}

int Quest::CGameServer::FindNPCsByCodeName(const char* pszCodeName,
                                           std::vector<CGObjChar*>* pvecNPC)
{
    pvecNPC->erase(pvecNPC->begin(), pvecNPC->end());
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CGObjChar* pChar = CharFromLink(pLink);
        if (IsNPCOfCodeName(pChar, pszCodeName))
            pvecNPC->push_back(pChar);
    }
    return (int)pvecNPC->size();
}

DWORD Quest::CGameServer::GetRefObjIDByCodeName(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName);
    const BYTE* pRefObj = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                              strCodeName);
    if (!pRefObj)
        return 0;
    return *(const DWORD*)(pRefObj + 8);
}

DWORD Quest::CGameServer::GetTick()
{
    return ::GetTickCount();
}

int Quest::CGameServer::CompareText(const char* psz1, const char* psz2)
{
    int nLength2 = lstrlenA(psz2);
    return CompareStringA(0x400, 0, psz1, lstrlenA(psz1), psz2, nLength2) - 2;
}

DWORD Quest::CGameServer::GetQuestIDByCodeName(const char* pszCodeName)
{
    const BYTE* pQuest = GetSingleton_CQuestManager()->FindQuestByCodeName(pszCodeName);
    if (!pQuest)
        return 0;
    return *(const DWORD*)(pQuest + 4);
}

// sub_5793B0 (map in eax, ID pushed) is the find of the map with the value, NULL without one.
const char* Quest::CGameServer::GetQuestName(DWORD dwQuestID)
{
    CReferenceData::RefQuestMap& map =
        ((CReferenceData*)GetSingleton_CGameReferenceData())->m_mapQuest;
    CReferenceData::RefQuestMap::iterator it = map.find(dwQuestID);
    const RefQuest* pQuest = it == map.end() ? NULL : it->second;
    if (!pQuest)
        return "NULL";
    return pQuest->NameString.c_str();
}

// eax: the level in the low byte over the quest pointer, 0 without the quest.
int Quest::CGameServer::GetQuestLevelByCodeName(const char* pszCodeName)
{
    const BYTE* pQuest = GetSingleton_CQuestManager()->FindQuestByCodeName(pszCodeName);
    if (!pQuest)
        return 0;
    return (int)(((DWORD)(DWORD_PTR)pQuest & ~0xFFu) | pQuest[0x24]);
}

int Quest::CGameServer::FindText(const char* pszText, const char* pszPart)
{
    return (strstr(pszText, pszPart) != NULL) - 1;
}

int Quest::CGameServer::GetGameHour()
{
    return GetSingleton_CGame()->m_Time.m_byHour;
}

// eax: the day in the low WORD over the game pointer.
int Quest::CGameServer::GetGameDay()
{
    CGame* pGame = GetSingleton_CGame();
    return (int)(((DWORD)(DWORD_PTR)pGame & 0xFFFF0000u) | pGame->m_Time.m_wDay);
}

int Quest::CGameServer::DelItems(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                 int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                 BOOL bCheckOnly)
{
    switch (nMode)
    {
    case 0:
        return DelItemsMode0(pObj, pdwItem, nItemCount, pnCount, 0, pnOut1, pnOut2, bCheckOnly);
    case 1:
        return DelItemsMode1(pObj, pdwItem, nItemCount, pnCount, 1, pnOut1, pnOut2, bCheckOnly);
    case 2:
        return DelItemsMode2(pObj, pdwItem, nItemCount, pnCount, 2, pnOut1, pnOut2, bCheckOnly);
    case 3:
        return DelItemsMode3(pObj, pdwItem, nItemCount, pnCount, 3, pnOut1, pnOut2, bCheckOnly);
    default:
        return 0;
    }
}

int Quest::CGameServer::QuestMgrSub57FFE0(DWORD dwArg1, DWORD dwArg2)
{
    return GetSingleton_CQuestManager()->Sub57FFE0(dwArg1, dwArg2);
}

// RegionID::GetOffset from the first place to the second; the squared length as a float.
BOOL Quest::CGameServer::IsInRange(const GOBJ_PLACE* pPlace1, const GOBJ_PLACE* pPlace2,
                                   DWORD dwDistance)
{
    Vector3 vOffset;
    RegionID::GetOffset(&vOffset, &pPlace2->pos, &pPlace1->pos, &pPlace1->wRegionID,
                     &pPlace2->wRegionID);
    float fLengthSq = vOffset.y * vOffset.y + vOffset.x * vOffset.x +
                      vOffset.z * vOffset.z;
    return (double)dwDistance >= sqrt(fLengthSq);
}

int Quest::CGameServer::QuestMgrSub580130(DWORD dwArg1)
{
    return GetSingleton_CQuestManager()->Sub580130(dwArg1);
}

int Quest::CGameServer::QuestMgrSub580150(DWORD dwArg1, DWORD dwArg2)
{
    return GetSingleton_CQuestManager()->Sub580150(dwArg1, dwArg2);
}

int Quest::CGameServer::QuestMgrSub5801E0(DWORD dwArg1)
{
    return GetSingleton_CQuestManager()->Sub5801E0(dwArg1);
}

// The arguments go to sub_580240 the other way round.
int Quest::CGameServer::QuestMgrSub580240(DWORD dwArg1, DWORD dwArg2)
{
    return GetSingleton_CQuestManager()->Sub580240(dwArg2, dwArg1);
}

int Quest::CGameServer::QuestMgrSub5802D0(DWORD dwArg1)
{
    return GetSingleton_CQuestManager()->Sub5802D0(dwArg1);
}

// The count of every stack first, then stack by stack (the out parameter reuses the stack slot
// of dwJID in the original).
int Quest::CGameServer::RemoveAllItems(DWORD dwJID, DWORD dwItem)
{
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
        return 0;
    int nCount = InquireItem(pPC, dwItem, 2, -1);
    if (nCount <= 0)
        return 1;
    DWORD dwResult = dwJID;
    for (;;)
    {
        int nStack = InquireItem(pPC, dwItem, 1, -1);
        int nSlot = InquireItem(pPC, dwItem, 0, -1);
        if (!DelItem(pPC, nSlot, nStack, &dwResult, 0))
            return 0;
        nCount -= nStack;
        if (nCount <= 0)
            return 1;
    }
}

int Quest::CGameServer::GetPlaceByJID(DWORD dwJID, GOBJ_PLACE* pOut)
{
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
        return 0;
    *pOut = pPC->GetPlace();
    return 1;
}

CGObjPC* Quest::CGameServer::FindPCByJID(DWORD dwJID)
{
    return CGame::FindPCByJID(dwJID);
}

BOOL Quest::CGameServer::CreateInstanceWorld(const DWORD* pdwData)
{
    CGObjPC* pPC = MapFindValue(GetSingleton_CGame()->m_mapPCByJID, pdwData[1]);
    if (!pPC)
    {
        BSAssertFail();
        return 0;
    }
    return GetSingleton_CGameWorldMgr()->CreateInstanceWorld(
               pPC, pdwData, (sGameWorldCreateParam*)(pdwData + 1)) == 1;
}

BYTE Quest::CGameServer::GameWorldMgrSub5F75F0(const WORD* pwKey)
{
    return GetSingleton_CGameWorldMgr()->Sub5F75F0(pwKey);
}

int Quest::CGameServer::LeaveWorld(std::vector<CGObjChar*>* pvecObj, DWORD dwArg2)
{
    std::vector<CGObjChar*>::iterator it = pvecObj->begin();
    for (; it != pvecObj->end(); ++it)
    {
        CGObjChar* pObj = *it;
        if (!pObj)
        {
            BSAssertFail();
            continue;
        }
        if (pObj->IsPC() != 1)
            BSAssertFail();
        GetSingleton_CGameWorldMgr()->LeaveWorld(pObj);
    }
    return (int)(INT_PTR)pvecObj->end()._Myptr;
}

CGObjChar* Quest::CGameServer::CreateNPCByCodeName(const std::string& strCodeName,
                                                   DWORD dwPlace)
{
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(27);
    if (!pTable)
        return NULL;
    const BYTE* pRef = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                           strCodeName);
    if (!pRef)
        return NULL;
    DWORD dwRefObjID = *(const DWORD*)(pRef + 8);
    CDBRecord* pRecord = ((CDBTable*)pTable)->CreateRecord();
    *(DWORD*)((BYTE*)pRecord + 0x20) = dwRefObjID;                  // the RefObjID column
    if (!dwRefObjID)
        BSAssertFail();
    CGObjChar* pObj = CGObjFactory::CreateNPC(dwPlace, pRecord, NULL, NULL, 1);
    if (!pObj)
    {
        ((CDBTable*)pTable)->FreeRecord(pRecord);
        return NULL;
    }
    return pObj;
}

// Quest::CGameServer::SetField_0x3C (0x5800C0, manager in eax, handler in ecx) inlined.
int Quest::CGameServer::SetQuestEventHandler(IQuestEventHandler* pHandler)
{
    Quest::CQuestManager* pMgr = GetSingleton_CQuestManager();
    pMgr->m_pEventHandler = pHandler;
    return (int)(INT_PTR)pMgr;
}

void Quest::CGameServer::LogChar(IGObj* pObj, BYTE byOperation, DWORD dw10, DWORD dw14,
                                 const char* pszDesc)
{
    // BUG(GS-1170): the object of the game ID is used without a NULL check.
    CGObjChar* pChar = CGame::FindObjectByID(pObj->GetGameID());
    if (!pChar->IsPC())
    {
        Log(0x2000000, "To save quest log, target entity is not PC!!");
        return;
    }
    GetSingleton_CLogBuilder()->LogChar(pszDesc, (CGObjPC*)pChar, byOperation, dw10, dw14);
}

int Quest::CGameServer::GetLevelBand(BYTE byB, BYTE byA)
{
    GetSingleton_CFormulae();
    return CFormulae::GetLevelBand(byA, byB);
}

int Quest::CGameServer::GetLevelGrade(BYTE byB, BYTE byA)
{
    GetSingleton_CFormulae();
    return CFormulae::GetLevelGrade(byA, byB);
}

float Quest::CGameServer::GetExpLevelRate(CGObjChar* pReceiver, CGObjChar* pSource)
{
    if (!pReceiver->IsChar() || !pSource->IsChar())
        return 1.0f;
    return GetSingleton_CFormulae()->GetExpLevelRate(pReceiver, pSource);
}

float* Quest::CGameServer::GetExpRatio()
{
    return &g_fExpRatio;
}

sShardInfo* Quest::CGameServer::GetShardInfo()
{
    if (!g_pMainProcess)
        BSAssertFail();
    return &g_pMainProcess->GetShardInfo();
}

// (rand2 << 15 | rand1) % 1000000 / 1000000.0 as a float.
BOOL Quest::CGameServer::CheckPercent(float fPercent)
{
    m_nRand1 = rand();
    m_nRand2 = rand();
    DWORD dwValue = ((DWORD)(m_nRand2 << 15) | (DWORD)m_nRand1) % 1000000;
    float fValue = (float)((double)dwValue / 1000000.0);
    float fAbs = (float)fabs(fValue);
    if (fAbs < 0.000001f)
        return FALSE;
    return fPercent / 100.0 >= fValue;
}

BOOL Quest::CGameServer::IsRefObjCodeName(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName);
    return GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                               strCodeName) != NULL;
}

// eax of sub_418410 is passed on.
int Quest::CGameServer::SendNoticeToShard(const std::string& strText, BYTE byValue)
{
    GetSingleton_CGame();
    return CGame::SendNoticeToShard(strText, byValue);
}

DWORD Quest::CGameServer::GetAIOfCodeName(const std::string& strCodeName, BYTE byArg)
{
    const BYTE* pRef = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                           strCodeName);
    if (pRef)
    {
        const DWORD* pEntry = (const DWORD*)GetSingleton_CGameAI()->FindForRef((const RefObjCommon*)pRef, byArg);
        if (pEntry)
            return *pEntry;
    }
    BSAssertFail();
    return 0;
}

DWORD Quest::CGameServer::GetRandomRow9C0(const std::string* pstrKey)
{
    const BYTE* pRow = (const BYTE*)((CReferenceData*)GetSingleton_CGameReferenceData())
                           ->PickTrapMonster(*pstrKey);
    if (!pRow)
        return 0;
    return *(const DWORD*)(pRow + 8);
}

DWORD Quest::CGameServer::GetRandomRowByKind(int nKey, BYTE byKind)
{
    const BYTE* pRow = (const BYTE*)((CReferenceData*)GetSingleton_CGameReferenceData())
                           ->PickEventItem(nKey, byKind);
    if (!pRow)
        return 0;
    return *(const DWORD*)(pRow + 8);
}

std::string Quest::CGameServer::GetRandomRowNameByKind(int nKey, BYTE byKind)
{
    const BYTE* pRow = (const BYTE*)((CReferenceData*)GetSingleton_CGameReferenceData())
                           ->PickEventItem(nKey, byKind);
    std::string str;
    if (pRow)
        str.assign(*(const std::string*)(pRow + 0x10), 0, std::string::npos);
    return str;
}

// Only one item (another count is asserted, then the first item is used).
int Quest::CGameServer::DelItemsMode0(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    if (nItemCount != 1)
        BSAssertFail();
    // The result of slot 140 goes to the stack slot of pnOut2.
    DWORD dwResult = (DWORD)(DWORD_PTR)pnOut2;
    if (!DelItemsMode0Pass(pObj, *pdwItem, *pnCount, &dwResult, 1))
        return 0;
    if (bCheckOnly)
        return 1;
    if (!DelItemsMode0Pass(pObj, *pdwItem, *pnCount, &dwResult, 0))
        return 0;
    *pnOut1 = *pnCount;
    return 1;
}

int Quest::CGameServer::DelItemsMode1(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    // The result of slot 140 goes to the stack slot of pnOut2.
    DWORD dwResult = (DWORD)(DWORD_PTR)pnOut2;
    for (int i = 0; i < nItemCount; ++i)
    {
        int nHave = InquireItem(pObj, pdwItem[i], 2, -1);
        while (nHave > 0)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 1))
                return 0;
            nHave -= nStack;
        }
    }
    if (bCheckOnly)
        return 1;
    for (int i = 0; i < nItemCount; ++i)
    {
        for (;;)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 0))
                return 0;
            *pnOut1 += nStack;
        }
    }
    return 1;
}

int Quest::CGameServer::DelItemsMode2(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    int nMin = 1000;
    int anRemoved[10];
    memset(anRemoved, 0, sizeof(anRemoved));
    // The result of slot 140 goes to the stack slot of pObj.
    DWORD dwResult = (DWORD)(DWORD_PTR)pObj;
    for (int i = 0; i < nItemCount; ++i)
    {
        int nHave = InquireItem(pObj, pdwItem[i], 2, -1);
        int nRemoved = 0;
        while (nHave > 0)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 1))
                return 0;
            // BUG(GS-1152): more than 10 items write past the array on the stack.
            anRemoved[i] += nStack;
            nRemoved += nStack;
            nHave -= nStack;
        }
        if (nRemoved < nMin)
            nMin = nRemoved;
    }
    if (bCheckOnly)
        return 1;
    for (int i = 0; i < nItemCount; ++i)
    {
        for (;;)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 0))
                return 0;
        }
    }
    if (nMin > 1)
        nMin = 1;
    *pnOut2 = nMin;
    for (int i = 0; i < nItemCount; ++i)
    {
        if (anRemoved[i] > nMin)
            *pnOut1 += anRemoved[i] - nMin;
    }
    return 1;
}

int Quest::CGameServer::DelItemsMode3(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    // The result of slot 140 goes to the stack slot of pnOut1.
    DWORD dwResult = (DWORD)(DWORD_PTR)pnOut1;
    if (!DelItemsMode3Pass(pObj, pdwItem, nItemCount, *pnCount, &dwResult, 1))
        return 0;
    if (!bCheckOnly && !DelItemsMode3Pass(pObj, pdwItem, nItemCount, *pnCount, &dwResult, 0))
        return 0;
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The objects, in the order of their dynamic initializers (0x57C370 the timer pool, 0x57A9B0
// the game server; atexit 0x57C430 / 0x57AA30).

CChunkAllocatorST<Quest::sTimer> Quest::sTimer::s_Pool(NULL, 0, 500, "sTimer");

Quest::CGameServer* g_pQuestGameServer;

Quest::CGameServer  g_QuestGameServer;

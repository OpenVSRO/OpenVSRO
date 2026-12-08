#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefData/GameReferenceData.h"   // GetSingleton_CGameReferenceData
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/SiegeFortress/SiegeFortressCommon.h"    // CSiegeFortressMgr (g_pSiegeFortressMgr)
#include "BSLib/SingletonT.h"

// The global singletons of SR_GameServer and the calls the main process, the application object
// and the jobs of the first part make into classes of later parts. Each block says which part
// owns the declarations; that part replaces them with the real class (keeping the names used
// here or renaming the callers).

class CMsg;

class CTask;

struct SERVER_BODY;

struct SERVER_CORD;

class CGame;

class CGObjPC;

struct LobbyEntry;

class CGObjFactory;

class CMap;

class CGameWorldMgr;

class CSiegeFortressMgr;

class CServerEvent_Middleman;

class COpenMarketMgr;

class CShardDB;

class CCgiCallForMuiltiFarmMgr;

class CGameReferenceData;

namespace Quest { class CQuestManager; }

// ---------------------------------------------------------------------------------------------
// The singleton pointers (set by the constructors of the static objects, cleared by their
// destructors) and the getters of the first part. Every getter asserts when there is no object.

#define g_pGame (CSingletonT<CGame>::ms_pInstance)

#define g_pGObjFactory (CSingletonT<CGObjFactory>::ms_pInstance)

#define g_pMap (CSingletonT<CMap>::ms_pInstance)

#define g_pQuestManager (CSingletonT<Quest::CQuestManager>::ms_pInstance)

#define g_pGameWorldMgr (CSingletonT<CGameWorldMgr>::ms_pInstance)

#define g_pSiegeFortressMgr (CSingletonT<CSiegeFortressMgr>::ms_pInstance)

#define g_pServerEventMiddleman (CSingletonT<CServerEvent_Middleman>::ms_pInstance)

#define g_pCgiCallForMuiltiFarmMgr (CSingletonT<CCgiCallForMuiltiFarmMgr>::ms_pInstance)

// 0xD6AA14, = g_pReferenceData (set with it by CReferenceDataInstance, ServerCommon\RefData\ReferenceData.cpp)
extern CGameReferenceData*          g_pGameReferenceData;       // 0xD6AA14 (0x7158f0, chunk 112)

#define g_pOpenMarketMgr (CSingletonT<COpenMarketMgr>::ms_pInstance)

// The shape of every singleton getter of the game server (one small function per pointer in
// the binary): assert when there is no object, then return the pointer.
#define GAME_SINGLETON_GETTER(TYPE, FUNC, POINTER)  \
    inline TYPE* FUNC()                             \
    {                                               \
        if (!POINTER)                               \
            BSAssertFail();                         \
        return POINTER;                             \
    }

// sub_401D10
inline CGame* GetSingleton_CGame()
{
    if (!g_pGame)
        BSAssertFail();
    return g_pGame;
}

// sub_401D70
inline Quest::CQuestManager* GetSingleton_CQuestManager()
{
    if (!g_pQuestManager)
        BSAssertFail();
    return g_pQuestManager;
}

// sub_4039D0
inline CGameWorldMgr* GetSingleton_CGameWorldMgr()
{
    if (!g_pGameWorldMgr)
        BSAssertFail();
    return g_pGameWorldMgr;
}

// sub_4039F0
inline CMap* GetSingleton_CMap()
{
    if (!g_pMap)
        BSAssertFail();
    return g_pMap;
}

// sub_403B50
inline CSiegeFortressMgr* GetSingleton_CSiegeFortressMgr()
{
    if (!g_pSiegeFortressMgr)
        BSAssertFail();
    return g_pSiegeFortressMgr;
}

// sub_403B70
inline CServerEvent_Middleman* GetSingleton_CServerEventMiddleman()
{
    if (!g_pServerEventMiddleman)
        BSAssertFail();
    return g_pServerEventMiddleman;
}

// GetSingleton_CGameReferenceData (sub_404CA0): ServerCommon\RefData\GameReferenceData.h.

// sub_401D50 is GetSingleton_CShardDB of ServerCommon/ShardDB.h (the same code as
// SR_ShardManager's 0x401c10); g_pShardDB is the database object 0x730120 (GS125).

// ---------------------------------------------------------------------------------------------
// CGame (GS3 / GS4, Game.h: CGame::Initialize, CGame::Update, CGame::OnUnhandledMsg,
// CGame::OnGameServerUp / Down are inline calls of the class there)

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS41 (CMainProcess::SendToShardManager: GS7)

// ---------------------------------------------------------------------------------------------
// Defined by GS34 / GS36 (CGObjPC). The virtual slots of the calls are in the comments; the
// owner turns them into the class's virtuals.

// slot 5 (+0x14): GOBJ_POSITION (GObj.h).
// The entry point of a game world (slot 50 of CGameWorld): region and position, packed.
#pragma pack(push, 2)
struct GOBJ_ENTRY_POINT
{
    WORD    wRegionID;      // +0
    Vector3 vPos;           // +2
};
#pragma pack(pop)

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (CGObjChar, the base of the players, monsters and NPCs): the calls of
// AJStateChanger. Slots in the comments.

class CGObjChar;

// GObjChar_SetMotionState: CGObjChar::SetMotionState (slot 343, 0x4A9D00; LINKGAP pass 3).

// The state block of a player (+0x30): BYTE +4 (1: dead), +6, +7, DWORD +8.
// GObjChar_GetStateBlock: CGObj::m_pLifeState (+0x30; asm 0x406029 / 0x406141; LINKGAP pass 3).

// +0x84 WORD region, +0x88 position: the place the character was created at.
// GObjChar_GetHomeRegion: the region of the place, CGObj::m_WorldContext.m_wRegionID (+0x84; asm 0x406215; LINKGAP pass 3).

// GObjChar_GetHomePos: the position of the place, &CGObj::m_WorldContext.m_vPos (+0x88; asm 0x40621C; LINKGAP pass 3).

// ---------------------------------------------------------------------------------------------
// Provided by GS76 / GS85 / GS96 / GS46 / GS17

// The game world manager (sub_5F6DF0 RequestGameWorlds, sub_5F6B80 FindWorld, sub_5F88F0
// IsSiegeWorld, sub_5F8920 OnLoginInSiegeWorld, sub_5F85A0 CanReturnTo): CGameWorldMgr,
// GameWorldMgr.h.
class CGameWorld;

namespace ServerFramework { class CServerChildWindowBase; }

// sub_565220: CDisplayWindow (0x9D8 bytes, the game server's view of the server window).
// DisplayWindow_New: new CDisplayWindow (CDisplayWindow::ctor), as the frame window's view.
ServerFramework::CServerChildWindowBase* DisplayWindow_New();

// sub_6A1060 (the base URL of the billing pages) is CCgiCallForMuiltiFarmMgr::SetBaseURL
// (ServerCommon\CgiCallForMuiltiFarmMgr.h, C111).

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (the reference data object g_pGameReferenceData)

// The map at +4 of the object: region ID -> region data (looked up with MapFindValue, the
// instance sub_404CC0).
struct RefRegionData;

typedef std::map<DWORD, RefRegionData*> RefRegionDataMap;

// Rewrite helper (Game.cpp, LINKGAP pass 3): CReferenceData::m_mapRegion (+4), seen with the
// record pointers as RefRegionData* (the quest scripts call it too).
RefRegionDataMap& GameReferenceData_GetRegionMap(CGameReferenceData* pRef);

// ---------------------------------------------------------------------------------------------
// Provided by GS125 (the database object g_pShardDB)

// GameDB_Disconnect: CShardDB::Disconnect (sub_731540 is CShardDB::Connect, built with
// SR_GAMESERVER; sub_731630 is CShardDB::RegisterRefTables and sub_7389F0 CShardDB::
// RegisterInstanceTables, ShardDB.cpp; LINKGAP pass 3).

// ---------------------------------------------------------------------------------------------
// The game server's copy of Util_StrCmpNoCase (0x41C0B0 as SR_ShardManager's, ShardData.cpp;
// the second string in esi): 0 when the strings are equal ignoring case.
int Util_StrCmpNoCase(const char* psz1, const char* psz2);



#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <string>

#include "SR_GameServer/GameServerExtern.h"
#include "BSLib/SingletonT.h"

// The calls the fourth part of the game (the cords, the world entry and exit, the shard
// manager's notices and the instance gates: GameCord.cpp, GameWorld.cpp, GameMsg4.cpp,
// GameInstance.cpp, GameGM.cpp) makes into classes of later parts. Each block names the owner,
// which replaces the declarations with its class. Virtual slots are in the comments.

class CMsg;

class CGObj;

class CGObjPC;

class CGObjChar;

class CGItem;

class CLobby;

class CGameWorld;

class CGameWorldMgr;

class CGuildManager;

class CGameReferenceData;

class CShardDB;

class CSiegeFortressMgr;

class CGObjFactory;

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 / GS41 (CGObj, CGObjChar, CGObjPC)

// slot 320 (+0x500): appends the save queries of the player to the list (-1, 0).
// GObjPC_CollectSaveQueries: CGObjPC::BackupDB (slot 320, 0x4E63F0; asm 0x417E46: list, -1, 0; LINKGAP pass 3).

// slot 181 (+0x2D4): the event handlers of the object (CEventHandlers, GObj.h); sub_63D190
// fires the event (0, 1, argument).
class CEventArg;

inline CEventHandlers* CGObj::GetEventHandler()
{
    return GObj_Cast(this)->GetEventHandlers();
}

inline void GObjEventHandler_Fire(CEventHandlers* pHandlers, int nKind, int nEvent,
                                  CEventArg* pArg)
{
    pHandlers->Fire(nKind, nEvent, pArg);
}

// slot 335 (+0x53C): 1 for a player of the +0x22A8 map; then CGCharSkillBlock::AddHarmonySkills
// (sub_59AC40) on its block +0xA30.
// GObjPC_IsGM: CGObjPC::IsGM (slot 335).

// The place of an object (+0x7C = m_WorldContext +0x08, GameWorldContext::m_Place): GOBJ_PLACE
// (GObj.h).
inline GOBJ_PLACE& CGObj::GetPlace()
{
    return static_cast<GOBJ_PLACE&>(m_WorldContext.m_Place);
}

// slot 391 (+0x61C): ActivatePC; FALSE on failure.
// GObjPC_Activate: CGObjPC::OnTownGuardCreated (slot 391, 0x4DF9E0, the ActivatePC of the log; LINKGAP pass 3).

// The item data of an object (+0x34, then +0x18) and its float +0x84.
inline const BYTE* CGObj::Field34_18()
{
    return *(const BYTE**)((BYTE*)m_pRecord + 0x18);
}

// GObjChar_UseTeleport: CGObjChar::UseTeleport (slot 309; CGObjPC 0x4EF480; LINKGAP pass 3).

// ---------------------------------------------------------------------------------------------
// Provided by GS85 / GS76 / GS20 and the instance part (0xD6A9A8)

// sub_6351F0 (manager in eax): a server cord closed.
// CSiegeFortressMgr::OnServerClosed (SiegeFortress.h).
// sub_62EDF0: CSiegeFortressMgr::HasActiveStruct (SiegeFortress.h).
// The public instance world manager (0xD6A9A8, getter sub_41D070; PublicInstance.h). Its
// sub_411CC0 (CPublicInstanceWorldMgr::Clear) clears the instances when the shard manager is
// gone.
class CPublicInstanceWorldMgr;

#define g_pPublicInstanceWorldMgr (CSingletonT<CPublicInstanceWorldMgr>::ms_pInstance)

GAME_SINGLETON_GETTER(CPublicInstanceWorldMgr, GetSingleton_CPublicInstanceWorldMgr,
                      g_pPublicInstanceWorldMgr)                                        // 0x41D070

// sub_5BF150: CPartyManager::RejoinParty (Party.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (the reference data) / GS125 (the database)

// sub_425CD0 (map +0xD0 in eax; GameRefData.cpp): the reference entry of the ID, NULL without one.
const BYTE* GameReferenceData_Find0D0(CGameReferenceData* pRef, DWORD dwID);

// sub_431590 (region in eax; GameRefData.cpp): of the entries of the map +0xB8 whose region
// (pointer +20, not 0) is a field region and whose reference object (+30) is a structure
// (TypeID 1-4), the one nearest to the region in region steps (the first of equal ones); NULL
// when there is none.
const BYTE* GameReferenceData_FindNearestStruct(const WORD* pRegion);

// sub_51D260 (__stdcall; sub_51A5B0, CGameWorld_Siege::vf36, sub_601400, sub_601C90;
// GameRefData.cpp): a random one of the entries of the map +0xB8 whose reference object is a
// structure of the fortress kind: mode 1 TypeID 1-4-1-1 with the WORD +0x48 equal to wValue
// (for wValue 1 also the fortress ID of the object's code name equal to dwFortressID), mode 2
// TypeID 1-4-1-2 with the WORD +0x48 equal to wValue. NULL without one; another mode asserts.
const BYTE* GameReferenceData_PickFortressStruct(CGameReferenceData* pRef, WORD wValue,
                                                 BYTE byMode, DWORD dwFortressID);

// sub_51D0B0 (reference data in eax, name pushed; GameRefData.cpp): the entry of the name in the
// map +0xA98 of the configuration values (name -> record: value +0x40, type +0x5C), NULL
// without one.
const BYTE* GameReferenceData_FindConfig(CGameReferenceData* pRef, const std::string& strName);

// sub_51CF70 (__stdcall name by value, out; GameRefData.cpp): the INT32 value of the
// configuration entry of the name into *pnValue; a missing entry asserts twice, another type
// once; FALSE then.
BOOL GameReferenceData_GetConfigIntStr(std::string strName, int* pnValue);

// sub_51CEC0 (name in edx, out pushed; sub_51A960, sub_60C6C0, sub_60E450, sub_60E690,
// sub_60E890): the same for a C string.
BOOL GameReferenceData_GetConfigInt(const char* pszName, int* pnValue);

// sub_9724C0 (connection, 0, query, 0, 0): runs the query; bit 1 up: an error.
// DBConn_ExecDirect: CDatabase::ExecDirectWithReturnValue (sub_9724C0 = SR_ShardManager 0x6B28D0; asm 0x417F37: session, 0, query, 0, 0; LINKGAP pass 3).

// ShardDB_GetQueryConn: CShardDB::m_pSession (+8; LINKGAP pass 3).

// sub_7312F0 (name in ecx, database pushed, a result string in edx): the game server's copy of
// CShardDB::CheckSqlInjection (ServerCommon/ShardDB.h).

// ---------------------------------------------------------------------------------------------
// The handlers of the shard manager's packets (GameMsg4.cpp)

// The CCmdSrcNet of a player (+0x188).
class CCmdSrcNet;

// sub_411560 (slot 374 then sub_411440): 1 when the character holds an entry of the kind for
// the reference ID; sub_4115A0: that entry (vf4 +0x10: its time, vf5 +0x14: its instance).
int GObjChar_HasEntry(CGObjPC* pPC, int nKind, DWORD dwRefID);

// The entry is the timed job: vf4 / vf5 are CTimedJob::GetTimeToKeep / GetData1 (LINKGAP pass).
class CTimedJob;

CTimedJob* GObjChar_FindEntry12(CGObjPC* pPC, DWORD dwRefID);

// sub_425E10 (world ID, reference data): the reference ID of the game world (0 without one);
// sub_425E30: the reference entry of the game world (its DWORD +8 is the ID). GameRefData.cpp.
DWORD GameReferenceData_GetWorldRefID(WORD wWorldID, CGameReferenceData* pRef);

const BYTE* GameReferenceData_FindWorld(CGameReferenceData* pRef, WORD wWorldID);

// j_STL_vector_Xran_128 (world, instance ID): the layer (m_dwInstanceID +0x70), NULL when there
// is none: CGameWorld::GetLayer. The world's +4 holds its reference (WORD +0x24: the level
// limit, BYTE +0x20): CGameWorld::GetRef (GameWorld.h).
// sub_5F9950 (world manager asserted by the caller): the error code of an entry result.
// CGameWorldMgr::ToErrorCode: GameWorldMgr.h.
// slot 25 (+0x64) of a game world: the packet to the players of an instance
// (CGameWorld::SendToInstance, GameWorld.h).
// sub_5F6BF0 (code name, world manager; GameWorldMgr.cpp): the game world template of the code
// name; its +4 is
// the reference (WORD +0 the world ID), its +8 the regions.
// CGameWorldMgr::FindByCodeName: GameWorldMgr.h.
// sub_631FE0 (ID in eax, BYTE in bl, manager pushed) / sub_631FB0 (ID in eax, manager and name
// pushed): the 0x3542 notices of the siege.
// CSiegeFortressMgr::SetIntroductionPermission (SiegeFortress.h).
// CSiegeFortressMgr::SetIntroduction (SiegeFortress.h).
// The association reputation values (CAssociationReputationMgr::GetReputation / SetReputation,
// AssociationReputationMgr.h).
struct ASSOCIATION_REPUTATION
{
    BYTE    ab[9];          // +00
    BYTE    ab09[3];        // +09
    DWORD   dw0C;           // +0C
    DWORD   dw10;           // +10
};

C_ASSERT(sizeof(ASSOCIATION_REPUTATION) == 0x14);

// The temple association users of the reputation manager by job (CAssociationReputationMgr +0x2C /
// +0x38 / +0x44, AssociationReputationMgr.h).
typedef std::list<CGObjPC*> GuildWarTempleUserList;

// The suspected users (0xD6A964, CUserMsgDumpMgr, UserMsgDumpMgr.h): sub_5273C0 registers,
// sub_527420 unregisters the JID.
class CUserMsgDumpMgr;

typedef CUserMsgDumpMgr CSuspectUserManager;

// The singleton pointer of CUserMsgDumpMgr: its constructor (0x527280) sets it before the maps
// are constructed, its destructor (0x527340) clears it.
#define g_pSuspectUserManager (CSingletonT<CSuspectUserManager>::ms_pInstance)    // 0xD6A964

GAME_SINGLETON_GETTER(CSuspectUserManager, GetSingleton_CSuspectUserManager,
                      g_pSuspectUserManager)                                            // 0x41D0D0

void SuspectUserManager_Register(CSuspectUserManager* pMgr, DWORD dwJID);

void SuspectUserManager_Unregister(CSuspectUserManager* pMgr, DWORD dwJID);

// sub_676AA0 (the jump target of sub_41B320, the 0x34FE packet) is
// CGame_ScheduleExecutor::OnMsg34FE (GameSJ_TempleOfSelkisAndNeithGate.h, chunk 111).


// The value of the exp event: g_fExpRatio / g_fExpRatio2 (0xC82518 / 0xC8251C), GameConfig.h.

// ---------------------------------------------------------------------------------------------
// The instance handlers (GameInstance.cpp)

// Rewrite helper (Game.cpp): CWorldMap::FindRegion (sub_411660) of the world map in pRegions,
// seen as bytes by the callers that read the region's +0xC; NULL when there is none.
const BYTE* GameWorld_FindRegion(void* pRegions, WORD wRegionID);

// 0xCC387C: the region manager of the navigation data (NavMesh_new/RegionManagerBody.h).
struct IRegionManager;

extern IRegionManager* g_pRegionManager;

// sub_5F6EB0 (place in eax; world manager, world / instance, owner, reference object, argument
// 6, AI, angle, radius, flags, argument 11, result pointer, float, bNotify; GameWorldMgr.cpp):
// spawns the object at a random place within fRadius (fitted to the map); without an owner and
// argument 6 both places must get a cell. A refused move keeps the given place only with flags
// & 0x0F or a COS of TypeID 1-2-3-3 / 4; a collision with a result pointer sets it to 1. The
// world (slot 6) creates the object; a unique monster with bNotify 1 is announced to the shard
// manager (0x7808: 0x300C, 0x0C05, the reference ID, region, position). Two monsters are
// traced in the log. The new object, NULL on failure.
// CGameWorldMgr::SpawnMonster: GameWorldMgr.h.

// ---------------------------------------------------------------------------------------------
// The GM commands (GameGM.cpp)

// sub_411600 is CGuildManager::FindGuild and sub_5C35E0 CGuild::Recall (Guild.h); sub_5D0E60
// (guild in eax, string in ecx): its name.
class CGuild;

// Guild_GetName: CGuildCommon::GetName (sub_5D0E60 = the string assign of SR_ShardManager's Guild_GetName 0x4409A0; LINKGAP pass 3).

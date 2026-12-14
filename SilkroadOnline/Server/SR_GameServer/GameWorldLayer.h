#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "ServerCommon/GameWorldCommon.h"       // sGameWorldCreateParam
#include "SR_GameServer/AIHive.h"               // AI::AI_HIVE_SLOT
#include "SR_GameServer/GObj.h"                 // GObjUserMap, CEventHandlers
#include "SR_GameServer/GameTriggerCommon.h"    // GameTriggerEventMap, GameTriggerVariableMap
#include "SR_GameServer/TriggeredActor.h"       // CTriggeredActorMgr

class CGObjChar;
class CGObjPC;
struct RefTeleportLinkedEvent;

class CGameTrigger;

class CGameTriggerVariable;

class CGameEventArg;

// ---------------------------------------------------------------------------------------------
// CGameWorldLayer (0xF4 bytes; ctor sub_5F26C0, dtor sub_5F2820, pooled: s_Pool)

class CGameWorldLayer
{
public:
    // sub_5F26C0 (__thiscall)
    CGameWorldLayer();
    // sub_5F2820 (vector deleting CGameWorldLayer slot 0 0x5F45A0)
    virtual ~CGameWorldLayer();                                                     // 0
    // CGameWorldLayer::vf01 (0x5F2680): an object in use is cleared (slot 5) and goes back to
    // the pool; a second release is logged ("CGameWorldLayer") and asserted.
    virtual void Release();                                                         // 1
    // CGameWorldLayer::vf02 (0x5F2E70) / vf03 (0x5F3000): the named value of the layer data
    // (map +0x28; CGObj slots 150 / 151). A NULL name is asserted (then crashes in strlen).
    // GetData adds a 0 entry for an unknown name and returns the value's address.
    virtual __int64* GetData(const char* pszName);                                  // 2
    virtual void SetData(const char* pszName, const __int64* pValue);               // 3
    // CGameWorldLayer::vf04 (0x5F28F0): world ID, instance ID, layer ID, the DWORD +0x14 and the
    // create parameters; the hive slots of the AI (CGameAI::CreateInstanceHiveSlots).
    virtual int Init(DWORD dwWorldID, DWORD dwInstanceID, WORD wLayerID, const DWORD* pdw14,
                     const sGameWorldCreateParam* pParam);                          // 4
    // CGameWorldLayer::vf05 (0x5F2DD0): the reset of the pool.
    virtual void ResetForPool();                                                    // 5
    // CGameWorldLayer::vf06 (0x5F2BA0): the update of the layer: event 19 (kinds 0 and 2) with
    // its first object and the triggered actors (CTriggeredActorMgr::Update).
    virtual BYTE Slot06();                                                          // 6

    // sub_5F3310 (layer in ecx, zone pushed): the event zone object of the _RefEventZone row
    // ("STORE_EVENTZONE_DEFAULT", TypeID 4-2) is created in this layer at the zone's place (the
    // row's +0xDC); NULL on failure.
    CGObjChar* CreateEventZoneObject(const RefTeleportLinkedEvent* pZone);
    // sub_5F2A40 (__stdcall layer; the shard manager's 0xBC10 / 0x3C15): one event zone object
    // per zone of every region of the layer's world (each asserted).
    void CreateEventZoneObjects();
    // sub_5F3220: look up the name in the layer or in the specified trigger.
    CGameTriggerVariable* FindTriggerVariable(const std::string* pName,
                                              const std::string* pScope, DWORD dwTriggerID);
    // sub_5F32F0 (trigger ID in eax, layer pushed; chunk 75): the trigger of the ID in
    // m_mapTrigger, NULL without one.
    CGameTrigger* FindTrigger(DWORD dwTriggerID);
    // sub_5F34D0 (name in eax, layer in ecx; chunk 75): CGameTrigger::FindByCodeName on
    // m_mapTrigger.
    CGameTrigger* FindTriggerByCodeName(const std::string* pName);
    // sub_5F3210 (layer in edx, type in ebx, argument in esi; CGameWorldMgr::FireTriggerEvent):
    // CGameTrigger::FireEvents on m_mapTriggerEvent.
    void FireTriggerEvents(const DWORD* pdwType, CGameEventArg* pArg);
    // sub_5F30D0 (player in eax, layer pushed; CDataDrivenGameWorld::GetEntryKind): the
    // DungeonKeyID of the instance record the player entered last equals m_dwInstanceID. 0
    // (the NULL record) without one.
    BOOL IsLastEnteredInstance(CGObjPC* pPC);
    // sub_5F3100 (layer in eax; CDataDrivenGameWorld::Update, chunk 107): the players of the layer
    // without a party leave the world (their last instance record cleared and backed up first).
    void RemovePCsWithoutParty();
    // The guild / alliance members of the layer get level row exp x nMultiplier (rewrite helper).
    void GiveExpToMembers(BOOL bAlliance, DWORD dwID, __int64 nMultiplier);

    WORD GetLayerID() const { return m_wLayerID; }
    GObjUserMap* GetUsers() { return &m_mapUser; }
    CEventHandlers* GetEventHandlers() { return &m_EventHandlers; }
    std::vector<AI::AI_HIVE_SLOT>* GetHiveSlots() { return &m_vecHiveSlot; }

public:
    // +0x00 vftable 0xB000EC
    BYTE                            m_bInUse;           // +04 (pool)
    GObjUserMap                     m_mapUser;          // +08 the objects of the layer
    DWORD                           m_dw14;             // +14
    std::vector<AI::AI_HIVE_SLOT>   m_vecHiveSlot;      // +18 the spawn slots of the hives
    std::map<std::string, __int64>  m_mapData;          // +28 the layer data (sub_5F36F0)
    CEventHandlers                  m_EventHandlers;    // +34
    DWORD                           m_dwWorldID;        // +68
    DWORD                           m_dw6C;             // +6C
    DWORD                           m_dwInstanceID;     // +70
    WORD                            m_wLayerID;         // +74
    sGameWorldCreateParam           m_Param;            // +78
    CTriggeredActorMgr              m_ActorMgr;         // +A4 (ctor sub_63ED10, dtor sub_63EE20)
    GameTriggerEventMap             m_mapTriggerEvent;  // +D0 the events of the triggers by type
    std::map<DWORD, CGameTrigger*>  m_mapTrigger;       // +DC the triggers by ID (sub_5F2530,
                                                        //     sub_67EBD0; chunk 96)
    GameTriggerVariableMap          m_mapTriggerVariable;// +E8 the trigger variables ("Layer")

    // CQue_CGameWorldLayer (the pool; defined with the chunk of the layer's constructor).
    static CChunkAllocatorST<CGameWorldLayer> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_mapUser) == (sizeof(void*) == 8 ? 16 : 0x08));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_vecHiveSlot) == (sizeof(void*) == 8 ? 40 : 0x18));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_EventHandlers) == (sizeof(void*) == 8 ? 80 : 0x34));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_dwWorldID) == (sizeof(void*) == 8 ? 152 : 0x68));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_wLayerID) == (sizeof(void*) == 8 ? 164 : 0x74));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_Param) == (sizeof(void*) == 8 ? 168 : 0x78));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_ActorMgr) == (sizeof(void*) == 8 ? 224 : 0xA4));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_mapTriggerEvent) == (sizeof(void*) == 8 ? 296 : 0xD0));

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_mapTriggerVariable) == (sizeof(void*) == 8 ? 328 : 0xE8));

C_ASSERT(sizeof(CGameWorldLayer) == (sizeof(void*) == 8 ? 344 : 0xF4));

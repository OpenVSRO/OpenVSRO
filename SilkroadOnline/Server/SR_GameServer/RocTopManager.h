#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <string>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/RocWorldKey.h"

// RocTop.h: leaf functions of the Roc top world (CGameWorld_RocTop, ROCTOP_WORLD_EVENT_HANDLERS,
// CGameSJ_Roc) and of its manager (the static object 0xD159D0, g_pRocTopManager 0xD6A9F8, set
// by sub_649DA0 of chunk 81; the class name is ours).

class CGObj;

class CGObjChar;

struct GOBJ_PLACE;              // GObj.h

class CManager_D6A9F8
{
public:
    // sub_649DA0 (the dynamic initializer of the static object 0xD159D0): asserts that
    // g_pRocTopManager was NULL and sets it; the world key { 1, 1 }, the list empty (sub_649CE0),
    // then m_dw00 1. +08 and +18 are not initialised (zero as a static object). The atexit
    // destructor (sub_649E30, the list via sub_649D40) is the compiler's.
    CManager_D6A9F8();

    // sub_649E90 (__stdcall manager, layer; CGameSJ_Roc::vf05): the Roc top world INS_ROC_TOP
    // (the reference; logged "Can't open RocTop instance!! reference data is not exists!!" and
    // asserted without one) opens with the layer (OpenWorld); then the notice
    // UIIT_MSG_QUEST_ROC_APPEAR to the shard manager (RocTop_SendNotice).
    void Open(WORD wLayer);                                                 // 0x649E90
    // sub_64A110 (layer in eax, world in ecx, manager in esi): OpenGate; on success the logs
    // "RocTop gate is now opened!!" / "RocWorld opened!", m_dw00 0 and m_n18 8, 1. Else
    // OpenGate's 0.
    BOOL OpenWorld(DWORD dwWorldID, WORD wLayer);                           // 0x64A110
    // sub_64A150 (__stdcall world, layer): the public instance of the world / layer (asserted
    // without one; BindWorldLayer asserted to return the same) gets the gate: the teleport of the
    // structure STORE_RC_TAHOMET_GATE whose link targets GATE_RC_ROC_GATE (case-insensitive;
    // asserted without one) gives the region and position (Get48) of a point of kind 2 in the
    // world / layer; the structure takes the custom teleport (AttachTeleportByCodeNameRef in
    // world 1) and the instance's world object slot 47 gets the key. 1; 0 without the
    // structure, its teleport or the link, or when no structure took the teleport. A world ID
    // of 0xFFFF (low WORD) or above (the DWORD) is asserted.
    static BOOL OpenGate(DWORD dwWorldID, WORD wLayer);                     // 0x64A150
    // sub_649FD0 (__stdcall manager, layer; CGameSJ_Roc::vf07, chunk 110): the Roc top world
    // INS_ROC_TOP (the reference; logged "Can't open RocTop instance!! reference data is not
    // exists!!" and asserted without one) closes with the layer (CloseWorld, the world closed
    // too); then the notice UIIT_MSG_QUEST_ROC_DISAPPEAR to the shard manager.
    void Close(WORD wLayer);                                                // 0x649FD0
    // sub_64A700 (flag in eax, layer in cx, manager in esi, world pushed): CloseGate; when it
    // worked and m_dw00 is not 1 the log "RocTop gate is now closed!!", m_dw00 1 and 1. Else 0.
    BOOL CloseWorld(DWORD dwWorldID, WORD wLayer, int bCloseWorld);         // 0x64A700
    // sub_64A740 (__fastcall world, edx unused; layer and flag pushed): nothing (0) without the
    // public instance of the world / layer. With bCloseWorld 1 the layer is closed in the game
    // world manager (Sub5F75F0) and unbound from the instance ("RocWorld Closed!"). Then the
    // gate teleport of STORE_RC_TAHOMET_GATE in world 1 is detached: its result. A world ID of
    // 0xFFFF or above is asserted.
    static BOOL CloseGate(DWORD dwWorldID, WORD wLayer, int bCloseWorld);   // 0x64A740

    // sub_64A990 (out in eax, manager in ecx; CGameWorld_RocTop::vf16 and the OnUpdate /
    // OnTimer_Second_WorldClosed handlers): a copy of the world key +4. Returns pOut.
    ROC_WORLD_KEY* GetWorldKey(ROC_WORLD_KEY* pOut);
    // sub_64ABA0 (manager in ecx; the OnUpdate / OnSealStoneSpawnMonsterDead handlers): the
    // counter +0x18 is 0 or less (signed).
    BOOL IsCounter18Empty();
    // sub_64ABB0 (manager in eax; OnSealStoneSpawnMonsterDead): the counter +0x18 loses one.
    // eax: this.
    CManager_D6A9F8* DecrementCounter18();                                  // 0x64ABB0
    // CGameWorld_RocTop::SetField_0x1 (0x64A980; CGameWorld_RocTop::CheckWorldLayer): the world
    // key (WORD world, WORD layer) of the open Roc top world. Returns it.
    DWORD SetWorldKey(DWORD dwKey);
    // The Roc world helpers of the event handlers (no manager object; RocTop.obj by address).
    // sub_64A9A0 (world key in edi; the code name and the place by value; the OnUpdate /
    // OnTimer handlers of the Roc worlds): a monster of the code name at the place in the world
    // / layer of the key (SpawnMonster: no owner, angle and radius 0, the flags the low four bits
    // of the reference's byte +0x89, bNotify 1). NULL without the world, the layer, the
    // reference or its AI; else SpawnMonster's result.
    static CGObj* SpawnMonster(const ROC_WORLD_KEY* pKey, std::string strCodeName,
                               GOBJ_PLACE place);                   // 0x64A9A0
    // sub_64ABC0 (__stdcall; the OnDead / OnRocDead handlers): a structure NPC of the code name
    // (a new record of instance table 27 with its RefObjID, raw; the ID asserted) for the world
    // / layer (CGObjFactory::CreateNPC). NULL without the table, the reference or when the NPC
    // cannot be created (the record goes back to the table).
    static CGObjChar* CreateStruct(const std::string* pCodeName, DWORD dwWorldLayer); // 0x64ABC0
    // sub_64AD00 (__stdcall world key, kind, value, text; the OnUpdate / OnTimer_Second /
    // OnSealStoneSpawnMonsterDead handlers): every object of the layer gets 0x300C: kind 0
    // {0x0C14, byValue}, 1 {0x0C15, byValue}, 2 {0x0C16, the text}; kind 3 releases the message
    // and calls slot 196 (EnterScriptMode) with the text and byValue; another kind releases it
    // and asserts. Nothing without the world or the layer.
    static void SendToLayer(DWORD dwWorldLayer, BYTE byKind, BYTE byValue,
                            const std::string* pText);              // 0x64AD00
    // sub_64AEE0 (__stdcall world key; ROCTOP OnUpdate): every user of the layer of the key that
    // is in that world / layer (slot 5) goes (slot 222, mode 2) to world / layer 1 / 1 at the
    // point of the gate teleport of STORE_RC_TAHOMET_GATE (its code name GATE_RC_MOUNTAIN_GATE
    // by CompareStringA, asserted otherwise). Nothing without the structure, its teleport
    // (asserted after the name check), the world or the layer.
    static void ExpelUsersToMountainGate(const ROC_WORLD_KEY* pKey);   // 0x64AEE0

public:
    DWORD           m_dw00;         // +00 1 after sub_649DA0, 0 once the world opened
    ROC_WORLD_KEY   m_WorldKey;     // +04 { 1, 1 } after sub_649DA0
    DWORD           m_dw08;         // +08 the first member of the object sub_649CE0 builds
    std::list<DWORD> m_list0C;      // +0C (its element type comes with the chunk of its users)
    int             m_n18;          // +18 8 once the world opened
};

// 0xD6A9F8, set by the constructor of the static object g_RocTopManager (0xD159D0).
extern CManager_D6A9F8* g_pRocTopManager;

extern CManager_D6A9F8 g_RocTopManager;

// sub_5FCFC0 (__cdecl; GameWorld_Siege.obj by the address; the Roc top handlers): the manager,
// asserted (and returned NULL) without one.
inline CManager_D6A9F8* GetSingleton_CRocTopManager()
{
    if (!g_pRocTopManager)
        BSAssertFail();
    return g_pRocTopManager;
}

// sub_64AC80 (text in edi; CGameWorld_RocTop::vf16, the OnUpdate handler, sub_649E90,
// sub_649FD0): 0x7808 to the shard manager carrying 0x300C, WORD 0x0C16 and the text (the notices
// UIIT_MSG_QUEST_ROC_APPEAR / _DISAPPEAR). Returns the ReleaseMsg result, 0 without a packet.
LONG RocTop_SendNotice(const std::string& strText);

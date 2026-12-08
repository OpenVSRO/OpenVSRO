#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/Object/GObj.h"                    // GOBJ_PLACE

class CGObjChar;
struct RefNestRow;
struct RefTacticsRow;

// AINest.h: AI::CNest, one _RefNest row of a hive in a game world: the place, the reference
// tactics and the monster it spawns. AINest.cpp (0x560380 .. 0x561020).

namespace AI
{

class CAIHive;
struct AI_NEST_SLOT;

// ---------------------------------------------------------------------------------------------
// AI::CNest (vftable 0xAF9C3C, 0x34 bytes)

class CNest
{
public:
    // sub_560450 (in eax): no hive, no rows, the place 0; +28 .. +30 are left as they are.
    CNest();
    // sub_5604A0 (deleting AI::CNest::scalar_deleting_dtor 0x560480)
    virtual ~CNest() {}                                                         // 0
    // vf01 (0x5604B0): the hive, the row and the index of the nest; the rows of the tactics
    // and of its monster, the place of the row (valid on the navigation data). 0 when a row is
    // missing or the place is not valid, else 1.
    virtual BYTE Init(CAIHive* pHive, const RefNestRow* pRef, DWORD dwIndex);  // 1
    // ReturnConst_1 (0x455EB0, slots 2 and 3)
    virtual BOOL Slot02()                                                       // 2
    {
        return TRUE;
    }
    virtual BOOL Slot03()                                                       // 3
    {
        return TRUE;
    }
    // vf04 (0x560D00): a monster of the nest left it (its tactics ID): the spawn slot of the
    // owner's instance counts one less. 0 when the owner has no instance (asserted), else 1.
    virtual BYTE OnLeave(CGObjChar* pOwner, DWORD dwTacticsID);                 // 4

    // sub_560570 (in esi): the reference tactics of the row and its monster. FALSE (logged)
    // for a missing tactics or one without a monster, FALSE (asserted) for a missing monster.
    BOOL LoadRefs();
    // sub_5606C0 (world ID in bx, nest in edi; CAIHive::Start): an NPC nest spawns its NPC in
    // the first instance of the world at once; 0xFF for other monsters. FALSE when the spawn
    // failed; TRUE (asserted) without the world.
    BYTE Start(WORD wWorldID);
    // sub_5607B0 (__stdcall nest, world ID, instance ID, slot): spawns a monster of the nest
    // (a champion / giant / unique of the hive's spawn table by chance). The game ID of the
    // monster, 0 when it failed.
    DWORD Spawn(WORD wWorldID, WORD wInstanceID, AI_NEST_SLOT* pSlot);
    // sub_560E40 (nest in eax, slot in ebx): a new random delay of the slot (DelayTimeMin ..
    // DelayTimeMax); the delay.
    DWORD BindSlot(AI_NEST_SLOT* pSlot);
    // sub_560E50 (slot in eax; nest pushed): the slot restarts now with a new delay.
    DWORD RestartSlot(AI_NEST_SLOT* pSlot);
    // sub_560E70 (nest in eax, slot in ecx; rate pushed): the slot's rate and a new delay.
    DWORD SetSlotRate(AI_NEST_SLOT* pSlot, float fRate);
    // sub_560E90 (nest in eax; world layer, slot pushed): the players at the nest's place in
    // the layer; 0 without a slot or a region (logged once).
    int GetPCCount(const DWORD* pdwWorldLayer, const AI_NEST_SLOT* pSlot);

public:
    CAIHive*                m_pHive;            // +04
    const RefNestRow*       m_pRef;             // +08
    RefTacticsRow*          m_pTacticsRef;      // +0C the reference tactics of the row
    GOBJ_PLACE              m_Place;            // +10
    const BYTE*             m_pRefObj;          // +28 the monster of the tactics (RefObjChar)
    DWORD                   m_dwIndex;          // +2C the slot of the hive's spawn slots
    DWORD                   m_dw30;             // +30 1 after a monster of it died (kind >= 2):
                                                //     the next spawn may be a unique one
};

C_ASSERT(FIELD_OFFSET(CNest, m_Place) == 0x10);
C_ASSERT(FIELD_OFFSET(CNest, m_dw30) == 0x30);
C_ASSERT(sizeof(CNest) == 0x34);

// sub_560380 (min in eax, max in ecx, slot in ebx): a random delay of min .. max seconds in ms;
// the slot's rate (percent) of it is kept apart (+10), the rest is the delay (+04, returned).
DWORD NestSlot_SetDelay(DWORD dwMin, DWORD dwMax, AI_NEST_SLOT* pSlot);
// sub_560600 (in esi): the factor of a spawn kind (the high nibble 1 multiplies by 10; low
// nibble 1: 2, 4: 20, 5: 100, 6: 4, 7: 30, else 1). Asserts for a high nibble above 1.
double NestSpawnKind_GetFactor(const BYTE* pbyKind);
// sub_560DC0 (in esi) / sub_560DF0 (in esi): one monster more / less in the slot (asserted
// at the limits); the count.
DWORD NestSlot_IncCount(AI_NEST_SLOT* pSlot);
DWORD NestSlot_DecCount(AI_NEST_SLOT* pSlot);
// sub_560E10 (in eax): a failed spawn: the slot restarts now with half the delay (1 s at
// least). Returns 0.
int NestSlot_OnSpawnFailed(AI_NEST_SLOT* pSlot);
// sub_561020 (TypeID in eax): TRUE for a character of TID 1 / 2 / 1 / 4.
BOOL RefTypeID_IsMobTID4_4(const WORD* pwTypeID);

} // namespace AI

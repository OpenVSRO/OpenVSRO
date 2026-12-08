#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "SR_GameServer/Object/GObjPC.h"
#include <vector>

// MakeStuff.h: the alchemy make-stuff objects of a player (the 0x7155 request; answer 0xB155).
// A request creates a temporary object of its kind, the object checks the inventory items of
// the request and stores them in the player's make-stuff block (CGObjPC +0x2210: vecOwned the
// new'd {slot, item, count} entries of the request, vec22 the rondo stacks of the inventory),
// then runs the first step at once; the player's tick (CGObjPC::vf415) creates the object again
// for each further step. The objects have no virtual destructor: they are freed with a plain
// operator delete (j__free).

class CGItem;

class CGObjPC;

class CMsg;

struct RefObjItem;

// The make-stuff kinds of the 0x7155 request (PC_MAKESTUFF_STATE::by01).
enum
{
    MAKESTUFF_KIND_RESOLVE_MATERIAL = 1,    // CMakeStuff_ResolveMaterial
    MAKESTUFF_KIND_COMPOUND         = 2,    // CMakeStuff_Compound
};

// The results of the alchemy objects.
enum
{
    MAKESTUFF_ERR_ITEM              = 0x5806,   // no item / wrong kind / no rondo
    MAKESTUFF_ERR_RONDO             = 0x5807,   // too few rondos
    MAKESTUFF_ERR_INVENTORY_FULL    = 0x5808,
    MAKESTUFF_ERR_MATERIAL          = 0x5809,   // the compound misses a material
    MAKESTUFF_ERR_NO_COUNT          = 0x5810,   // a request with no item
    MAKESTUFF_ERR_INVALID_SLOT      = 0x5811,
    MAKESTUFF_ERR_ITEM_SET          = 0x5812,   // CMakeStuff_ResolveEquip: an item is set
    MAKESTUFF_ERR_MAGPARAM_NREP     = 0x5813,   // the equipment has the 'nrep' parameter
    MAKESTUFF_ERR_MAGPARAM_REP      = 0x5815,   // the equipment has the 'rep' parameter
    MAKESTUFF_ERR_AVATAR            = 0x5816,
    MAKESTUFF_ERR_DEVIL_SPIRIT      = 0x5817,
};

// The base of the make-stuff objects (no vftable of its own; 4 slots).
class CMakeStuff
{
public:
    explicit CMakeStuff(CGObjPC* pPC) : m_pPC(pPC) {}

    // Slot 0: an inventory item of the request (1 or an error).
    virtual WORD AddItem(CGItem* pItem, BYTE bySlot) = 0;
    // Slot 1: the step before the items are added (1 or an error).
    virtual WORD Prepare() = 0;
    // Slot 2: one step of the job (1 or an error).
    virtual WORD Execute() = 0;
    // Slot 3: the nIndex-th item of the request is accepted (1) or refused (2).
    virtual WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot) = 0;

    // sub_509CD0 (object in eax; CMakeStuff_Compound slot 2): the inventory has an empty slot
    // (CGObjPC slot 138 with 0).
    BOOL HasEmptySlot();

    CGObjPC*    m_pPC;      // +04

public:
    // Former free functions (R4b, CMakeStuff placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no CMakeStuff.
    // sub_507FE0 (item in esi): the target of an enchantment is an equipment but no job equipment;
    // a devil spirit only with Params[1] 1.
    static WORD CheckTarget(CGItem* pItem);                 // 0x507FE0
    // sub_509BC0 (__stdcall; sub_509D00): a random nonzero byte of Params[1].Param of the reference
    // item (0 without a reference).
    static BYTE PickParamByte(const RefObjItem* pRef);      // 0x509BC0
    // sub_50AE10 (__cdecl; sub_50B4E0): a random nonzero byte of Params[1] / Params[2].Param of
    // the reference item (0 without a reference or a byte).
    static BYTE PickElementByte(const RefObjItem* pRef);    // 0x50AE10
};

// The _LogItem block of a resolved material (operation 0x8A; FillItemLog cases 138 / 139):
// the item is the DWORD block, the parameter the four names.
struct MAKESTUFF_RONDO_LOG
{
    DWORD       adwCount[4];        // +00 the material counts added
    DWORD       dwRefObjID;         // +10 the resolved item
    DWORD       dwRondo;            // +14 the rondos consumed
    std::string astrName[4];        // +18 the material code names (from character 25 on)
};

// CMakeStuff_ResolveMaterial (vftable 0xAF6B64, 0x94): a 3-3-11-4 material is resolved into
// the four materials of its Params[0 .. 3] (Desc the code name, Param the count per item) for
// rondos (ITEM_ETC_ARCHEMY_RONDO_01, 3-3-11-6): count * (price / 1000 + 1). One item per step.
class CMakeStuff_ResolveMaterial : public CMakeStuff
{
public:
    // sub_508490 (__stdcall)
    explicit CMakeStuff_ResolveMaterial(CGObjPC* pPC);

    WORD AddItem(CGItem* pItem, BYTE bySlot);                       // 0 0x508510
    WORD Prepare();                                                 // 1 0x5085D0
    WORD Execute();                                                 // 2 0x509030
    WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot);         // 3 0x509290

    // sub_508750 (object in eax, item in ecx): the rondos needed for the item go to
    // *pdwNeeded; the rondo stacks hold at least as many.
    BOOL HasEnoughRondo(CGItem* pItem, DWORD* pdwNeeded);
    // sub_508800 (object in eax): every rondo stack with a count is still a rondo and they hold
    // at least dwNeeded.
    BOOL CheckRondo(DWORD dwNeeded);
    // sub_508950 (__thiscall on the item): the inventory has room for the four materials.
    BOOL HasRoomForMaterials(CGItem* pItem);
    // sub_508BB0 (__thiscall on the item): the four materials are added (fills m_Log), then the
    // item stack is deleted.
    BOOL AddMaterials(CGItem* pItem, DWORD dwSlot);
    // sub_508F20 (object in ebx): dwNeeded rondos are deleted, stack by stack.
    BOOL ConsumeRondo(DWORD dwNeeded);

    MAKESTUFF_RONDO_LOG m_Log;      // +08
    DWORD               m_dwCount;  // +90 the count of the item being resolved
};

// CMakeStuff_Compound (vftable 0xAF6B78, 8): a 3-3-11-3 recipe item and 3-3-11-5 materials make
// the item of the recipe's Params[4].Desc (one step).
class CMakeStuff_Compound : public CMakeStuff
{
public:
    explicit CMakeStuff_Compound(CGObjPC* pPC) : CMakeStuff(pPC) {}

    WORD AddItem(CGItem* pItem, BYTE bySlot);                       // 0 0x509320
    WORD Prepare();                                                 // 1 0x506380 (1)
    WORD Execute();                                                 // 2 0x509FA0
    WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot);         // 3 0x50A0C0

    // sub_509450 (__stdcall): the recipe's four materials (Params[0 .. 3]) are among the items
    // of the request with at least the count each.
    BOOL CheckMaterials();
    // sub_5097B0 (object in eax): the materials (a test delete each, then the deletes) and
    // one recipe are deleted.
    BOOL ConsumeMaterials();
    // sub_509D00 (__stdcall): the result item is added (a random Params[1] byte for 3-3-11-1 /
    // 3-3-11-2 results), logged (0x88) and the materials consumed.
    BOOL CreateResult();
};

C_ASSERT(sizeof(CMakeStuff_Compound) == 8);

// ---------------------------------------------------------------------------------------------
// Magic parameter codes

// The magic parameter codes the enchant logs write by their index (sub_5082F0 __stdcall:
// the vector, then sub_508350 fills it with 32 codes). The vector's destructor is sub_5022E0.
struct MagParamCodeList
{
    MagParamCodeList();
    // sub_5082B0 (code in edi, list in esi): the index of the code; asserted and 0 when it is
    // not there.
    BYTE IndexOf(DWORD dwCode);

    std::vector<DWORD> m_vecCode;   // +00
};

// sub_727EF0 (MagicOpt_IsApplicableByName until chunk 23): RefMagicOptTables::IsApplicableByName
// (ServerCommon\RefData\ReferenceData.h, defined in GameRefDataLookup.cpp).

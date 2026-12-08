#pragma once
#include <winsock2.h>
#include <windows.h>
#include <string>
#include "SR_GameServer/Object/GObjPC.h"
#include "MakeStuff.h"

// MakeStuff.h: the alchemy make-stuff objects of a player (the 0x7155 request; answer 0xB155).
// A request creates a temporary object of its kind, the object checks the inventory items of
// the request and stores them in the player's make-stuff block (CGObjPC +0x2210: vecOwned the
// new'd {slot, item, count} entries of the request, vec22 the rondo stacks of the inventory),
// then runs the first step at once; the player's tick (CGObjPC::vf415) creates the object again
// for each further step. The objects have no virtual destructor: they are freed with a plain
// operator delete (j__free).

class CGItem;

class CGObjPC;

// The result of an equipment resolution (0xBC; ctor sub_50A5B0, dtor sub_50BFD0): two pairs of
// elements (index 0 .. 3 = earth / water / fire / wind) with their counts, up to two materials
// of each of two kinds with a parameter byte, the grade item of the alchemy merit.
struct ALCHEMY_RESOLVE_RESULT
{
    // sub_50A5B0 (__stdcall): adwElemB[0] stays unset (the original zeroes adwElemB[1] twice).
    ALCHEMY_RESOLVE_RESULT();

    DWORD       adwElemA[2];        // +00
    int         anCountA[2];        // +08
    DWORD       adwElemB[2];        // +10
    int         anCountB[2];        // +18
    int         nMatA;              // +20 at most 2 are added
    int         nMatB;              // +24
    std::string astrMatA[2];        // +28 3-3-11-2 items
    BYTE        abyMatA[2];         // +60
    std::string astrMatB[2];        // +64 3-3-11-1 / 3-3-11-7 items
    BYTE        abyMatB[2];         // +9C
    std::string strGradeItem;       // +A0
};

// CMakeStuff_ResolveEquip (vftable 0xAF6B8C, 0x74): an equipment is resolved into elements,
// materials and a grade item for rondos (ITEM_ETC_ARCHEMY_RONDO_02): price / 20000 + 1. The
// 0x7157 request (answer 0xB157) runs it at once.
class CMakeStuff_ResolveEquip : public CMakeStuff
{
public:
    // sub_50A680 (object in eax, player in ecx): nine {0xFF, 0, 0} entries.
    explicit CMakeStuff_ResolveEquip(CGObjPC* pPC);

    WORD AddItem(CGItem* pItem, BYTE bySlot);                       // 0 0x50A6F0
    WORD Prepare();                                                 // 1 0x50A740
    WORD Execute();                                                 // 2 0x50BE60
    WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot);         // 3 0x50C070

    // sub_50A8C0 (object in eax): the equipment (an item 3-1) needs *pdwNeeded rondos; the
    // rondo stacks up to the first one that is no longer a rondo hold as many.
    BOOL HasEnoughRondo(DWORD* pdwNeeded);
    // sub_50AA50 (object in eax): CheckRondoStacks of the rondo 02.
    BOOL CheckRondo(DWORD dwNeeded);
    // sub_50ABA0 (__thiscall): a test add of the whole result counts the new stacks; the
    // inventory has as many empty slots.
    BOOL HasRoomForResult(ALCHEMY_RESOLVE_RESULT* pResult);
    // sub_50AFB0 (object in edi): nCount of the element item ITEM_ETC_ARCHEMY_ELEMENT_<element>
    // <degree> in full stacks, then the rest; each new stack (result 1) counts.
    BOOL AddElement(BYTE byElement, int nDegree, int nCount, int nTest, BYTE* pbyCount,
                    int nArg10);
    // sub_50B2C0 (count in edi, test in esi): one material item with its parameter byte.
    BOOL AddMaterial(BYTE* pbyCount, int nTest, std::string strCodeName, BYTE byParam,
                     int nArg10);
    // sub_50B3D0 (count in edi, test in esi): one grade item.
    BOOL AddGradeItem(BYTE* pbyCount, int nTest, std::string strCodeName, int nArg10);
    // sub_50B4E0 (__stdcall): the result of the equipment (random elements and counts from the
    // price, the plus, the degree and the magic parameter count).
    BOOL CalcResult(ALCHEMY_RESOLVE_RESULT* pResult);
    // sub_50BAF0 (__stdcall): the result is added.
    BOOL AddResult(ALCHEMY_RESOLVE_RESULT* pResult);
    // sub_50BD30 (object in edi): the rondos are deleted, then the equipment.
    BOOL ConsumeRondo(DWORD dwNeeded);

    PC_MAKESTUFF_ENTRY  m_aEntry[9];    // +08 entry 0 the equipment, the others unused
};

#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>
#include "SR_GameServer/Enchant.h"
#include "SR_GameServer/MakeStuff.h"

// Enchant.cpp: the enchant operations of a player (CEnchant, RTTI, vftable 0xAF6854, 13 slots)
// and the stone / avatar enchantments of this file (CEnchant_EnchantAttrStone,
// CEnchant_EnchantMagicStone, CEnchant_EnchantAvatarItem). The factory of the make-stuff
// request (sub_506740, by the kind at CGObjPC +0x2211) creates one per request with operator
// new and frees it with operator delete: there is no virtual destructor and none is run.
//
// The items of an operation are the five make-stuff entries of the player (CGObjPC +0x2242,
// PC_MAKESTUFF_STATE::aEntry): entry 0 the target item, entry 1 the stone, 2 .. 4 the other
// materials. The five entries the object itself carries (+08) are set to {0xFF, 0, 0} by the
// constructor and never used.

class CGItem;

class CGObjPC;

struct PC_MAKESTUFF_ENTRY;

// The results of the enchant operations (1 is success, 2 a generic failure).
enum
{
    ENCHANT_ERR_NO_TARGET           = 0x5406,   // entry 0 has no item
    ENCHANT_ERR_NO_STONE            = 0x5407,   // entry 1 has no item
    ENCHANT_ERR_NOT_EQUIP           = 0x5408,   // the target is no equipment
    ENCHANT_ERR_MAGOPT_UNAVAILABLE  = 0x5409,   // the magic option does not apply to the target
    ENCHANT_ERR_MAGIC_DEGREE        = 0x540F,   // the magic stone has another degree
    ENCHANT_ERR_WRONG_ITEM          = 0x5410,   // a rent item, or no item of the stone's type
    ENCHANT_ERR_ENTRY_USED          = 0x5412,   // the entry of the item is taken
    ENCHANT_ERR_ATTR_MISMATCH       = 0x5421,   // the attribute stone has another degree / type
    ENCHANT_ERR_MAX_VALUE           = 0x5422,   // the parameter is at its maximum
    ENCHANT_ERR_FAILED              = 0x5423,   // the success roll failed
    ENCHANT_ERR_ASTR_ABOVE_ATHA     = 0x5424,   // 'astr' may not reach the 'atha' value
    ENCHANT_ERR_NO_REP              = 0x5425,   // 'rep' needs the parameter on the item
};

// ---------------------------------------------------------------------------------------------
// CEnchant_EnchantAttrStone (vftable 0xAF688C, 0x44; ctor sub_502950): the attribute stone.
// Its Params[0] is the degree (Param) and the attribute code name ("NATTR_*", Desc), Params[3]
// the success ratio (Param) and the equipment kind (Desc).

class CEnchant_EnchantAttrStone : public CEnchant
{
public:
    // sub_502950 (object in eax, player pushed).
    explicit CEnchant_EnchantAttrStone(CGObjPC* pPC);

    // CEnchant_EnchantAttrStone::vf00 (0x5029A0): equipment to entry 0, 3-3-11-2 to entry 1.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_EnchantAttrStone::vf01 (0x5032A0).
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant_EnchantAttrStone::vf04 (0x502A40): the degree and the equipment kind of the
    // stone match the target.
    virtual WORD CheckItems();                                              // 4
    // 0x506380 (identical code folded, also CAIState_IDLE slot 1): 1.
    virtual WORD Slot05();                                                  // 5
    // CEnchant_EnchantAttrStone::vf06 (0x503270): Params[3].Param of the stone, 0 without one.
    virtual int GetSuccessRatio();                                          // 6
    // sub_503D30 (identical code folded with the magic stone and the avatar item): slot 6 plus
    // the player's parameter 172.
    virtual int SumSuccessRatio();                                          // 7
    // CEnchant_EnchantAttrStone::vf09 (0x503430): the attribute of the stone gets a new
    // variance; then, by the stone's plus, one assimilation ('ape' parameter count first).
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9

private:
    // sub_502C80 (__stdcall): the index of the stone's attribute code in the attribute list of
    // the target's kind; -1 when it is not there.
    int GetStoneAttrIndex();
};

C_ASSERT(sizeof(CEnchant_EnchantAttrStone) == (sizeof(void*) == 8 ? 136 : 0x44));

// ---------------------------------------------------------------------------------------------
// CEnchant_EnchantMagicStone (vftable 0xAF68C4, 0x44; ctor sub_503600): the magic stone.
// Params[0] of the stone: the degree and the magic option code name.

class CEnchant_EnchantMagicStone : public CEnchant
{
public:
    // sub_503600 (object in eax, player pushed).
    explicit CEnchant_EnchantMagicStone(CGObjPC* pPC);

    // sub_503EE0 (identical code folded with the avatar item): equipment to entry 0, 3-3-11-1
    // or 3-3-11-7 to entry 1.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_EnchantMagicStone::vf01 (0x503680).
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant::vf04_wrap (0x504DB0, folded with CEnchant_SocketStoneInserter slot 4):
    // CEnchant::CheckItems.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05();                                                  // 5 0x506380
    // CEnchant_EnchantMagicStone::vf06 (0x503650): Params[3].Param of the stone.
    virtual int GetSuccessRatio();                                          // 6
    virtual int SumSuccessRatio();                                          // 7 sub_503D30
    // CEnchant_EnchantMagicStone::vf09 (0x503810): adds or raises the magic option of the
    // stone; logged (0x82). Then, by the stone's plus, one assimilation.
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9
};

C_ASSERT(sizeof(CEnchant_EnchantMagicStone) == (sizeof(void*) == 8 ? 136 : 0x44));

// ---------------------------------------------------------------------------------------------
// CEnchant_EnchantAvatarItem (vftable 0xAF68FC, 15 slots, 0x60): the avatar enchantment.

class CEnchant_EnchantAvatarItem : public CEnchant
{
public:
    // CEnchant_EnchantAvatarItem::ctor (0x503D60, __stdcall).
    explicit CEnchant_EnchantAvatarItem(CGObjPC* pPC);

    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0 sub_503EE0
    // CEnchant_EnchantAvatarItem::vf01 (0x503FC0).
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant_EnchantAvatarItem::vf04 (0x503F90): a missing stone is no error.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05();                                                  // 5 0x506380
    // CEnchant_EnchantAvatarItem::vf06 (0x503FB0): asserted, 100.
    virtual int GetSuccessRatio();                                          // 6
    virtual int SumSuccessRatio();                                          // 7 sub_503D30
    // CEnchant_EnchantAvatarItem::vf09 (0x504170): adds or raises the magic option named by
    // m_strText on an avatar item or equipment (no degree test, no log).
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9
    // CEnchant_EnchantAvatarItem::vf13 (0x503DF0): m_strText = str.
    virtual void SetText(std::string str);                                  // 13
    // CEnchant_EnchantAvatarItem::vf14 (0x503E70): a copy of m_strText.
    virtual std::string GetText();                                          // 14

public:
    std::string m_strText;          // +44
};

C_ASSERT(sizeof(CEnchant_EnchantAvatarItem) == (sizeof(void*) == 8 ? 168 : 0x60));

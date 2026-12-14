#pragma once

#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/Enchant_EnchantAvatarItem.h"

// EnchantReinforce.cpp: the plus reinforcement with an elixir (RTTI CEnchant_Reinforce, 0x44)
// and the upper reinforcement (CEnchant_UpperReinforce, 0x48, a binding option of type 2).
// Both use the make-stuff entries of the player: entry 0 the equipment, entry 1 the elixir (a
// recipe item or a 3-2-3-1 storage item holding one), entry 3 the probability item.
//
// The result flags of slot 1 the factory reads: 1 success, 2 the maximum durability drops,
// 8 the plus goes back, 0x10 the item is destroyed (the target is consumed and not updated),
// 0x40 the database job of the upper reinforcement failed (answer 0x5428).

class CInstanceBindingOptionWithItem;

// ---------------------------------------------------------------------------------------------
// CEnchant_Reinforce (vftable 0xAF6A10; ctor sub_505B80)

class CEnchant_Reinforce : public CEnchant
{
public:
    // sub_505B80 (object in eax, player pushed).
    explicit CEnchant_Reinforce(CGObjPC* pPC);

    // CEnchant_Reinforce::vf00 (0x505BD0): equipment (plus below 250) to entry 0, an elixir or a
    // storage item with at least one item to entry 1, a probability item to entry 3.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_Reinforce::vf01 (0x506090): the roll (10 .. 100) against slot 7; slot 9 or the
    // failure; logged (0x5A / 0x5B) and the target updated unless it is destroyed.
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant_Reinforce::vf04 (0x505CB0): TypeID3 of the target in the kinds of the elixir
    // (Params[0] / Params[4], one per byte).
    virtual WORD CheckItems();                                              // 4
    // CEnchant_Reinforce::vf05 (0x505DB0): the probability item has the target's degree; with
    // an entry 4 item the target needs an 'atha' parameter.
    virtual WORD Slot05();                                                  // 5
    // CEnchant_Reinforce::vf06 (0x506020): the ratio of the elixir and the probability item at
    // the target's plus; +5 when a 'luck' parameter is used up.
    virtual int GetSuccessRatio();                                          // 6
    // CEnchant_Reinforce::vf07 (0x506DF0): slot 6 plus the player's parameter 173.
    virtual int SumSuccessRatio();                                          // 7
    // CEnchant_Reinforce::vf09 (0x506B20): the plus + 1; returns 0.
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9

private:
    // sub_505E50 (__fastcall, ecx unused): one point of the magic parameter dwCode of the target
    // is used up (removed at 1); *pdwOut = +14 of its descriptor. FALSE without one.
    BOOL ConsumeMagParam(DWORD dwCode, DWORD* pdwOut);
    // sub_505F00 (item in eax, plus in ebx): the ratio byte of the item for the plus.
    static int GetItemRatio(CGItem* pItem, int nOptLevel);
    // sub_506AE0 (enchant in eax, plus in cl): the plus of the target (at most 250).
    void SetOptLevel(BYTE byOptLevel);
    // sub_506B60 (__stdcall): the 'dura' parameter of MATTR_DEC_MAXDUR on the target grows.
    void DecreaseMaxDurability();
    // sub_506CE0 (enchant in edi, flags in esi): the failure.
    void OnFail(DWORD* pdwFlags);
};

C_ASSERT(sizeof(CEnchant_Reinforce) == (sizeof(void*) == 8 ? 136 : 0x44));

// ---------------------------------------------------------------------------------------------
// CEnchant_UpperReinforce (vftable 0xAF6A4C, 15 slots; ctor sub_506280)

class CEnchant_UpperReinforce : public CEnchant
{
public:
    // sub_506280 (object in eax, player pushed).
    explicit CEnchant_UpperReinforce(CGObjPC* pPC);

    // CEnchant_UpperReinforce::vf00 (0x5062F0): equipment (plus below 250) to entry 0, an item
    // of slot 268 to entry 1 (no test of a used entry).
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_UpperReinforce::vf01 (0x5065E0): slots 4, 5, 9 and 14; logged (0xA0).
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // 0x506380 (identical code folded): 1.
    virtual WORD CheckItems();                                              // 4
    // CEnchant_UpperReinforce::vf05 (0x506390): no type 2 option yet, the grade of the stone
    // fits the target.
    virtual WORD Slot05();                                                  // 5
    // 0x559C70 (identical code folded): 0.
    virtual int GetSuccessRatio();                                          // 6
    virtual int SumSuccessRatio();                                          // 7 0x559C70
    // CEnchant_UpperReinforce::vf09 (0x506430): the binding option (type 2) of the stone.
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9
    // 0x5062D0 (identical code folded with the empty deleting destructors).
    virtual ~CEnchant_UpperReinforce();                                     // 13
    // CEnchant_UpperReinforce::vf14 (0x5066D0): the stats, then the database job of the option.
    virtual void PostBindOption(DWORD* pdwFlags);                           // 14

public:
    CInstanceBindingOptionWithItem* m_pOption;  // +44 created by slot 9
};

C_ASSERT(sizeof(CEnchant_UpperReinforce) == (sizeof(void*) == 8 ? 144 : 0x48));

// ---------------------------------------------------------------------------------------------
// ITEM_GRADE_INFO, RefObjItem::CheckGradeKind (sub_6BF210) and RefObjItem::GetGradeInfo
// (sub_6BF190, chunk 112) are in ServerCommon\RefDataObj.h.

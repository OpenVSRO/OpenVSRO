#pragma once

#include <winsock2.h>
#include <windows.h>

#include <map>
#include <utility>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefData/RefDataShop.h"           // RefParam, the condition rows
#include "SR_GameServer/Object/GObj.h"                    // CGObj::GetTID

class CGObjPC;

// ServiceCondition.h: the condition objects SCNothing, SCUserLevelLimit and SCGuildLevelLimit
// (vftables 0xB02A50 / 0xB02A5C / 0xB02A68, two __thiscall slots each, no destructor slot), the
// manager that maps a condition code to its object (0xD15618, pointer 0xD6A9E8) and the checks
// of the condition rows of the shop reference data. The base class has no RTTI name; SCGShopFiber
// stands for it. The three classes are declared in ShopAppFactory.h.

// The common head of the condition rows (RefScrapItemRule, RefShopLinkedRule and the rows
// typedef'd to them): +4 the condition code ('USLV', 'GDLV', 0), +8 the parameters.
// The condition codes of the rows (the multi-character constants 'USLV' / 'GDLV').
const DWORD SC_CODE_USER_LEVEL  = 0x55534C56;
const DWORD SC_CODE_GUILD_LEVEL = 0x47444C56;

struct SC_CONDITION_HEAD
{
    BYTE                b00;                // +00
    DWORD               dwCode;             // +04 the key of the manager's map
    RefParam            aParam[4];          // +08 (SCUserLevelLimit: Param of [0] .. [1])
};

C_ASSERT(FIELD_OFFSET(SC_CONDITION_HEAD, aParam) == 0x08);

struct SCGShopFiber
{
public:
    // Slot 0 (ret 4): the condition row's parameters are valid.
    virtual BOOL IsValid(const SC_CONDITION_HEAD* pCond) = 0;               // 0
    // Slot 1 (ret 8): the check of the player the argument points to; 1 passes, 2 fails.
    virtual WORD Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC) = 0; // 1
};

// The condition manager: a std::map at offset 0 (the static object 0xD15618; sub_61BB60
// registers SCNothing (0), SCUserLevelLimit ('USLV') and SCGuildLevelLimit ('GDLV') through the
// factory sub_61BD40; the atexit destructor sub_61BC30 only empties the map, the condition
// objects are not freed).
class CServiceConditionMgr
{
public:
    typedef std::map<DWORD, SCGShopFiber*> ConditionMap;

    // sub_61BB60 (the dynamic initializer of 0xD15618): asserts that g_pServiceConditionMgr was
    // NULL and sets it (before the map is built, sub_61BEB0), then Register(0), Register('USLV')
    // and Register('GDLV').
    CServiceConditionMgr();
    // sub_61BD40 (__stdcall code; no manager, the static object): a new condition object of the
    // code (0 SCNothing, 'USLV' SCUserLevelLimit, 'GDLV' SCGuildLevelLimit; another code
    // asserts and returns NULL) joins the map (a code there already asserts; the insert keeps
    // the old entry; a failed new inserts NULL). Returns the object.
    static SCGShopFiber* Register(DWORD dwCode);

    // sub_61BE20 (manager in eax, row in edi; argument pushed): the object of the row's code
    // checks the row (slot 1). An unknown code or a row its object refuses (slot 0) asserts and
    // fails (2).
    WORD Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC);

public:
    ConditionMap        m_mapCondition;     // +00
};

// 0xD6A9E8 (asserted at every use)
extern CServiceConditionMgr* g_pServiceConditionMgr;

// 0xD15618 (SiegeFortressCommon.cpp)
extern CServiceConditionMgr g_ServiceConditionMgr;

// The checks of a list of condition rows, each with the manager (asserted for every row): 1 when
// every row passes, 2 at the first that fails. Instances of the binary:
// sub_61A860 (vector in ebx, argument pushed; the access permissions of a shop, sub_617A30) and
// sub_61AB80 (vector in ebx; the vector of sub_61A8E0) are SC_CheckAll; sub_61ABF0 (range in eax;
// the treat items of a shop), sub_61AC90 / sub_61AD20 / sub_61ADB0 / sub_61AE40 (range in eax;
// the four scrap item rule maps of the reference data) are SC_CheckRange. The original had one
// instance per row type; the rewrite's row types are shared typedefs.
template <class TRow>
WORD SC_CheckAll(const std::vector<TRow*>& vecCond, CGObjPC** ppPC)
{
    for (typename std::vector<TRow*>::const_iterator it = vecCond.begin(); it != vecCond.end();
         ++it)
    {
        if (!g_pServiceConditionMgr)
            BSAssertFail();
        if (g_pServiceConditionMgr->Check((const SC_CONDITION_HEAD*)*it, ppPC) != 1)
            return 2;
    }
    return 1;
}

template <class TIt>
WORD SC_CheckRange(const std::pair<TIt, TIt>& range, CGObjPC** ppPC)
{
    for (TIt it = range.first; it != range.second; ++it)
    {
        if (!g_pServiceConditionMgr)
            BSAssertFail();
        if (g_pServiceConditionMgr->Check((const SC_CONDITION_HEAD*)it->second, ppPC) != 1)
            return 2;
    }
    return 1;
}

// The rows of a multimap keyed by the TypeID bits of the item (the key type of the map), checked
// for the player: sub_61A8F0 (player in eax; item, the treat items of a RefShop pushed; key
// DWORD) and sub_61A940 / sub_61A9C0 / sub_61AA40 / sub_61AAC0 (player in eax, map in ebx, item
// pushed; the scrap item rule maps +0x1A0 / +0x1C4 / ... of the reference data, key
// unsigned __int64): equal_range of the key, then SC_CheckRange.
template <class TMap>
WORD SC_CheckItemConditions(CGObjPC* pPC, const TMap* pMap, CGObj* pItem)
{
    WORD wTID;
    typename TMap::key_type key = (typename TMap::key_type)*pItem->GetTID(&wTID);
    return SC_CheckRange(pMap->equal_range(key), &pPC);
}

// sub_61A8E0 (player in eax, vector in ebx; sub_617A50): SC_CheckAll of the vector (the
// conditions to sell a package item, by the caller).
WORD SC_CheckConditions(CGObjPC* pPC,
                        const std::vector<RefConditionToSellPackageItem*>* pvecCond);

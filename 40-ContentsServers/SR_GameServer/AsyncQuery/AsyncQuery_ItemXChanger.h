#pragma once
#include <list>
#include <string>
#include "SR_GameServer/Storage/GStorageOP.h"
#include "SR_GameServer/TradeMgr.h"
#include "AsyncQuery_LogWriter.h"
#include "SR_GameServer/Item/InstanceItem.h"        // STORAGE_UPDATE

// AQ_ItemXChanger (vftable 0xAE3544, 0x208 bytes): the database part of a trade between two
// players.
class AQ_ItemXChanger : public AQ_Base
{
    AQ_JOB_PARTS(AQ_ItemXChanger)
public:
    // AQ_ItemXChanger::ctor (0x43c6b0)
    AQ_ItemXChanger();
    // sub_43C730 (deleting vf00 0x4464b0): ReleaseId, then the members.
    virtual ~AQ_ItemXChanger();                                             // 0

    // AQ_ItemXChanger::vf02 (0x43f3b0)
    virtual void ReleaseId();                                               // 2
    // AQ_ItemXChanger::vf06 (0x43fb20): _STRG_MOVEITEM_NEW for every item of both sides
    // (looked up in the receiver's inventory), then the remaining gold of each side that gives
    // gold.
    virtual bool Execute();                                                 // 6
    // AQ_ItemXChanger::vf07 (0x43fe50) / vf08 (0x43ff40): OnUnpost, then the answer by the
    // context of the trade (m_Trade.nContext): 0 CTradeMgr (0xD6A95C), 1 / 2 the flea market
    // manager, 3 / 4 the player of side 1 (slot 373; false without one). True otherwise.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // AQ_ItemXChanger::vf09 (0x43fa80): both players busy (slot 342 1).
    virtual void OnPost();                                                  // 9
    // AQ_ItemXChanger::vf10 (0x43fad0): both players free again (slot 342 0).
    virtual void OnUnpost();                                                // 10

    // sub_43F3F0 (update in eax; job, trade on the stack): the owner task, a copy of the
    // trade (and of the update for the contexts 3 / 4), the remaining gold of the sides that
    // give gold, the checks of every traded item (no equipment slot, found in the receiver's
    // inventory, a DBID) and the item logs of the exchange contexts. FALSE (logged) when a
    // check fails.
    BOOL Init(const STORAGE_UPDATE* pUpdate, const TRADE_INFO* pTrade);

public:
    TRADE_INFO      m_Trade;            // +028
    __int64         m_nResult;          // +0B8 the return value of _STRG_MOVEITEM_NEW
    __int64         m_anRemainGold[2];  // +0C0 per side, -1 when the side gives no gold
    STORAGE_UPDATE  m_Update;           // +0D0
};

C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_Trade) == 0x28);

C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_nResult) == 0xB8);

C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_anRemainGold) == 0xC0);

C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_Update) == 0xD0);

C_ASSERT(sizeof(AQ_ItemXChanger) == 0x208);

AQ_JOB_POOL_DECL(AQ_ItemXChanger);

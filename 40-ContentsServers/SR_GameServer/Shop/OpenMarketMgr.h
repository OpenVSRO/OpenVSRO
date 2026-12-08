#pragma once
#include <winsock2.h>
#include <windows.h>
#include <sqltypes.h>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "OpenMarketAgent.h"
#include "BSLib/SingletonT.h"

class CGObjPC;

class AQ_OpenMarket;

class CInstanceOpenMarket;

class CMsg;

// ---------------------------------------------------------------------------------------------
// COpenMarketMgr

#define g_pOpenMarketMgr (CSingletonT<COpenMarketMgr>::ms_pInstance)

// The open market manager (0xCCEE0C, a static object; vftable of COpenMarketMgr, 0x30 bytes).
class COpenMarketMgr : public CSingletonT<COpenMarketMgr>
{
public:
    typedef std::map<DWORD, OpenMarketContext*> ContextMap;
    typedef std::list<openmarket_goods*> GoodsList;

    // sub_478E30 (the static initializer of 0xCCEE0C)
    COpenMarketMgr();
    // sub_478F60 (deleting vf00 0x478ef0; atexit 0x47c2b0 clears g_pOpenMarketMgr): the map
    // (sub_478F10).
    virtual ~COpenMarketMgr() {}                                            // 0

    // The requests of the client (the object ID of the requester, the packet). The player
    // must be in interaction mode 9 (0x7009 otherwise). A request that fails is answered by
    // OnRequestFailed with the opcode of its answer; a posted job answers later.
    // sub_478FC0 (manager, ID, packet pushed): 0xB508, the goods of the request go on sale
    // (job operation 0).
    void OnPutonGoodsReq(DWORD dwObjectID, CMsg* pMsg);
    // sub_479280 (ID, packet pushed; the manager is not used): 0xB509, mode 1 takes one goods
    // back (operation 3), any other mode every expired goods (operation 2).
    void OnPutoutGoodsReq(DWORD dwObjectID, CMsg* pMsg);
    // sub_479480 (manager in ecx; ID, packet pushed): 0xB50A, a goods of the search results
    // is bought (operation 5).
    void OnPurchaseGoodsReq(DWORD dwObjectID, CMsg* pMsg);
    // sub_479780 (manager in ecx, packet in edx, ID pushed): 0xB50C, operation 1 a new search,
    // 2 a new search after dropping the old results, 3 a page of the results (no job).
    void OnSearchReq(DWORD dwObjectID, CMsg* pMsg);
    // sub_4799E0 (ID in eax, packet pushed; the manager is not used): 0xB50E, the goods of the
    // player are selected (operation 6).
    void OnSelectGoodsReq(DWORD dwObjectID, CMsg* pMsg);
    // sub_479A40 (packet in ecx; manager, ID pushed): 0xB506, the items of one goods of the
    // search results (kind 0) or of the player (kind 1) (operation 7).
    void OnGoodsDetailDataReq(DWORD dwObjectID, CMsg* pMsg);
    // sub_479CE0 (ID, packet pushed; the manager is not used): 0xB50B, the money of sold goods
    // is received (operation 1).
    void OnReceiptReq(DWORD dwObjectID, CMsg* pMsg);

    // sub_479F00 (packet in ecx, player pushed; CMainProcess::OnOpenMarketSoldItemNotice asserts the manager
    // first): COpenMarketMgr::OnRELAY_OPEN_MARKET_SOLD_ITEM_NOTICE. Every entry (PersnalID, a
    // DWORD that is not used, status, end time) updates a goods on sale of the player; the
    // 0x350D answer lists them. An unknown goods or one not on sale is logged and disconnects
    // the player (the entries before it keep their new values, no answer).
    static void OnSoldItemNotice(CMsg* pMsg, CGObjPC* pPC);
    // sub_47A2E0 (service RefID in ecx, JID in edx; CGObjPC::vf366, AsyncQuerySucceeded,
    // sub_655670): COpenMarketMgr::UpdateOpenMarketGoods. The goods changed by the end of the
    // service (OnServiceEnded) or, for RefID 0, by their end time (CheckExpired) are written
    // back (operation 8); a failed post disconnects the player.
    static void UpdateOpenMarketGoods(DWORD dwServiceRefID, DWORD dwJID);

    // sub_47A410 (__stdcall): the fee tier of a price: 0 below 1 000 000, 1 below 10 000 000,
    // 2 below 100 000 000, 3 above; -1 for a price below 1.
    static int GetPriceTier(__int64 nPrice);
    // sub_47A4A0 (__stdcall; manager, price): the set fee (deposit) of a price: price / 100
    // times the set fee rate of its tier; -1 for an invalid price.
    __int64 CalcSetFee(__int64 nPrice);
    // sub_47A4F0 (player in edx; manager, price pushed): the sell fee of a price: price / 100
    // times the sell fee rate of its tier (slot 31 of the player's service of kind 11 instead
    // when he has one); 0 in tier 0, -1 for an invalid price.
    __int64 CalcSellFee(CGObjPC* pPC, __int64 nPrice);
    // sub_47A580 (fee in ebx; manager, list, player pushed): COpenMarketMgr::
    // CheckSetFeePayable. Every goods gets its set fee as Deposit and the sum goes to *pnFee;
    // 1 when the player's gold covers it, 0x7008 (*pnFee 0) when it does not, 2 (logged) for
    // an invalid price.
    WORD CheckSetFeePayable(GoodsList* pGoods, CGObjPC* pPC, __int64* pnFee);
    // sub_47AA80 (__stdcall; list, player): COpenMarketMgr::CheckPutonItemList; 1 when every
    // entry matches a sellable item of the inventory, otherwise the error of the first one that
    // does not.
    static WORD CheckPutonItemList(GoodsList* pGoods, CGObjPC* pPC);
    // sub_47A660 (packet in ebx; opcode, list, player pushed): the goods of the list into the
    // answer with the opcode (0x350D, 0x3510, 0xB508, 0xB50B, 0xB50E: count and goods; 0xB509:
    // count, goods and their items; 0xB50A: goods and items; 0xB506: the items of the first
    // goods made from its records). A missing item disconnects the player; another opcode
    // asserts.
    static void WriteGoodsList(CMsg* pMsg, WORD wOpcode, GoodsList* pGoods, CGObjPC* pPC);
    // sub_47AD60 (manager in eax; CharID, value pushed): the search context of the CharID
    // (created when there is none) gets +05 = byValue.
    void PrepareContext(DWORD dwCharID, BYTE byValue);
    // sub_47ADF0 (record in eax, manager in ecx, CharID pushed): a goods made from the search
    // record joins the context of the CharID. FALSE (asserted) without a context or when a
    // goods with the record's JID and PersnalID is in it already.
    BOOL AddSearchResult(DWORD dwCharID, const CInstanceOpenMarket* pRecord);
    // sub_47AEE0 (player in eax; manager, page pushed): the 0xB50C answer with a page of the
    // search results; 0x701B (the packet given back) without a context.
    void SendSearchPage(CGObjPC* pPC, BYTE byPage);
    // sub_47AF70 (manager in eax, CharID pushed; sub_51B5D0): the search context of the CharID
    // is cleared, released and erased; FALSE when there is none.
    BOOL RemoveContext(DWORD dwCharID);
    // sub_47B000 (manager in eax, packet in edi; CharID, page pushed): the page (10 goods on
    // sale) of the search results: count, page count, goods. FALSE without a context.
    BOOL WriteSearchPage(CMsg* pMsg, DWORD dwCharID, BYTE byPage);
    // sub_47B230 (player in ecx, list in ebx; operation, argument pushed): COpenMarketMgr::
    // PostAsyncQeury, an AQ_OpenMarket job for the goods; 1, 2 (logged) when it cannot be
    // initialized (the job goes back to its pool) or posted.
    static WORD PostAsyncQeury(CGObjPC* pPC, GoodsList* pGoods, int nOperation, DWORD dwArg);
    // sub_47B2C0 (job in eax, manager in esi; AQ_OpenMarket::OnComplete / OnFail): the answer
    // of a job.
    void OnQueryDone(AQ_OpenMarket* pJob, BOOL bSucceeded);
    // sub_47B300 (job in eax, manager pushed): COpenMarketMgr::AsyncQuerySucceeded, the answer
    // of the operation to the player of the job.
    void AsyncQuerySucceeded(AQ_OpenMarket* pJob);
    // sub_47BC90 (job in ebx, manager pushed): COpenMarketMgr::AsyncQueryFailed.
    void AsyncQueryFailed(AQ_OpenMarket* pJob);
    // sub_47BE40 (packet in eax, list in ebx; error, opcode, player pushed): the read cursor
    // of the packet is reset, the goods of the list (when given) are released; the error 2,
    // 0x7018 or 0x701D disconnects the player (reason 4), any other is answered with the
    // opcode.
    static void OnRequestFailed(CMsg* pMsg, GoodsList* pGoods, WORD wError, WORD wOpcode,
                                CGObjPC* pPC);
    // sub_47BEE0 (manager in eax; CharID, name, PersnalID pushed): the goods of the search
    // results of the CharID (OpenMarketContext::FindItem), NULL when there is none.
    openmarket_goods* FindContextGoods(DWORD dwCharID, const std::string& strCharName,
                                       int nPersnalID);
    // sub_47BF50 (manager in eax; CharID, name, PersnalID pushed): the goods leaves the search
    // results of the CharID (OpenMarketContext::EraseItem); FALSE without a context.
    BOOL EraseContextGoods(DWORD dwCharID, const std::string& strCharName, int nPersnalID);
    // sub_47BFC0 / sub_47C0D0 (manager in ecx; GameConfig SET_FEE_RATE / SELL_FEE_RATE): the
    // numbers of the comma list become the rates of the tiers 0, 1, 2 ...
    void SetSetFeeRates(const char* pszValue);
    void SetSellFeeRates(const char* pszValue);

public:
    ContextMap      m_mapContext;           // +04 the search results by CharID
    int             m_anSetFeeRate[4];      // +10 percent of the price per tier: 0, 1, 1, 1
    int             m_anSellFeeRate[4];     // +20 percent of the price per tier: 0, 3, 3, 3

private:
    // The setters' loop (no bound on the count of numbers).
    static void ParseFeeRates(const char* pszValue, int* pnRate);
};

C_ASSERT(FIELD_OFFSET(COpenMarketMgr, m_mapContext) == 0x04);

C_ASSERT(FIELD_OFFSET(COpenMarketMgr, m_anSetFeeRate) == 0x10);

C_ASSERT(FIELD_OFFSET(COpenMarketMgr, m_anSellFeeRate) == 0x20);

C_ASSERT(sizeof(COpenMarketMgr) == 0x30);

#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LHashMap
#include "CObjChild.h"

class CMsgStreamBuffer;

// CNetProcessThird (RTTI .?AVCNetProcessThird@@, vftable 0xDDD7D4, 7 slots): the third set of the game
// server's message handlers (item mall stock, the open market, ...). CPSMission::OnCreate (0x84C8D0)
// makes one (MemCacheAlloc 0x50, the constructor 0x8A4820) into CPSMission +0x138; the constructor
// fills its handler table and registers it with the current process, whose DispatchToHandlers offers
// every message to slot 6. Base CObjChild at +0 (CObjChild's slots 0 / 1 / 3 / 4 / 5); overridden: slot 2
// (deleting destructor 0x89C380) and slot 6 (the dispatcher 0x8A1B10).
class CNetProcessThird : public CObjChild
{
public:
    // A message handler (the table value; __thiscall, the message on the stack).
    typedef void (CNetProcessThird::*PFN_PACKET_HANDLER)(CMsgStreamBuffer* pMsg);

    // 0x8A4820: the handler table (RegisterPacketHandlers), the registration with the current process,
    // an empty chunk stream (operator new 0x1C).
    CNetProcessThird();
    // 0x89C2C0 (deleting 0x89C380, slot 2): unregistered from the current process; the chunk stream is
    // deleted.
    virtual ~CNetProcessThird();

    // 0x8A1B10 (slot 6, CObjChild's ReturnZeroForArgument): run the handler of the message's id; 0 when
    // there is none.
    virtual int ReturnZeroForArgument(void* pArg);

    // 0x8A4010: the 62 opcode -> handler entries.
    void RegisterPacketHandlers();

    // --- message handlers (opcode in brackets) ---
    // 0x8A1360 [0xB121]: the item mall stock quantities of a group (package, quantity) -> the new item
    // mall window is refreshed; result 2 carries an error (dropped).
    void OnStockQuantityUpdate(CMsgStreamBuffer* pMsg);
    // 0x898F80 [0x3209], 0x898FF0 [0x320A] (two copies): interface message 4 sets the icon of an id
    // (the first DWORD is dropped).
    void OnInterfaceIconSet(CMsgStreamBuffer* pMsg);
    // 0x899060 [0x320B]: interface message 4 clears the icon of an id.
    void OnInterfaceIconCleared(CMsgStreamBuffer* pMsg);
    // 0x8990C0 [0xB11A]: the silk history of the new item mall: list 1 the purchases
    // (CNIFSilkBuyList), any other list the receipts of that kind (CNIFSilkRecieveList): the lines
    // {amount, date} replace the shown ones ("not inquired" without lines).
    void OnSilkHistory(CMsgStreamBuffer* pMsg);
    // 0x8992B0 [0x3159]: a skill state joins the magic state board (and interface message 5).
    void OnSkillStateAdded(CMsgStreamBuffer* pMsg);
    // 0x899350 [0x315A]: three DWORDs and a byte, dropped.
    void OnSkipStateRecord(CMsgStreamBuffer* pMsg);
    // 0x8993B0 [0x315B]: a skill state leaves the magic state board (and interface message 5).
    void OnSkillStateRemoved(CMsgStreamBuffer* pMsg);
    // 0x899420 [0x3161]: the count text of a skill state of the magic state board.
    void OnSkillStateCount(CMsgStreamBuffer* pMsg);
    // 0x899480 [0x315C]: an item state joins the magic state board.
    void OnItemStateAdded(CMsgStreamBuffer* pMsg);
    // 0x8994E0 [0x315D]: three DWORDs, dropped.
    void OnSkipThreeDwords(CMsgStreamBuffer* pMsg);
    // 0x899530 [0x315E]: an item state leaves the magic state board.
    void OnItemStateRemoved(CMsgStreamBuffer* pMsg);
    // 0x899580 [0xB160]: result 1 two DWORDs, 2 a byte; dropped.
    void OnSkipResultB160(CMsgStreamBuffer* pMsg);
    // 0x8995E0 [0xB168]: result 2 carries an error (system message 1).
    void OnResult2Error1(CMsgStreamBuffer* pMsg);
    // 0x899730 [0xB471]: result 2 a training camp error (29; 0x681D carries a DWORD).
    void OnTrainingCampResult(CMsgStreamBuffer* pMsg);
    // 0x8997A0 [0xB472]: result 2 clears the interface wait flag and shows the error (29).
    void OnResult2Error29ClearWait(CMsgStreamBuffer* pMsg);
    // 0x899800 [0xB473], 0x899850 [0xB474], 0x8998A0 [0xB475], 0x8998F0 [0xB476] (four copies): result 2
    // carries an error (system message 29).
    void OnResult2Error29(CMsgStreamBuffer* pMsg);
    // 0x899940 [0xB477]: result 1 the training camp notice was updated, 2 an error (29).
    void OnTrainingCampNoticeUpdated(CMsgStreamBuffer* pMsg);
    // 0x89A540 [0x34E1]: the event icon of window 158 shown (1) / hidden (0, the global data map +0x764
    // emptied).
    void OnEventIconState(CMsgStreamBuffer* pMsg);
    // 0x89A6C0 [0xB51A]: a result; an error is shown as system message 35.
    void OnResultError35(CMsgStreamBuffer* pMsg);
    // 0x89A710 [0xB51C]: result 2 carries an error (system message 13).
    void OnResult2Error13(CMsgStreamBuffer* pMsg);
    // 0x89A760 [0xB51D]: a result; an error is shown as system message 1.
    void OnResultError1(CMsgStreamBuffer* pMsg);
    // 0x89A7B0 [0x351E]: kind 16 sets the visual state of an event object.
    void OnEventObjectState(CMsgStreamBuffer* pMsg);
    // 0x89A9A0 [0xB507]: result 1 the open market interaction closed (a trace), 2 an error (34).
    void OnOpenMarketClosed(CMsgStreamBuffer* pMsg);
    // 0x89AFA0 [0x3531]: the time of a consignment ticket item (interface message 13).
    void OnOpenMarketTicketTime(CMsgStreamBuffer* pMsg);
    // 0x89A820 [0xB50C]: a page of search results: the page count, the page control, the rows of the
    // current page (when it is still empty).
    void OnOpenMarketSearchResult(CMsgStreamBuffer* pMsg);
    // 0x89AA00 [0xB509]: registrations withdrawn (their items go back to the inventory).
    void OnOpenMarketWithdrawn(CMsgStreamBuffer* pMsg);
    // 0x89AB50 [0xB506]: the item of a search result (0) or of a registration (1) changed.
    void OnOpenMarketItemDetail(CMsgStreamBuffer* pMsg);
    // 0x89AC00 [0xB50A]: the purchase succeeded: the bought item, a system line, the search page.
    void OnOpenMarketBought(CMsgStreamBuffer* pMsg);
    // 0x89AD90 [0xB50B]: settled entries leave the settlement page.
    void OnOpenMarketSettled(CMsgStreamBuffer* pMsg);
    // 0x89AE80 [0x3530]: a consignment ticket item started: interface message 13, the market icon,
    // the page counts of the registration and settlement pages (the item's Param2: 20, 30 or 50).
    void OnOpenMarketTicketBegin(CMsgStreamBuffer* pMsg);
    // 0x89B000 [0x3532]: the consignment ticket ended: the pages back to the first one, hidden page
    // controls.
    void OnOpenMarketTicketEnd(CMsgStreamBuffer* pMsg);
    // 0x8A31D0 [0xB508]: items registered: each becomes an entry of the registration page, its
    // inventory slot is emptied and disabled.
    void OnOpenMarketRegistered(CMsgStreamBuffer* pMsg);
    // 0x8A3470 [0x350D]: registrations changed state (sold, expired, deleted).
    void OnOpenMarketEntryState(CMsgStreamBuffer* pMsg);
    // 0x8A38A0 [0xB50E]: the own registrations and settlements (the "my page" list).
    void OnOpenMarketMyPage(CMsgStreamBuffer* pMsg);
    // 0x899CF0 [0x325C]: a timed effect of an own COS (its item and the COS window follow).
    void OnCosTimedEffectAdded(CMsgStreamBuffer* pMsg);
    // 0x89F710 [0x325E]: a timed effect of an own COS ended (a pet inventory extension gives its slots back).
    void OnCosTimedEffectEnded(CMsgStreamBuffer* pMsg);
    // 0x89C3A0 [0xB30D]: the answer of a whisper block / admit request (the block window, a message).
    void OnWhisperBlockResult(CMsgStreamBuffer* pMsg);
    // 0x89C620 [0xB478]: result 1 the training camp invitations (the honor rank window), 2 an error (29).
    void OnTrainingCampInvitations(CMsgStreamBuffer* pMsg);
    // 0x89B7B0 [0xB483]: the training camp member buffs started / restored / ended (interface message 8).
    void OnTrainingCampMemberBuffs(CMsgStreamBuffer* pMsg);
    // 0x8999B0 [0x3122]: the fatigue-system play time (interface message 9, the under menu bar mode).
    void OnFatigueTime(CMsgStreamBuffer* pMsg);
    // 0x89F860 [0x34D2]: the battle arena (join guidance, set up, start, end, result, alarms).
    void OnBattleArena(CMsgStreamBuffer* pMsg);
    // 0x89C940 (stdcall): the extended arena notices of 0x34D2 kind 0xFF (results, errors, scores, flags).
    static void OnBattleArenaExtended(BYTE byCode, CMsgStreamBuffer* pMsg);
    // 0x899E60 [0x325D]: the duration of an own COS's timed effect.
    void OnCosTimedEffectDuration(CMsgStreamBuffer* pMsg);
    // 0x899F40 [0x34AA]: result 1 an avatar item with a new magic option, 2 an error (32).
    void OnItemGranted(CMsgStreamBuffer* pMsg);
    // 0x89A0D0 [0x325F]: a timed item parameter starts.
    void OnItemParamTimerStarted(CMsgStreamBuffer* pMsg);
    // 0x89A1A0 [0x3261]: a timed item parameter ends.
    void OnItemParamTimerEnded(CMsgStreamBuffer* pMsg);
    // 0x89A250 [0x34BE]: the server date re-bases the server clock.
    void OnServerDate(CMsgStreamBuffer* pMsg);
    // 0x89A310 [0xB4DF]: kind 0 the two reputation entries (the reputation window opens), 1 a notice.
    void OnReputationInfo(CMsgStreamBuffer* pMsg);
    // 0x89DBF0 [0x34F2]: the server event missions: progress (the event window), a cleared mission's
    // line and reward (an experience reward runs as special state 12), start / end, the running
    // rewards after a login.
    void OnServerEventMission(CMsgStreamBuffer* pMsg);
    // 0x89A4C0 [0xB4E0]: the values of the two reputation entries.
    void OnReputationValues(CMsgStreamBuffer* pMsg);
    // 0x89A590 [0xB519]: result 1 the party members a summon reaches (the summon window), else an error (13).
    void OnPartySummonUsers(CMsgStreamBuffer* pMsg);
    // 0x89F010 [0x751A]: a party member's summon call.
    void OnPartySummonRequest(CMsgStreamBuffer* pMsg);
    // 0x89B660 [0xB15F]: result 1 a counted skill state was used; result 2 goes on as the answer 0xB04C.
    void OnSkillStateUsed(CMsgStreamBuffer* pMsg);
    // 0x8986C0 [0x3C81]: the training camp data (the apprenticeship panel follows).
    void OnTrainingCampData(CMsgStreamBuffer* pMsg);
    // 0x899630 [0xB470]: result 1 the training camp was opened, 2 an error (29).
    void OnTrainingCampOpened(CMsgStreamBuffer* pMsg);
    // 0x89BAE0 [0x3C87]: the minutes of a training camp honor buff (interface message 8).
    void OnTrainingCampHonorBuff(CMsgStreamBuffer* pMsg);
    // 0x89BCC0 [0x3C82]: the own training camp buff started / saved / ended (interface message 7).
    void OnTrainingCampBuff(CMsgStreamBuffer* pMsg);
    // 0x89BF00 [0x3C86]: the minutes of the own training camp buff.
    void OnTrainingCampBuffTime(CMsgStreamBuffer* pMsg);
    // 0x8A2110 [0x3C80]: a training camp event: 1 dissolved, 2 a member joined, 3 a member left / was
    // expelled, 4 a member graduated, 5 a member update (CIFApprenticeShip::OnMemberUpdate), 7 the notice
    // changed, 10 the own camp joined (or an error, 29), 12 the honor level, 13 a member's values.
    void OnTrainingCampEvent(CMsgStreamBuffer* pMsg);

public:
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type m_hashHandlers;  // +0x20 opcode -> handler
    CMsgStreamBuffer* m_pChunkStream;               // +0x48 the multi-message transfers (owned)
    DWORD             m_dw4C;                       // +0x4C (not set by the constructor)

private:
    CNetProcessThird(const CNetProcessThird&);              // not defined
    CNetProcessThird& operator=(const CNetProcessThird&);   // not defined
};

C_ASSERT(offsetof(CNetProcessThird, m_hashHandlers) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(offsetof(CNetProcessThird, m_pChunkStream) == (sizeof(void*) == 8 ? 120 : 0x48));
C_ASSERT(sizeof(CNetProcessThird) == (sizeof(void*) == 8 ? 136 : 0x50));

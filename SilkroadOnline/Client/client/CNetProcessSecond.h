#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LHashMap
#include "CObjChild.h"

class CMsgStreamBuffer;

// CNetProcessSecond (RTTI .?AVCNetProcessSecond@@, vftable 0xDDC8DC, 7 slots): the second set of the
// game server's message handlers (gacha, guild storage, guild titles, the stall network, the training
// camp match, ...). CPSMission::OnCreate (0x84C8D0) makes one (MemCacheAlloc 0x50, the constructor
// 0x898600) into CPSMission +0x134; the constructor fills its handler table and registers it with the
// current process, whose DispatchToHandlers offers every message to slot 6. The layout is
// CNetProcessThird's. Base CObjChild at +0 (CObjChild's slots 0 / 1 / 3 / 4 / 5); overridden: slot 2
// (deleting destructor 0x88F610) and slot 6 (the dispatcher 0x894A50).
//
// The original's handlers are __stdcall functions of the message (the table holds plain function
// pointers; the dispatcher calls them with this in ECX, which they ignore); here they are members.
class CNetProcessSecond : public CObjChild
{
public:
    // A message handler (the table value; __thiscall, the message on the stack).
    typedef void (CNetProcessSecond::*PFN_PACKET_HANDLER)(CMsgStreamBuffer* pMsg);

    // 0x898600: the handler table (RegisterPacketHandlers), the registration with the current process,
    // an empty chunk stream (operator new 0x1C).
    CNetProcessSecond();
    // 0x88F370 (deleting 0x88F610, slot 2): unregistered from the current process; the chunk stream is
    // deleted.
    virtual ~CNetProcessSecond();

    // 0x894A50 (slot 6, CObjChild's ReturnZeroForArgument): run the handler of the message's id; 0 when
    // there is none.
    virtual int ReturnZeroForArgument(void* pArg);

    // 0x8980E0: the 39 opcode -> handler entries.
    void RegisterPacketHandlers();

    // --- message handlers (opcode in brackets) ---
    // 0x88D160 [0xB251]: result 1 the guild storage closes (the NPC is left); else an error (16).
    void OnGuildStorageClosed(CMsgStreamBuffer* pMsg);
    // 0x88D1D0 [0x3253]: rewind the chunk stream for the guild storage; the guild storage gold.
    void OnGuildStorageBegin(CMsgStreamBuffer* pMsg);
    // 0x88D240: the collected guild storage items (slot count, then the items by slot); the window
    // shows. Without the window the stream is skipped.
    void HandleGuildStorageItemList(CMsgStreamBuffer* pMsg);
    // 0x88D390 [0xB252]: a result; result 2 carries a WORD (dropped).
    void OnResult2SkipWord(CMsgStreamBuffer* pMsg);
    // 0x88D570 [0x30DA]: a delay gauge of kind 1 (the operation id and its seconds).
    void OnDelayGaugeStart(CMsgStreamBuffer* pMsg);
    // 0x88D5C0 [0xB0DB]: result 1 the operation of the kind-1 gauge failed (notice, the gauge removed);
    // else an error (the "not accepted" text).
    void OnDelayGaugeResult(CMsgStreamBuffer* pMsg);
    // 0x88D690 [0xB118]: result 1 the gacha window shows the draw; else the error byte (system message 1).
    void OnGachaDrawResult(CMsgStreamBuffer* pMsg);
    // 0x88D700 [0xB119]: result 2 shows the error read as text of system message 1.
    void OnGachaPlayResult(CMsgStreamBuffer* pMsg);
    // 0x88D750 [0xB258]: result 1 the donated guild points (system message), 2 an error (16).
    void OnGuildPointsDonated(CMsgStreamBuffer* pMsg);
    // 0x88D840 [0x7030]: a guild summon request (the request window opens with its three values).
    void OnGuildSummonRequest(CMsgStreamBuffer* pMsg);
    // 0x88D8C0 [0xB030]: result 2 carries an error (system message 16).
    void OnResult2Error16(CMsgStreamBuffer* pMsg);
    // 0x88D910 [0xB031]: result 1 the summon wait gauge (kind 2), 2 an error (1); the request window
    // closes.
    void OnGuildSummonResult(CMsgStreamBuffer* pMsg);
    // 0x88D9C0 [0xB259]: result 1 the guild soldier abilities (the NPC talk menu again), 2 an error (16).
    void OnGuildSoldierAbilities(CMsgStreamBuffer* pMsg);
    // 0x88DA80 [0xB25A]: a result; an error is shown as system message 1.
    void OnResultError1(CMsgStreamBuffer* pMsg);
    // 0x88DAD0 [0x320C]: the reuse delays of timed actions: 7 the chat delay, 12 an item delay, 2 the
    // error delays (4 / 3 / 11 / 5).
    void OnReuseDelayInfo(CMsgStreamBuffer* pMsg);
    // 0x88DCA0 [0xB461]: the stall network search answer: result 1 one page of entries (the page
    // control and the rows of the window), else an error (system message 10).
    void OnStallNetworkSearchResult(CMsgStreamBuffer* pMsg);
    // 0x88DEC0 [0xB463]: the stall network purchase answer: result 1 the bought entry, else an error
    // (10, or 27 for the stall errors 1 .. 5); the event word window re-reads the inventory.
    void OnStallNetworkBuyResult(CMsgStreamBuffer* pMsg);
    // 0x88DF60 [0xB462]: a byte, dropped.
    void OnSkipByte(CMsgStreamBuffer* pMsg);
    // 0x88DF80 [0xB47C]: result 1 a mentor match registration deleted (the own one, from the page, or the
    // page requested again); the window follows; else an error (29).
    void OnMentorMatchDeleted(CMsgStreamBuffer* pMsg);
    // 0x88E090 [0x3077]: the remaining cool downs of items and skills.
    void OnCooldownList(CMsgStreamBuffer* pMsg);
    // 0x88E1C0 [0xB05D]: result 2 carries an error (system message 31).
    void OnResult2Error31(CMsgStreamBuffer* pMsg);
    // 0x88E210 [0xB4D4]: the trade quotations (the trade information window).
    void OnTradeQuotations(CMsgStreamBuffer* pMsg);
    // 0x88E690 [0x3254]: read the collected guild storage items (0x88D240).
    void OnGuildStorageEnd(CMsgStreamBuffer* pMsg);
    // 0x88EB10 [0x3255]: append the message to the chunk stream.
    void OnAppendChunk(CMsgStreamBuffer* pMsg);
    // 0x88F630 [0xB250]: result 1 the guild storage opens (with the inventory); else an error (the
    // storage in use names its user) and the NPC is left.
    void OnGuildStorageOpened(CMsgStreamBuffer* pMsg);
    // 0x88F880 [0x3120]: a gacha prize announcement (item name and count).
    void OnGachaAnnounce(CMsgStreamBuffer* pMsg);
    // 0x88F9E0 [0xB256]: result 1 a guild member's new nickname (message box; the own character's
    // title), 2 an error (16).
    void OnGuildNickNameGranted(CMsgStreamBuffer* pMsg);
    // 0x88FD00 [0xB0FF]: result 1 a guild member's fortress position (message box; the own character's
    // title), else an error (16).
    void OnFortressPositionGranted(CMsgStreamBuffer* pMsg);
    // 0x890210 [0x3103]: a user's fortress position (its title and the guild member's).
    void OnFortressPositionChanged(CMsgStreamBuffer* pMsg);
    // 0x8905D0 [0x3256]: a user's guild nickname (its title and the guild member's).
    void OnGuildNickNameChanged(CMsgStreamBuffer* pMsg);
    // 0x8907F0 [0xB47A] / 0x890960 [0xB47B]: result 1 the own mentor match registration registered /
    // modified (the window follows, a notice); else an error (29).
    void OnMentorMatchRegistered(CMsgStreamBuffer* pMsg);
    void OnMentorMatchModified(CMsgStreamBuffer* pMsg);
    // 0x890AB0 [0xB47D]: result 1 one page of the mentor match list (the own registration kept apart);
    // else an error (29).
    void OnMentorMatchList(CMsgStreamBuffer* pMsg);
    // 0x890FA0 [0x747E]: a training camp join request (a message box of type 14).
    void OnMentorMatchJoinRequest(CMsgStreamBuffer* pMsg);
    // 0x891080 [0x34D5]: the safe trade state (progress notice / the count error).
    void OnSafeTradeState(CMsgStreamBuffer* pMsg);
    // 0x891250 [0xB516] (stdcall): the free-PVP cape answer: result 1 a character's new cape (the own one
    // also drives the cape window, the action icon and the timers), 2 an error (the cape window reset).
    void OnFreePvpCapeAnswer(CMsgStreamBuffer* pMsg);
    // 0x892C50 [0xB47E]: the answer to the own join request (complete / refused / no reply, or an
    // error 29); the join progress closes.
    void OnMentorMatchJoinAnswer(CMsgStreamBuffer* pMsg);
    // 0x895530 [0xB30C]: the guild letter answer: result 1 the recipient list (none: sent), 2 an error
    // (20); the letter buttons follow.
    void OnGuildLetterSent(CMsgStreamBuffer* pMsg);
    // 0x895810 [0x3257]: a guild (1) or union (2) emblem revision.
    void OnGuildEmblemChanged(CMsgStreamBuffer* pMsg);
    // 0x895BB0 [0x385F] (stdcall): the fortress war notifications: the fortress list and owners, the war
    // begin / end and its countdowns, conquests, structure states, war applications, battle ranks, the
    // siege guilds, the PK penalty values, the rewards, the fortress dungeon and the tax / application
    // periods (debug lines with the settings' debug option).
    void OnFortressWarNotify(CMsgStreamBuffer* pMsg);

public:
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type m_hashHandlers;  // +0x20 opcode -> handler
    CMsgStreamBuffer* m_pChunkStream;               // +0x48 the multi-message transfers (owned)
    DWORD             m_dw4C;                       // +0x4C (not set by the constructor)

private:
    CNetProcessSecond(const CNetProcessSecond&);              // not defined
    CNetProcessSecond& operator=(const CNetProcessSecond&);   // not defined
};

C_ASSERT(offsetof(CNetProcessSecond, m_hashHandlers) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(offsetof(CNetProcessSecond, m_pChunkStream) == (sizeof(void*) == 8 ? 120 : 0x48));
C_ASSERT(sizeof(CNetProcessSecond) == (sizeof(void*) == 8 ? 136 : 0x50));

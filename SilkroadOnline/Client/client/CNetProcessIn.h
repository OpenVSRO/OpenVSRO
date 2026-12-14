#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LHashMap / LList / LString
#include "CGObj.h"
#include "SNetObjectList.h"
#include "SUIEventInfo.h"
#include "NavMesh_new/RegionID.h"   // NavPlace

class CMsgStreamBuffer;
struct SCameraData;
struct SCOSInfo;
struct SItemOperation;
class CIFStoreForPackage;
class CSOItem;

// CNetProcessIn (RTTI .?AVCNetProcessIn@@, vftable 0xDD9550, 7 slots; sources NetProcessIn*.cpp of
// D:\vss-od\Silkroad\Client\client: NetProcessInObject.cpp, NetProcessInInner.cpp, NetProcessInInterface.cpp,
// NetProcessInNavAndSkill.cpp): the game server's message handlers. CPSMission::OnCreate (0x84C8D0) makes
// one (operator new 352, the constructor 0x871800), fills its handler table (RegisterPacketHandlers) and
// hands every message it does not handle itself to Dispatch. Base CGObj at +0; only slot 2 is overridden
// (deleting destructor 0x86F5E0), slots 0 / 1 are CGObj's.
//
// A transfer split over several messages (the own character, the storage, the guild, ...) is collected in
// m_pChunkStream: a "begin" opcode rewinds it, "data" opcodes append to it and an "end" opcode reads it.
// The group spawns (0x3017 / 0x3019 / 0x3018) collect into a stream of m_lstObjectLists instead.
class CNetProcessIn : public CGObj
{
public:
    // A message handler (the table value; __thiscall, the message on the stack).
    typedef void (CNetProcessIn::*PFN_PACKET_HANDLER)(CMsgStreamBuffer* pMsg);

    // 0x871800: the empty handler table, no object lists, an empty chunk stream (operator new 0x1C) and
    // the UI event state reset.
    CNetProcessIn();
    // 0x86F270 (deleting 0x86F5E0, slot 2): the object lists and the chunk stream are deleted.
    virtual ~CNetProcessIn();

    // 0x86FBB0: the 219 opcode -> handler entries of the game server's messages.
    void RegisterPacketHandlers();
    // 0x84C860: run the handler of wOpcode with pMsg; FALSE when there is none.
    BOOL Dispatch(WORD wOpcode, CMsgStreamBuffer* pMsg);

    // --- the group spawn lists (NetProcessInObject.cpp) ---
    // 0x8ABF60: the stream of the list wServer, or NULL.
    CMsgStreamBuffer* FindObjList(WORD wServer);
    // 0x8ABFA0: a new list wServer (asserts there is none yet) with an empty stream (message id 0x3019).
    CMsgStreamBuffer* CreateObjList(WORD wServer);
    // 0x8AC340: delete the list wServer and its stream (asserts it exists).
    void RemoveObjList(WORD wServer);
    // 0x8AC070: delete every list and its stream (marked fully read first, so the stream does not assert).
    void ClearObjectLists();
    // 0x8A6D20: the records of a collected group: a kind byte (1 spawn, 2 despawn; 0 asserts) and a count.
    void ProcessObjectList(CMsgStreamBuffer* pList);
    // 0x8A6BD0 (cdecl): one spawn record: the object of the ref id (-1: a skill object, -2: none of
    // its own) reads its spawn data; a single spawn (bSingle) also reads the spawn type, a group spawn marks
    // the object as newly spawned.
    static void SpawnObject(CMsgStreamBuffer* pMsg, int bSingle);
    // 0x8AB590 (stdcall): run the quest script "script\q_script\<strName>.txt" (lower case) of the media
    // pack in a new CGScript window over the current process, after the running scripts are removed.
    // FALSE for an empty name or a script that does not run.
    static BOOL LoadQuestScript(const LString& strName);
    // (inline in the result handlers): read the result byte; unless it is 1 (done) read a WORD text id
    // and show it as a system message of nType.
    static void ShowResultError(CMsgStreamBuffer* pMsg, int nType);
    // 0x8839E0 (called by the mission process): the "network is off" message box (MSGBOX_NETOFF).
    static void ShowNetOffMessage();

    // --- message handlers (opcode in brackets) ---
    // nullsub_6 / nullsub_7 / nullsub_8 [0x0FFD, 0x30A6, 0x3076]: ignored.
    void OnIgnore(CMsgStreamBuffer* pMsg);
    // 0x86D550 [0x300A]: leave the game (CGInterface::LeaveGame).
    void OnLeaveGame(CMsgStreamBuffer* pMsg);
    // 0x86DAB0 [0x3055]: the client is reset to the region of the message: interaction and interface
    // windows closed, the loading screen of the region, the object lists and the chunk stream emptied.
    void OnResetClient(CMsgStreamBuffer* pMsg);
    // 0x86E100 [0x34B5]: answer the reset request (0x34B6), then OnResetClient.
    void OnResetClientRequest(CMsgStreamBuffer* pMsg);
    // 0x872010 [0x302D]: the chat input waits the seconds of the message.
    void OnChatCooldown(CMsgStreamBuffer* pMsg);
    // 0x872500 [0xB0B4]: the stall purchase answer: result 1 the bought row is shown, 2 an error (message 10).
    void OnStallBuyResult(CMsgStreamBuffer* pMsg);
    // 0x8726E0 [0x30CF]: a DWORD and a byte, dropped.
    void OnSkipDwordByte(CMsgStreamBuffer* pMsg);
    // 0x872710 [0x3011]: the interface byte +0x648.
    void OnInterfaceByte648(CMsgStreamBuffer* pMsg);
    // 0x872740 [0x3058]: a health change of a character for its running skill actions.
    void OnHealthChange(CMsgStreamBuffer* pMsg);
    // 0x8727A0 [0xB05B]: result 1 shows the transition-cancel text; 2 an error code (dropped).
    void OnTransitionCancelResult(CMsgStreamBuffer* pMsg);
    // 0x87FCD0 [0x34B3]: rewind the chunk stream for the guild information.
    void OnGuildInfoBegin(CMsgStreamBuffer* pMsg);
    // 0x880010 [0xB060]: the party creation answer: result 1 the party number, 2 an error (message 2).
    void OnCreatePartyAck(CMsgStreamBuffer* pMsg);
    // 0x8800B0 [0xB062]: the party invitation answer: result 2 an error (message 2).
    void OnInvitePartyMemberAck(CMsgStreamBuffer* pMsg);
    // 0x880120 [0xB067]: the party join answer: result 1 the party number, 2 an error (0x2C10 closes the
    // invitation box).
    void OnJoinPartyAck(CMsgStreamBuffer* pMsg);
    // 0x880330 [0xB081]: the exchange answer: result 1 the partner (the exchange window opens), 2 an error.
    void OnExchangeStarted(CMsgStreamBuffer* pMsg);
    // 0x88AA60 [0x3080]: a question from another player (kind byte + sender id): an exchange, a party
    // invitation (refused at once when the options say so), a resurrection, a guild / union invitation,
    // a quest instance, a rebirth mutation, a training camp join request, or a guild war request.
    void OnQuestionRequest(CMsgStreamBuffer* pMsg);
    // 0x86DBD0 [0xB006]: result 1 the pending action is cancelled (the action state refreshed), 2 an
    // error (system message type 15).
    void OnActionCancelAck(CMsgStreamBuffer* pMsg);
    // 0x86DB40 [0xB005]: result 1 the logout countdown starts (seconds, mode); 2 an error (15).
    void OnLogoutCountdown(CMsgStreamBuffer* pMsg);
    // 0x86E5B0 [0x3405]: a GM chat (0) / trade (1) block until the packed end time (notice + message 5).
    void OnGmPunishment(CMsgStreamBuffer* pMsg);
    // 0x872810 [0xB155, 0x3156]: the disjointing / dismantling / manufacturing answer: result 1 with
    // kind 2 (a byte and the answered quantity) or another kind starts the pane's effect, kind 1 the
    // compound was cancelled; 2 an error (system message 23, the pane's fail effect).
    void OnAlchemyCompoundAnswer(CMsgStreamBuffer* pMsg);
    // 0x872940 [0xB157]: the strengthening start answer: 1 the pane's effect starts, 2 an error (23).
    void OnAlchemyReinforceAnswer(CMsgStreamBuffer* pMsg);
    // 0x8729E0 [0xB150]: the reinforcement answer: the item of the slot again, the result to the alchemy
    // pane (or the system messages); kind 1 the compound cancelled; 2 an error (18).
    void OnReinforceResult(CMsgStreamBuffer* pMsg);
    // 0x872CD0 [0xB151]: the elixir / magic option answer, as OnReinforceResult (the stat changes shown).
    void OnElixirResult(CMsgStreamBuffer* pMsg);
    // 0x872FA0 [0xB16A]: the socket answer: the item of the slot again, the socket page told; 2 an error (33).
    void OnSocketResult(CMsgStreamBuffer* pMsg);
    // 0x873140 [0x3078]: the remaining time of a timed avatar item (equipment, else inventory).
    void OnItemRemainTime(CMsgStreamBuffer* pMsg);
    // 0x8735D0 [0x305C]: a character used an item: its use effect (item effect table, the built-in
    // scroll / potion / cure effects, the effect named like the item, or a particle object).
    void OnItemUseEffect(CMsgStreamBuffer* pMsg);
    // 0x873990 [0x3068]: a party member (or the own character) picked up gold or an item: a system message.
    void OnPartyItemPickedUp(CMsgStreamBuffer* pMsg);
    // 0x8743A0 [0xB010]: the answer to a GM command (notice, object counts, move / recall, siege manager,
    // trigger action) on the system messages or the console.
    void OnGmCommandResult(CMsgStreamBuffer* pMsg);
    // 0x87A7B0 [0xB04C]: the answer to the own item use: the reuse delays of the item kind, casting
    // gauges, special item windows / sounds; the inventory slot shows the count left (or is emptied).
    void OnItemUseResult(CMsgStreamBuffer* pMsg);
    // 0x87F370 [0xB034] (stdcall): the item move answer: result 1 the move (SItemOperation::Read) into
    // the slot windows, the purchases slot by slot, the item amounts, the buy-back list; 2 an error (1).
    void OnItemMoveResult(CMsgStreamBuffer* pMsg);
    // 0x874EA0 [0x300C]: the game notices by sub kind (unique monsters appear / killed, event badges, the
    // tomb teleport, the Roc quest, the Egypt shrines and their unions, server text keys) on the system
    // messages and / or the notice window; an unknown kind shows system message 17.
    void OnGameNotify(CMsgStreamBuffer* pMsg);
    // 0x876810 (stdcall, no this): the chat line *pText of *pSender in the chat of byChatType (1 all,
    // 2 whisper, 3 GM, 4 party, 5 guild, 6 global, 7 notice, 9 stall, 10 ask, 11 union, 13 text key,
    // 16 training camp): blocked senders dropped, backslash-n pairs / line feeds removed, the type's colour and
    // label; the speaking character (dwGid, else the one named *pSender) shows it as a bubble.
    // bOwn: the local player's own line (never blocked; a whisper is "to" instead of "from").
    static void ShowChatMessage(BYTE byChatType, const LWString* pSender, DWORD dwGid, const LWString* pText,
                                BYTE bOwn);
    // 0x877340 [0xB025]: the answer to the own chat line: result 1 it is shown, 2 an error (system message).
    void OnChatAnswer(CMsgStreamBuffer* pMsg);
    // 0x877810 [0x3026]: a chat line of another character (or a text key, 13), shown unless it is the
    // local player's own.
    void OnChatMessage(CMsgStreamBuffer* pMsg);
    // 0x872590 [0xB0C5]: the answer to a COS command: dismiss (2) / pick up (8) results and errors (12).
    void OnCosCommandResult(CMsgStreamBuffer* pMsg);
    // 0x871D50 [0x34B1]: the status message packet (the flag war status, HandleFlagWarStatusPacket 0x4F8890).
    void OnStatusMessage(CMsgStreamBuffer* pMsg);
    // 0x87FCB0 [0x3086]: the own exchange offer is locked.
    void OnExchangeSelfLocked(CMsgStreamBuffer* pMsg);
    // 0x87FD00 [0x3102]: the alliance guilds: the alliance window and the guild name colours follow, the
    // local player takes the guild again.
    void OnAllianceGuilds(CMsgStreamBuffer* pMsg);
    // 0x87FD90 [0x3109]: the hostile guilds: the guild war window and every name colour follow.
    void OnHostileGuilds(CMsgStreamBuffer* pMsg);
    // 0x87FDD0 [0x3305]: the friend list again (the friend window rebuilds its rows).
    void OnFriendList(CMsgStreamBuffer* pMsg);
    // 0x87FE00 [0x3204]: the skill withdrawal with the all-potion item (ITEM_QSP_ALL_POTION_1_01): the
    // NPC window hides and the withdrawal window (type 2) opens. The message carries nothing read.
    void OnSkillWithdrawalPotion(CMsgStreamBuffer* pMsg);
    // 0x87FFD0 [0xB0C0]: result 2 carries an error code (dropped); nothing is shown.
    void OnResultSkipError(CMsgStreamBuffer* pMsg);
    // 0x872040 [0xB0B1]: the own stall opened (its chat greets the local player, the window shows) or an
    // error.
    void OnStallOpenResult(CMsgStreamBuffer* pMsg);
    // 0x8720F0 [0xB0B2]: the own stall closed (the window closes, the stance ends) or an error.
    void OnStallCloseResult(CMsgStreamBuffer* pMsg);
    // 0x8721B0 [0x30B9]: the stall of a player closed (the stall window when it shows that stall).
    void OnStallClosed(CMsgStreamBuffer* pMsg);
    // 0x872450 [0xB0B5]: the local player left a stall, or an error; the stall window closes.
    void OnStallLeaveResult(CMsgStreamBuffer* pMsg);
    // 0x873C10 [0x30B8]: a player opened a stall: its title, the stall stance and model.
    void OnStallOpened(CMsgStreamBuffer* pMsg);
    // 0x873D60 [0x30BB]: a stall was renamed: the owner's title label, the stall window's title.
    void OnStallRenamed(CMsgStreamBuffer* pMsg);
    // 0x873FF0 [0xB0B3]: the local player entered a stall: its owner, message, rows and visitors (the
    // window opens; without it the stall is left again); 2 an error (10).
    void OnStallEntered(CMsgStreamBuffer* pMsg);
    // 0x878B40 [0xB05E]: the fortress answer (m_uiEventInfo): the tax manager, the business and war
    // application windows, the structures, the item forge, the guild introduction, the GP history, the
    // fortress buff / dungeon; result 2 an error (30).
    void OnFortressAnswer(CMsgStreamBuffer* pMsg);
    // 0x878230 [0xB0BA]: the stall update answer: a row price, the rows again, the trading state (and the
    // network registration), the message; 2 an error (10).
    void OnStallUpdateResult(CMsgStreamBuffer* pMsg);
    // 0x87A260 [0x30B7]: a stall event: a visitor left / entered, an item sold (also over the network:
    // the fee), then the rows again; an emptied own stall is closed.
    void OnStallEvent(CMsgStreamBuffer* pMsg);
    // 0x872290 (stdcall): the stall rows again from the message (0xFF ends); the own stall disables the
    // inventory slots of its items.
    static void ReadStallItems(CMsgStreamBuffer* pMsg);
    // 0x8803F0 [0x3085]: another user opened an exchange with the own character (the window opens).
    void OnExchangeRequested(CMsgStreamBuffer* pMsg);
    // 0x880430 [0xB082]: result 1 the exchange partner locked his offer; 2 an error (system message 1).
    void OnExchangePartnerLocked(CMsgStreamBuffer* pMsg);
    // 0x8804A0 [0xB083]: the exchange is confirmed; result 1 disables the confirm button, 2 an error.
    void OnExchangeConfirmed(CMsgStreamBuffer* pMsg);
    // 0x880520 [0xB084]: result 1 closes the exchange window; 2 an error.
    void OnExchangeClosed(CMsgStreamBuffer* pMsg);
    // 0x880590 [0x3089]: an item (1) or the gold (2) of the own exchange offer.
    void OnExchangeOwnOffer(CMsgStreamBuffer* pMsg);
    // 0x8806B0 [0x308C]: the item list of one side of the exchange (the own list locks its inventory slots).
    void OnExchangeItems(CMsgStreamBuffer* pMsg);
    // 0x880840 [0x3088]: the exchange failed: an open exchange is cancelled, the window and the exchange /
    // party boxes close, the error and the failure notice are shown.
    void OnExchangeFailed(CMsgStreamBuffer* pMsg);
    // 0x88BB50 [0x3087]: the exchange completed: the partner's items come into the inventory, the own
    // given items leave it (shortcuts and event word letters follow); the window closes with the end
    // message and notice.
    void OnExchangeCompleted(CMsgStreamBuffer* pMsg);
    // 0x880970 [0x30E8]: the own COS grade (stored in the local player, shown in the COS inventory).
    void OnCosGrade(CMsgStreamBuffer* pMsg);
    // 0x8809D0 [0xB05A]: result 2 carries an error (system message 13).
    void OnResult2Error13(CMsgStreamBuffer* pMsg);
    // 0x880A70 [0xB03F]: a result; an error is shown as system message 13.
    void OnResultError13(CMsgStreamBuffer* pMsg);
    // 0x880AC0 [0xB050]: result 1 a stat point was spent (the character window is refreshed).
    void OnStatPointUsed(CMsgStreamBuffer* pMsg);
    // 0x880B10 [0xB051]: result 1 one stat point less (the character window is refreshed).
    void OnStatPointReturned(CMsgStreamBuffer* pMsg);
    // 0x880B60 [0xB074]: the interface action lock mode (+0x620); below 2 the action flag is cleared;
    // result 3 shows an error (system message 25).
    void OnActionLockMode(CMsgStreamBuffer* pMsg);
    // 0x880BE0 [0xB0A1]: result 1 a skill was learned (the skill window's list, the quick bar), 2 an
    // error (system message 5).
    void OnSkillLearned(CMsgStreamBuffer* pMsg);
    // 0x880CC0 [0xB0A2]: result 1 a mastery level (the skill window's list), 2 an error (7).
    void OnMasteryLevelUp(CMsgStreamBuffer* pMsg);
    // 0x880DB0 [0xB202]: result 1 a skill level was withdrawn (the skill window's list, the quick bar),
    // 2 an error (8).
    void OnSkillWithdrawn(CMsgStreamBuffer* pMsg);
    // 0x880E90 [0xB203]: result 1 a mastery level after a withdrawal, 2 an error (8).
    void OnMasteryWithdrawn(CMsgStreamBuffer* pMsg);
    // 0x880F80 [0x303D]: the own character's derived stats (max HP / MP, strength, intellect, ...).
    void OnDerivedStats(CMsgStreamBuffer* pMsg);
    // 0x881090 [0x30CD]: the PK penalty seconds (GM accounts also see them).
    void OnPkPenaltyPoint(CMsgStreamBuffer* pMsg);
    // 0x881100 [0x30CE]: the daily PK count.
    void OnDailyPkCount(CMsgStreamBuffer* pMsg);
    // 0x881170 [0x30D3]: the total PK count (PK level).
    void OnTotalPkCount(CMsgStreamBuffer* pMsg);
    // 0x8811E0 [0x30D6]: a quest state of the own character (CICPlayer::UpdateQuestState, added).
    void OnQuestStateChanged(CMsgStreamBuffer* pMsg);
    // 0x8812B0 [0x30D5]: a quest of the own character: 1 added, 2 changed, 3 / 4 removed.
    void OnQuestUpdate(CMsgStreamBuffer* pMsg);
    // 0x881280 [0x30D7]: a quest is removed from the own character.
    void OnQuestRemoved(CMsgStreamBuffer* pMsg);
    // 0x881450 [0xB0D8]: result 1 a quest started (snd_quest).
    void OnQuestStarted(CMsgStreamBuffer* pMsg);
    // 0x8814B0 [0xB0D9]: the quest abort answer: error 4 / 5 shows its text.
    void OnQuestAbortResult(CMsgStreamBuffer* pMsg);
    // 0x881570 [0xB515]: the quest reward answer: error 2 shows its text.
    void OnQuestRewardResult(CMsgStreamBuffer* pMsg);
    // 0x881600 [0x30E0]: the market prices of the specialty goods (the specialty store window).
    void OnSpecialtyPrices(CMsgStreamBuffer* pMsg);
    // 0x881670 [0x30EB]: a DWORD, dropped.
    void OnSkipDword(CMsgStreamBuffer* pMsg);
    // 0x881740 [0xB0E6]: result 1 the previous job values (the window opens), 2 an error (system message 24).
    void OnPrevJobInfo(CMsgStreamBuffer* pMsg);
    // 0x881820 [0xB0F1]: result 1 the NPC talk menu again; 2 an error (system message 16).
    void OnGuildNpcMenuResult(CMsgStreamBuffer* pMsg);
    // 0x881890 [0xB0F8]: result 1 the guild data re-read (windows refreshed), 2 an error (0x4C10 closes the box).
    void OnGuildDataRefresh(CMsgStreamBuffer* pMsg);
    // 0x881950 [0xB0F3]: result 2 clears the interface wait flag (+0x509) and shows the error (message 16).
    void OnResult2Error16ClearWait(CMsgStreamBuffer* pMsg);
    // 0x8819B0 [0x3100]: a user's guild data is released.
    void OnGuildDataReleased(CMsgStreamBuffer* pMsg);
    // 0x8819E0 [0xB0F2], 0x881BD0 [0xB0FA] (two copies): result 1 the NPC talk menu again (when the NPC
    // window and its talk exist); 2 an error (system message 16).
    void OnGuildNpcMenuResultChecked(CMsgStreamBuffer* pMsg);
    // 0x881A70 [0xB0F9]: result 1 the guild notice was updated (notice text); 2 an error.
    void OnGuildNoticeUpdated(CMsgStreamBuffer* pMsg);
    // 0x881AE0 [0xB0F6]: result 1 the donated guild points (system message), 2 an error (16).
    void OnGuildPointsDonated(CMsgStreamBuffer* pMsg);
    // 0x881D00 [0xB106]: result 1 the vote result (the guild master election window); 2 an error (21).
    void OnGuildVoteResult(CMsgStreamBuffer* pMsg);
    // 0x881D80 [0xB107]: result 2 carries an error (system message 21).
    void OnResult2Error21(CMsgStreamBuffer* pMsg);
    // 0x881EC0 [0xB110]: result 2 an error (16); the hostile guild window's flag +0x78C is cleared.
    void OnHostileGuildResult(CMsgStreamBuffer* pMsg);
    // 0x881F30 [0xB112]: result 2 carries an error (system message 16).
    void OnResult2Error16(CMsgStreamBuffer* pMsg);
    // 0x881FD0 [0xB304]: result 1 a DWORD (dropped), 2 an error (system message 19).
    void OnResultDwordError19(CMsgStreamBuffer* pMsg);
    // 0x882030 [0xB30B]: result 1 the letter list (the letter window is rebuilt); 2 an error (20).
    void OnLetterList(CMsgStreamBuffer* pMsg);
    // 0x8820B0 [0xB309]: result 1 the letter was sent (notice), 2 an error (20); the letter buttons follow.
    void OnLetterSent(CMsgStreamBuffer* pMsg);
    // 0x882130 [0xB30A]: result 1 a stored letter was removed (the list is rebuilt), 2 an error (20).
    void OnLetterDeleted(CMsgStreamBuffer* pMsg);
    // 0x8821C0 [0xB0ED]: the Christmas event answer: the NPC talk shows its text.
    void OnXmasEventResult(CMsgStreamBuffer* pMsg);
    // 0x882280 [0x3201]: the equipment window's slot 7 value.
    void OnEquipmentSlot7(CMsgStreamBuffer* pMsg);
    // 0x882DE0 [0x3153]: the three interface values at +0x4AC.
    void OnInterfaceValues4AC(CMsgStreamBuffer* pMsg);
    // 0x882E50 [0x3154]: a silk purchase / transfer result (system message of its kind; 0xFF a failure).
    void OnSilkResult(CMsgStreamBuffer* pMsg);
    // 0x8832A0 [0x0FFC]: the client network's server notice as a system message (the message is skipped).
    void OnServerNotice(CMsgStreamBuffer* pMsg);
    // 0x881690 [0xB0EA]: result 1 the controller flags (QWORD) and the local player value of its highest bit.
    void OnControllerFlags(CMsgStreamBuffer* pMsg);
    // 0x8830F0 [0xB0E5]: result 1 the job donation (kind 0 the NPC talk outcome, 1 done: notice); 2 an error (24).
    void OnJobDonationResult(CMsgStreamBuffer* pMsg);
    // 0x883520 [0xB059]: result 1 the rebirth point was set (a message and a notice).
    void OnRebirthPointSet(CMsgStreamBuffer* pMsg);
    // 0x883B10 [0x30E7]: too far from the trade cart (1) / the quest monster (2): a notice and a message.
    void OnTooFarError(CMsgStreamBuffer* pMsg);
    // 0x884A30 [0x30EC]: the text of a quest talk key as a notice (a key repeated while NPC talk windows
    // are open is shown once); SN_TALK_COMMON_END plays the quest-end sound.
    void OnQuestTalkNotice(CMsgStreamBuffer* pMsg);
    // 0x884CA0 [0x3514]: the NPC window hides and the quest reward window (NIF 188) shows the rewards.
    void OnQuestRewardWindow(CMsgStreamBuffer* pMsg);
    // 0x884DD0 [0x30E6]: the new job level / experience of the local player with its notices.
    void OnJobExpUpdate(CMsgStreamBuffer* pMsg);
    // 0x885920 [0x7110]: a guild war request: the request window (59) shows it (also run by 0x88AA60).
    void OnGuildWarRequest(CMsgStreamBuffer* pMsg);
    // 0x885C20 [0xB501]: result 1 the guild point history (window 186 re-filled), 2 an error (16).
    void OnGuildPointHistory(CMsgStreamBuffer* pMsg);
    // 0x885E50 [0xB302]: result 2 a friend request error (19) or the answer (refused / cancelled).
    void OnFriendRequestResult(CMsgStreamBuffer* pMsg);
    // 0x886000 [0x7302]: another user asks to become a friend (message box 35; the friend window waits).
    void OnFriendRequestReceived(CMsgStreamBuffer* pMsg);
    // 0x886170 [0xB308]: result 1 the text of a stored letter (the letter window opens it), 2 an error (20).
    void OnLetterText(CMsgStreamBuffer* pMsg);
    // 0x8867A0 [0x34BA]: an event started / ended (the snow event also sets the weather).
    void OnEventState(CMsgStreamBuffer* pMsg);
    // 0x888E30 [0xB046]: result 1 an NPC function opened (locks, the store / storage / gacha / guild
    // storage / magic option / open market windows), 2 an error (13).
    void OnNpcFunctionOpened(CMsgStreamBuffer* pMsg);
    // 0x889370 [0xB0E3]: result 1 the job alias was checked (the alias window) or set (a system line),
    // 2 an error (24).
    void OnJobAliasResult(CMsgStreamBuffer* pMsg);
    // 0x88A130 [0xB0E4]: result 1 the rows of a job ranking (active or contribution; the window opens),
    // 2 an error (24).
    void OnJobRanking(CMsgStreamBuffer* pMsg);
    // 0x889D90 [0x30D4]: the talk of a quest / script (CIF_NPCTalk::SetupTalkMenu).
    void OnQuestTalk(CMsgStreamBuffer* pMsg);
    // 0x8897C0 [0x3908]: a guild master vote started / ended / changed its counts / its time.
    void OnGuildVote(CMsgStreamBuffer* pMsg);
    // 0x8822C0 [0x3041]: kind 2: the equipment cooldown of a user starts / ends (the own free-PVP cape
    // effect, timer and cape choice).
    void OnEquipCooldown(CMsgStreamBuffer* pMsg);
    // 0x8825D0 [0x3042]: the equipment cooldown of a user was cancelled; the own one restores the cape /
    // name effects and the free-PVP cape choice.
    void OnEquipCooldownCancelled(CMsgStreamBuffer* pMsg);
    // 0x883CC0 [0x3065]: the own party: its id, leader and settings, its members.
    void OnPartyInfo(CMsgStreamBuffer* pMsg);
    // 0x883F90 [0xB069] / 0x8840D0 [0xB06A]: result 1 the own party match registration was made /
    // changed, 2 an error (2).
    void OnPartyMatchRegistered(CMsgStreamBuffer* pMsg);
    void OnPartyMatchModified(CMsgStreamBuffer* pMsg);
    // 0x8801E0 [0xB06B]: result 1 the registration dwRegId was deleted (the own one, or one of the page),
    // 2 an error.
    void OnPartyMatchDeleted(CMsgStreamBuffer* pMsg);
    // 0x8841F0 [0xB06C]: result 1 a page of the party-match list (the own registration kept apart), 2 an
    // error.
    void OnPartyMatchList(CMsgStreamBuffer* pMsg);
    // 0x884660 [0x706D]: a player asks to join the own party (party match): the request window (131)
    // opens and shows it.
    void OnPartyMatchJoinRequest(CMsgStreamBuffer* pMsg);
    // 0x8847D0 [0xB06D]: the answer to the own join request (1 accepted, 0 refused, 2 no reply; the
    // auto match asks the next party), or an error; the join progress closes.
    void OnPartyMatchJoinAnswer(CMsgStreamBuffer* pMsg);
    // 0x886B10 [0x3864]: the party changed: disbanded, a member joined / left / changed, a new leader.
    void OnPartyUpdate(CMsgStreamBuffer* pMsg);
    // 0x88A420 [0x30FF]: the guild of a user (name, grant name, crests, siege authority, the guild war
    // set); the own guild window's name.
    void OnUserGuildInfo(CMsgStreamBuffer* pMsg);
    // 0x886310 [0x3B07]: the messenger: a friend added / removed / logged in or out, a letter arrived,
    // an unknown letter.
    void OnMessengerNotice(CMsgStreamBuffer* pMsg);
    // 0x8852C0 [0xB0F0]: result 1 the new guild (data, windows, notice), 2 an error (0x4C3C: the penalty time).
    void OnGuildCreated(CMsgStreamBuffer* pMsg);
    // 0x885550: the collected guild information: the guild data re-read, the guild windows refreshed, the
    // local player's guild / grant name / siege authority set; a pending master release vote shows its notice.
    void ApplyGuildInfoBlock(CMsgStreamBuffer* pMsg);
    // 0x8857B0 [0xB105]: result 1 the master release vote started (message box), 2 an error (0x4C33: a box).
    void OnMasterReleaseVote(CMsgStreamBuffer* pMsg);
    // 0x885AE0 [0xB114]: result 1 the compensation count (NPC talk box), 2 an error (0x4C45: a box).
    void OnGuildWarCompensation(CMsgStreamBuffer* pMsg);
    // 0x886AC0 [0xB04B]: the windows an escape closes are closed; result 2 carries an error (dropped).
    void OnEscapeResult(CMsgStreamBuffer* pMsg);
    // 0x887300 [0x34B4]: read the collected guild information (0x885550).
    void OnGuildInfoEnd(CMsgStreamBuffer* pMsg);
    // 0x887330 [0x38F5] (stdcall): a guild notice: refresh, disbanded, a member joined / left / changed,
    // the alliance (joined / changed / left), granted rights, the guild war (started / end count / ended /
    // kills / values / renamed hostile guild / request answers).
    void OnGuildNotice(CMsgStreamBuffer* pMsg);
    // 0x888DA0 [0x2000]: a debug dump of the sent-message history, then an assert.
    void OnDumpSentOpcodes(CMsgStreamBuffer* pMsg);
    // 0x8890B0 [0xB0E1]: result 1 the job type and level after joining a job guild, 2 an error (24).
    void OnJobGuildJoined(CMsgStreamBuffer* pMsg);
    // 0x889210 [0xB0E2]: result 1 the job guild was left (job cleared), 2 an error (24).
    void OnJobGuildLeft(CMsgStreamBuffer* pMsg);
    // 0x889680 [0xB103]: result 1 the guild was left (NPC guild menu, message box), 2 an error (16).
    void OnGuildLeft(CMsgStreamBuffer* pMsg);
    // 0x88A770 [0x30EF]: a guild id enters (0) or leaves (1) the guild war set.
    void OnGuildWarListChange(CMsgStreamBuffer* pMsg);
    // 0x88A820 [0x3207]: an object transforms (players also get the equipment of the new look).
    void OnObjectTransform(CMsgStreamBuffer* pMsg);
    // 0x88B200 [0xB045]: the NPC / object selection answer: the NPC's functions, the vital values of a
    // non-user, the gate / shrine values, then the NPC window's menu (talk, flag war, arena, store,
    // teleport options) and the target windows; 2 an error (0x6007 the job item text).
    void OnNpcSelected(CMsgStreamBuffer* pMsg);
    // 0x88BF30 [0x3040]: an equipment / inventory item changed (mask: ref id, plus level, variance,
    // quantity, durability, magic params, state, remaining time).
    void OnItemChanged(CMsgStreamBuffer* pMsg);
    // 0x8A4960 [0xB071]: a skill action state change (HandleSkillActionPacket 0xA56680); flags that one
    // arrived (0x0110A7D0).
    void OnSkillAction(CMsgStreamBuffer* pMsg);
    // 0x8A4990 [0x30D1]: the second skill action message (HandleSkillActionPacket2 0xA56720).
    void OnSkillActionUpdate(CMsgStreamBuffer* pMsg);
    // 0x8A4A30 [0x330F]: a monster capture: the trap skill object's effect (deleted at once), else the
    // capture effect on the caster.
    void OnMonsterCapture(CMsgStreamBuffer* pMsg);
    // 0x8A4B00 [0xB0BC]: a skill event: 1 health changes (and a knock-down), 2 a skill effect on a target,
    // 3 the effect of a skill object, 4 the warlock blood explosion.
    void OnSkillEvent(CMsgStreamBuffer* pMsg);
    // 0x8A4DE0 [0xB072]: buffs that ended: their icons, running-skill entries and delay gauges removed.
    void OnBuffsEnded(CMsgStreamBuffer* pMsg);
    // 0x8A4EC0 [0xB024]: another object turns to the heading of the message.
    void OnObjectTurn(CMsgStreamBuffer* pMsg);
    // 0x8A5750 [0xB021]: an object moves: the destination (or the heading) and, when given, the server
    // position it starts from; the own controlled character's turn timer follows.
    void OnObjectMove(CMsgStreamBuffer* pMsg);
    // 0x8A4F80 [0xB023]: an object stops at the place of the message (not a riding one; not a dead
    // monster / COS); an own COS waits 3 s before it moves again.
    void OnObjectStop(CMsgStreamBuffer* pMsg);
    // 0x8A50E0 [0x3028]: the position of a running skill (and of the character, unless it rides).
    void OnSkillObjectPosition(CMsgStreamBuffer* pMsg);
    // 0x8A51E0 [0xB04F]: a result; an error is shown as system message 14.
    void OnResultError14(CMsgStreamBuffer* pMsg);
    // 0x8A5230 [0xB402]: the hostile / name flags of a user.
    void OnUserNameFlags(CMsgStreamBuffer* pMsg);
    // 0x8A5280 [0x30D0]: the walk and run speeds of an object.
    void OnObjectSpeed(CMsgStreamBuffer* pMsg);
    // 0x8A52F0 [0x3200]: the Hwan speed of an object (stored as 100 / speed).
    void OnObjectHwanSpeed(CMsgStreamBuffer* pMsg);
    // 0x8A5360 [0x3206]: buff state updates: the premium states (3 / 9), a COS skill cooldown (8), else
    // the remaining time of a buff.
    void OnBuffStateUpdate(CMsgStreamBuffer* pMsg);
    // 0x8A59E0 [0xB0BD]: a skill cast: an own skill on a target selects it and is announced; the own buff
    // icon; the cast effect on the caster.
    void OnSkillCast(CMsgStreamBuffer* pMsg);
    // 0x8A5DA0 [0xB0BE]: an own buff started: its effect on the local player, its icon and running entry.
    void OnOwnBuffStarted(CMsgStreamBuffer* pMsg);
    // 0x8A5FD0 [0xB070]: the result of a skill action: the cast (or the continued chain), the own COS
    // flags, the own reuse delay, the last attacked user and the attack orders of the pets.
    void OnSkillActionResult(CMsgStreamBuffer* pMsg);
    // 0x8A6580 [0x34A5]: rewind the chunk stream for the own character's data.
    void OnCharacterDataBegin(CMsgStreamBuffer* pMsg);
    // 0x8A6650 [0x30C8]: a COS of the local player (the COS manager window; the COS window shows it).
    void OnCosAdded(CMsgStreamBuffer* pMsg);
    // 0x8A6CA0 [0x3015]: one object appears (SpawnObject, single).
    void OnObjectSpawn(CMsgStreamBuffer* pMsg);
    // 0x8A6CC0 [0x3016] (cdecl in the original; also the despawn record of a group): the object of the
    // GID disappears (CIGIDObject::Despawn); logged when it is the own character.
    void OnObjectDespawn(CMsgStreamBuffer* pMsg);
    // 0x8A6DC0 [0x3020]: the own character's new GID and the local time (day, hour, minute) for the timer.
    void OnPlayerGidAndLocalTime(CMsgStreamBuffer* pMsg);
    // 0x8A6E80 [0x3027]: the local time (day, hour, minute); restarts the timer unless the interface holds it.
    void OnLocalTime(CMsgStreamBuffer* pMsg);
    // 0x8A6F50 [0x3809]: the weather type and intensity (an active event 1 forces type 3 / intensity 20);
    // skipped while the interface holds the weather.
    void OnWeather(CMsgStreamBuffer* pMsg);
    // 0x8A7020 [0x3054]: the level-up effect on a character or COS; the own ones also play "snd_levup".
    void OnLevelUpEffect(CMsgStreamBuffer* pMsg);
    // 0x8A70D0 [0x304E]: the own character's points: 1 gold, 2 skill points, 3 stat points, 4 Hwan count
    // (ReadHwanCount), 16 the Egypt AP gain.
    void OnCharacterPoints(CMsgStreamBuffer* pMsg);
    // (part of 0x8A70D0): the Hwan count and the orbs flying from its source.
    void ReadHwanCount(CMsgStreamBuffer* pMsg);
    // 0x8A74F0 [0x3047]: rewind the chunk stream for the storage; the storage gold.
    void OnStorageBegin(CMsgStreamBuffer* pMsg);
    // 0x8A7550 [0x3092]: the usable slot count of the inventory (kind 1, without the 13 equipment slots) or
    // the storage (kind 2).
    void OnSlotCount(CMsgStreamBuffer* pMsg);
    // 0x8A75C0 [0x304D]: a dropped item loses its owner; listed again in the drop item manager.
    void OnItemOwnerReleased(CMsgStreamBuffer* pMsg);
    // 0x8A7630 [0x30DF]: the Hwan mode of a character.
    void OnHwanMode(CMsgStreamBuffer* pMsg);
    // 0x8A7690 [0x30CA]: flag 1 the object kind, flag 2 the PK state of a character.
    void OnObjectKindAndPk(CMsgStreamBuffer* pMsg);
    // 0x8A7720 [0xB0CB]: result 1 the ride state of a character (0 off: detached; 1 on: the ride value and
    // the default animation), then the COS control; 2 an error (system message 14).
    void OnRideStateResult(CMsgStreamBuffer* pMsg);
    // 0x8A7870 [0x30C3]: the collected NPC records (count byte, then the records; 0x8A7820 each).
    void OnNpcRecordsEnd(CMsgStreamBuffer* pMsg);
    // 0x8A78B0 [0x3036]: a character that does not ride turns to the 8-bit heading of the message.
    void OnObjectHeadingByte(CMsgStreamBuffer* pMsg);
    // 0x8A7950 [0x3091]: the action state of a character (users 13, others 7; a COS of TypeID4 3 / 4 13
    // for parameter 1).
    void OnObjectActionState(CMsgStreamBuffer* pMsg);
    // 0x8A7A20 [0xB0A7]: a result; an error is shown as system message 26.
    void OnResultError26(CMsgStreamBuffer* pMsg);
    // 0x8A7A70 [0xB0C6]: a result; an error is shown as system message 12.
    void OnResultError12(CMsgStreamBuffer* pMsg);
    // 0x8A7AC0 [0xB0C7]: every slot opaque again; result 1 carries a byte, 2 an error (system message 12).
    void OnSlotAlphaResult(CMsgStreamBuffer* pMsg);
    // 0x8A7B30 [0xB116], 0x8A7B80 [0xB117] (two copies): result 2 carries an error (system message 12);
    // other results nothing.
    void OnResultError12Only2(CMsgStreamBuffer* pMsg);
    // 0x8A7BD0 (part of OnMyCharacterEntered): three WORD options and a byte of the own character
    // (all-zero byte: the defaults 0x3211 / 0x3212 / 0x13 / 0x8A).
    void ReadCharacterOptionWords(CMsgStreamBuffer* pMsg);
    // 0x8A7C50 (part of OnMyCharacterEntered): the quick-bar list for the under-menu bar; a marker byte
    // other than 7 discards it.
    void ReadPendingQuickSlots(CMsgStreamBuffer* pMsg);
    // 0x8A7D20 [0xB420]: a pet state: the cash pet's flags (its setup page follows) or the gold pet's state.
    void OnPetStateUpdate(CMsgStreamBuffer* pMsg);
    // 0x8A7EE0 [0x30DC]: flag 1 shows the bless effect on the selected character.
    void OnSelectedObjectEffect(CMsgStreamBuffer* pMsg);
    // 0x8A80A0 [0x30BF]: a character state: 0 life (revival / death), 1 motion mode, 4 visibility, 7 PK,
    // 8 combat, 11 scroll (teleport) mode.
    void OnCharacterStateRefresh(CMsgStreamBuffer* pMsg);
    // 0x8A85B0 (cdecl): the camera preset of config\cameradata.txt for place (operator new; the caller
    // frees it); NULL when the file is missing or no line matches.
    static SCameraData* LoadCameraData(NavPlace place);
    // 0x8A8C00 [0x3013], 0x8A8C10 [0x3049], 0x8A9000 [0x30C2], 0x883060 [0x3101] (four copies): append the
    // message to the chunk stream.
    void OnAppendChunk(CMsgStreamBuffer* pMsg);
    // 0x8A8C20: the collected storage items (slot count, then the items by slot); then the storage is
    // marked loaded and the storage NPC is answered (0x7046).
    void HandleStorageItemList(CMsgStreamBuffer* pMsg);
    // 0x8A8EA0 [0xB03C]: error 0x1C0E sends the target request (0x703C) for the selected object again.
    void OnTargetRequestError(CMsgStreamBuffer* pMsg);
    // 0x8A8FC0 [0x30C1]: a non-zero byte rewinds the chunk stream for NPC records and keeps the byte.
    void OnNpcRecordsBegin(CMsgStreamBuffer* pMsg);
    // 0x8A9100 [0x3048]: read the collected storage items (0x8A8C20).
    void OnStorageEnd(CMsgStreamBuffer* pMsg);
    // 0x8A9260 [0x3038]: a user equipped an item: its model, the item effect, the set-item effect and,
    // for the own character, the equipment window's preview.
    void OnItemEquipped(CMsgStreamBuffer* pMsg);
    // 0x8A9560 [0x3039]: a user took an item off (the same steps).
    void OnItemUnequipped(CMsgStreamBuffer* pMsg);
    // 0x8A97C0 [0x3056]: experience / skill experience gained or lost (levels, the training camp values,
    // the messages, the orbs flying from the killed object).
    void OnExperienceGain(CMsgStreamBuffer* pMsg);
    // 0x8A9E30 [0x3057]: health / mana / abnormal states / COS hunger of an object (an own COS out of sight
    // keeps its values), with the auto-potion checks of the own character.
    void OnHealthManaUpdate(CMsgStreamBuffer* pMsg);
    // (inline in 0x8A9E30): the hunger of an own COS.
    void ReadCosHunger(CMsgStreamBuffer* pMsg, SCOSInfo* pCos, DWORD dwCosGID);
    // 0x8AA340 [0x30C9]: an own COS changed: 1 removed, 2 its items, 3 experience, 4 hunger, 5 name,
    // 7 reference object.
    void OnCosUpdate(CMsgStreamBuffer* pMsg);
    // 0x8AAAF0 (part of OnMyCharacterEntered): the names of the block list (into the community block window).
    void ReadBlockedNames(CMsgStreamBuffer* pMsg);
    // 0x8AB0E0: the collected own character's data: the server date, the local player object and its
    // spawn data, the options, quick bar and block list, the active events, the camera preset and the
    // fortress war music.
    void OnMyCharacterEntered(CMsgStreamBuffer* pMsg);
    // 0x8ABBA0 [0x34A6]: read the collected own character's data (OnMyCharacterEntered 0x8AB0E0).
    void OnCharacterDataEnd(CMsgStreamBuffer* pMsg);
    // 0x8ABCC0 [0x3CA2] (stdcall in the original): run the quest script of the message (name, DWORD).
    void OnQuestScript(CMsgStreamBuffer* pMsg);
    // 0x8AC0E0 [0x3017]: a group spawn begins: list 0 with the kind byte and the count.
    void OnGroupSpawnBegin(CMsgStreamBuffer* pMsg);
    // 0x8AC170 [0x3019]: append the message to list 0.
    void OnGroupSpawnData(CMsgStreamBuffer* pMsg);
    // 0x8AC3D0 [0x3018]: process list 0 and delete it.
    void OnGroupSpawnEnd(CMsgStreamBuffer* pMsg);
    // 0x8ADD60 [0x30D2]: the own character's abnormal states (mask, then per bit time / total / value).
    void OnOwnAbnormalStates(CMsgStreamBuffer* pMsg);
    // 0x8ADF50 [0x3052]: the durability of an equipped (slot < 13) or inventory item, with its sounds.
    void OnItemDurability(CMsgStreamBuffer* pMsg);

public:
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type m_hashHandlers;  // +0x020 opcode -> handler
    LList<SNetObjectList>::Type m_lstObjectLists;   // +0x048 the group spawn lists
    CMsgStreamBuffer* m_pChunkStream;               // +0x054 the multi-message transfers (owned)
    LString           m_strLastTalkKey;             // +0x058 the last quest talk key (OnQuestTalkNotice)
    DWORD             m_dw74;                       // +0x074 (not set by the constructor)
    SUIEventInfo      m_uiEventInfo;                // +0x078

private:
    // 0x87B770 (__usercall esi / edi + stack): nCount pieces of the slot copy pSrc onto pDst: the same
    // stack-able item stacks up to its maximum, a part of a stack moves into an empty slot, else swap.
    static void MergeInventoryItemStacks(CSOItem* pSrc, CSOItem* pDst, int nCount);
    // 0x87BA20 (stdcall, index ApplyItemMove): one item move of the answer (0xB034) from the slot area
    // byFrom into byTo (SItemOperation::AREA_*) into the slot windows; nIndex: the bought package piece.
    static void ApplyItemMove(CMsgStreamBuffer* pMsg, SItemOperation* pOp, BYTE byFrom, BYTE byTo, int nIndex);
    // 0x87F370, the purchases (operations 8 / 0x13 / 0x18 / 0x2B) of OnItemMoveResult.
    void ApplyPackagePurchase(CMsgStreamBuffer* pMsg, SItemOperation& op, CIFStoreForPackage* pStore);

    CNetProcessIn(const CNetProcessIn&);              // not defined
    CNetProcessIn& operator=(const CNetProcessIn&);   // not defined
};

C_ASSERT(offsetof(CNetProcessIn, m_hashHandlers) == (sizeof(void*) == 8 ? 56 : 0x020));
C_ASSERT(offsetof(CNetProcessIn, m_lstObjectLists) == (sizeof(void*) == 8 ? 120 : 0x048));
C_ASSERT(offsetof(CNetProcessIn, m_pChunkStream) == (sizeof(void*) == 8 ? 136 : 0x054));
C_ASSERT(offsetof(CNetProcessIn, m_strLastTalkKey) == (sizeof(void*) == 8 ? 144 : 0x058));
C_ASSERT(offsetof(CNetProcessIn, m_uiEventInfo) == (sizeof(void*) == 8 ? 184 : 0x078));
C_ASSERT(sizeof(CNetProcessIn) == (sizeof(void*) == 8 ? 440 : 0x160));

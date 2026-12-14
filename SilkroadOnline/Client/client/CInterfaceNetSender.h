#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LVector, LWString
#include "CObjChild.h"

struct SUIEventInfo;
struct SPartyMatchRegistration;
struct SMentorRegPacket;
struct SAlchemyProcessSlot;

// CInterfaceNetSender: the object at 0xEECBF4 (g_InterfaceNetSender) the interface packets are sent
// through (original source D:\vss-od\Silkroad\Client\client\InterfaceNetSender.cpp). Base CObjChild at
// +0 and no data of its own: sizeof 0x20. vftable 0xDD249C (7 slots) overrides only slot 2, the
// destructor (scalar deleting 0x81B980); slots 0/1/3..6 are CObjChild's. Its static initializer
// (0xD74300) runs the constructor and registers the destructor (0xD7C5E0) with atexit. The senders
// never touch the object (every one is __stdcall or ignores ECX). Each sender asks BeginNetRequest
// for its opcode and sends one message. Bodies: InterfaceNetSender.cpp (0x81B710 .. 0x826460).
class CInterfaceNetSender : public CObjChild
{
public:
    // 0x81B710: the CObjChild base, then the vftable.
    CInterfaceNetSender();
    // 0x81B730 (scalar deleting 0x81B980, slot 2): nothing of its own; ~CObjChild follows.
    virtual ~CInterfaceNetSender();

    // 0x81E690 (index SendPacket70A7): request 0x70A7 {byArg}, release the Hwan (berserk) gauge.
    void SendHwanRelease(BYTE byArg);
    // 0x81EDA0 (index SendOp70EA): request 0x70EA with the 8-byte mask of the shown event guides.
    void SendGuideShownMask(unsigned __int64 qwMask);
    // 0x81F030 (index SendRestartRequest): request 0x7005 {byType}: back to the character selection (2)
    // or out of the game (1) (CIFSystemWnd).
    void SendRestartRequest(BYTE byType);
    // 0x8223A0 (index SendOp705EItemAction): send the interface request pEvent (CNIFGuildIntroWnd: type
    // 26, the guild introduction text).
    void SendUIEvent(SUIEventInfo* pEvent);
    // 0x822C30 (index SendOp74DF): request 0x74DF {byMode}, mode 0 also {dwNpcId}: the reputation guide
    // (CIFConfirmReputationGuide: 1, 0) / the shrine NPC talk (CIF_NPCTalk: 0, the NPC).
    void SendOp74DF(BYTE byMode, DWORD dwNpcId);
    // 0x823290 / 0x8234F0 (index SendOp7519 / SendOp751D): the party summon / leave the dungeon
    // (CIF_NPCTalk, dwNpcId: the NPC talked with).
    void SendPartySummonByNpc(DWORD dwNpcId);
    void SendDungeonExit(DWORD dwNpcId);
    // 0x822D10 (index SendPacket74E0): request 0x74E0, the Egypt shrine reputation state
    // (CNIFConfirmReputation's timer).
    void SendShrineStateRequest();
    // The socket requests 0x716A of CNIFSocketWnd (bySocket: the socket 0 .. 2, byItemSlot: the
    // inventory slot of the equipment item; the slots go out + 13; nUnused is not written):
    // 0x822DB0 (index SendSocketOperation): {3, 8, item, socket} punch the socket.
    void SendSocketCreate(BYTE bySocket, BYTE byItemSlot, int nUnused);
    // 0x822EC0 (index SendSocketRemoval): {4, 10, item, socket} empty the socket.
    void SendSocketRemove(BYTE bySocket, BYTE byItemSlot, int nUnused);
    // 0x822FD0 (index SendOp716AMode2Move): {2, 9, item, stone, socket} insert the stone of the
    // inventory slot byStoneSlot.
    void SendSocketInsert(BYTE bySocket, BYTE byItemSlot, BYTE byStoneSlot, int nUnused);
    // 0x8230F0 (index SendOp716AMode1): {1, 9} cancel the running insert.
    void SendSocketCancel();
    // 0x81E170 (index SendPacket70B3, stdcall on this object): request 0x70B3 for the object dwTargetId
    // (0: the interface's selected object).
    void SendOp70B3(DWORD dwTargetId);
    // 0x81C6D0 / 0x81C8F0 (index SendPartyCreateRequest / SendPartyInviteRequest): request 0x7060
    // create a party with / 0x7062 invite the character dwTargetId (0: the selected one).
    void SendPartyCreateRequest(DWORD dwTargetId);
    void SendPartyInviteRequest(DWORD dwTargetId);
    // The message box answers (CGInterface::OnMessageBoxResult), in address order:
    // 0x81C5B0 (index SendActionRequestSubtype5): request 0x7074 {1, 5, dwSlot, [dwArg,] 0}, the answer of
    // the silk-mall item cancel box (MSGBOX_SILKMALL_ITEM_CANCEL) for the item dwSlot.
    void SendSilkMallItemCancel(DWORD dwSlot, DWORD dwArg);
    // 0x81CAD0 (index SendPartyLeaveRequest): request 0x7061 (no body), leave the party.
    void SendPartyLeaveRequest();
    // 0x81CB70 (index SendPartyBanRequest): request 0x7063 {dwPlayerId}, the leader bans a member.
    void SendPartyBanRequest(DWORD dwPlayerId);
    // 0x81CC30 / 0x81CD20: request 0x3080, accept {1, 1} / refuse {2, text 0x2C0C} the party invitation.
    void SendPartyInviteAccept();
    void SendPartyInviteRefuse();
    // 0x81CE00 / 0x81CEF0: the same for the second party invitation box (refuse: text 0x2C17).
    void SendPartyInvite2Accept();
    void SendPartyInvite2Refuse();
    // 0x81CFD0 / 0x81D090 / 0x81D150 (index SendOp706B / SendOp706C / SendOp706D): the party match:
    // request 0x706B {dwRegId} delete the own registration, 0x706C {byPage} the list page byPage,
    // 0x706D {dwRegId} ask to join the party of registration dwRegId.
    void SendPartyMatchDelete(DWORD dwRegId);
    void SendPartyMatchListRequest(BYTE byPage);
    void SendPartyMatchJoinRequest(DWORD dwRegId);
    // 0x81D210 (index SendPacket306E): request 0x306E {dwRequestA, dwRequestB, byAnswer}, the party
    // leader answers a party match join request (CIFPartyMatchReqJoin: 0 refuse, 1 accept, 2 timed out).
    void SendPartyMatchJoinAnswer(DWORD dwRequestA, DWORD dwRequestB, BYTE byAnswer);
    // 0x81D2F0 / 0x81D3B0 / 0x81D470 (index SendOp747C / SendOp747D / SendOp747E): the mentor match:
    // request 0x747C {dwRegId} delete the own registration, 0x747D {byPage} the list page byPage,
    // 0x747E {dwRegId} ask to join the training camp of registration dwRegId.
    void SendMentorMatchDelete(DWORD dwRegId);
    void SendMentorMatchListRequest(BYTE byPage);
    void SendMentorMatchJoinRequest(DWORD dwRegId);
    // 0x81D530 (index SendOp347F): request 0x347F {dwRequestA, dwRequestB, bAccept}, answer the party
    // match join request.
    void SendPartyMatchJoinReply(DWORD dwRequestA, DWORD dwRequestB, BYTE bAccept);
    // 0x81D790 (index SendExchangeRequest): ask the selected player for an exchange (CGInterface hotkey
    // 1006 passes 0).
    void SendExchangeRequest(DWORD dwArg);
    // 0x81D9A0 / 0x81DA40 / 0x81DAE0 (index SendPacket7082 / SendPacket7083 / SendOp7084): the exchange:
    // lock the own offer / agree / cancel.
    void SendExchangeLock();
    void SendExchangeAgree();
    void SendExchangeCancel();
    // 0x81DB80 (index SendOp3080Type1Value): request 0x3080 {1, byAnswer}, answer the exchange request.
    void SendExchangeAnswer(BYTE byAnswer);
    // 0x81DC60 / 0x81DD20 (index SendPacket70A1 / SendPacket70A2): request 0x70A1 {dwSkillId} learn the
    // skill / 0x70A2 {dwMasteryId, byLevels} raise the mastery (CIFSkillPracticeBox::OnConfirm).
    void SendSkillLearn(DWORD dwSkillId);
    void SendMasteryLevelUp(DWORD dwMasteryId, BYTE byLevels);
    // The NPC talk requests (CIF_NPCTalk; dwNpcId: the unique id of the NPC talked with), in address
    // order:
    // 0x81DDF0 (index SendTeleportRequest): teleport through the gate dwNpcId to dwTarget (nMode 1:
    // the resurrect point, 2: a teleport target, 5: the reverse portal).
    void SendTeleportRequest(DWORD dwNpcId, DWORD dwTarget, int nMode);
    // 0x81F1A0 / 0x81F270 (index SendOp70E1 / SendOp70E2): join the job byJobType / withdraw from the
    // job.
    void SendJobJoin(DWORD dwNpcId, BYTE byJobType);
    void SendJobWithdraw(DWORD dwNpcId);
    // 0x81F330 (index SendOp70E4): the job ranking of byJobType (bContribution: the contribution
    // ranking instead of the job ranking).
    void SendJobRankRequest(DWORD dwNpcId, BYTE byJobType, int bContribution);
    // 0x81F410 / 0x81F4E0 (index SendOp70E5 / SendOp70E6): the job outcome (nKind 0 hunter, 1 all) /
    // the old job information.
    void SendJobOutcomeRequest(DWORD dwNpcId, int nKind);
    void SendJobInfoOldRequest(DWORD dwNpcId);
    // 0x81FE80 / 0x81FF50 (index SendOp7103 / SendOp7105): release the guild master dwMasterId / the
    // guild master leaves.
    void SendGuildMasterRelease(DWORD dwNpcId, DWORD dwMasterId);
    void SendGuildMasterLeave(DWORD dwNpcId);
    // 0x820010 (index SendOp7106): vote for the master release dwVoteId.
    void SendGuildMasterReleaseVote(DWORD dwVoteId);
    // 0x820600 (index SendOp7114): the guild war compensation.
    void SendGuildWarCompensation(DWORD dwNpcId);
    // 0x8206C0 (index SendOp7501): the guild GP history.
    void SendGuildGPHistoryRequest(DWORD dwNpcId);
    // 0x820780 (index SendOp7113): take the guild war compensation (the box answer).
    void SendGuildWarCompensationAccept(DWORD dwNpcId);
    // 0x821920 (index RequestWinterEventExchange): the Christmas event exchange.
    void RequestWinterEventExchange();
    // 0x821E40 (index SendOp7470): open the training camp.
    void SendTrainingCampOpen(DWORD dwNpcId);
    // 0x821F00 (index SendTCProposalRequest): request 0x7472, invite the selected character (or the
    // owner of the selected pet) into the training camp; prints UIIT_STT_TC_PROPOSAL_PENDING.
    void SendTrainingCampProposal(DWORD dwArg);
    // 0x8220E0 (index SendOp7471): request 0x7471, dissolve the training camp.
    void SendTrainingCampDissolve();
    // 0x822180 (index SendPacket7475): request 0x7475 {byArg}, graduate from the training camp.
    void SendTrainingCampGraduate(BYTE byArg);
    // 0x822240 (index SendPacket7474): request 0x7474, leave the training camp.
    void SendTrainingCampLeave();
    // 0x8222E0 (index SendOp7478): the training camp honor ranking.
    void SendTrainingCampRanking(DWORD dwNpcId);
    // 0x81DF20 (index SendOp70B1NameString): request 0x70B1 with the stall title *pTitle (ANSI).
    void SendStallOpen(const LWString* pTitle);
    // 0x81E0D0 / 0x81E250 (index SendOp70B2 / SendOp70B5): request 0x70B2 close the own stall / 0x70B5
    // leave the stall of another player.
    void SendStallClose();
    void SendStallLeave();
    // 0x81E2F0 (index SendOp70B4): request 0x70B4 {byRow}, buy the row byRow of the stall of another
    // player (CIFInventory::OnItemDialogResult).
    void SendStallBuy(BYTE byRow);
    // 0x81E3B0 (index SendOp70BAMultiAction, stdcall): request 0x70BA, the stall update byType: 1 the
    // price and quantity of row bySlot, 2 a new item (byInventorySlot), 3 remove a row, 4 byArg8, 5 open
    // (bOpen) / close, 6 the owner message pszMessage, 7 the title pszTitle; wFlags (4: network stall).
    void SendStallUpdate(BYTE byType, BYTE bySlot, BYTE byInventorySlot, WORD wQuantity, __int64 n64Price,
                         BYTE bOpen, BYTE byArg8, const wchar_t* pszMessage, const wchar_t* pszTitle, WORD wFlags);
    // 0x81E810 (index SendOp70C6): request 0x70C6 {dwCosId}, clean the COS.
    void SendCosClean(DWORD dwCosId);
    // 0x81F5A0 (index SendOp70F0NameString): request 0x70F0, create the guild *pName (text 19481 for an
    // invalid name).
    void SendGuildCreate(LWString* pName);
    // 0x81F710 / 0x81F7D0 (index SendOp70F1 / SendOp70F2): request 0x70F1 disband the guild / 0x70F2
    // leave it.
    void SendGuildDisband();
    void SendGuildLeave();
    // 0x81F890 (index SendOp7256): request 0x7256 {dwMemberId, *pName}, grant the guild nickname.
    void SendGuildNicknameGrant(DWORD dwMemberId, LWString* pName);
    // 0x81FB70 (index SendOp70F3TargetId): request 0x70F3, invite dwTargetId into the guild (0: the
    // interface's selected object, a COS target its owner).
    void SendGuildInvite(DWORD dwTargetId);
    // 0x822970 (index SendOp705D): request 0x705D for the fortress dwFortressId (the guild's fortress
    // return, CGInterface hotkey 1015).
    void SendOp705D(DWORD dwFortressId);
    // 0x8201B0 (index SendOp70FBTargetId): request 0x70FB, invite the selected target's guild into the
    // alliance (CNIFAllianceGuild button 51).
    void SendAllianceInvite();
    // 0x8202F0 (index SendOp70FC): request 0x70FC, leave the alliance (CNIFAllianceGuild).
    void SendAllianceLeave();
    // 0x820390 (index SendOp70FD): request 0x70FD, expel the guild dwGuildId from the alliance.
    void SendAllianceExpel(DWORD dwGuildId);
    // 0x820540 (index SendOp7112): request 0x7112, end the guild war dwWarId (CNIFHostileGuild).
    void SendEndGuildWar(DWORD dwWarId);
    // 0x8231D0 (index SendOp7516): request 0x7516, wear free-PVP cape byCape (1 .. 5; 0 takes it off)
    // (CNIFFreeBattlePvpSlot).
    void SendFreePvpCape(BYTE byCape);
    // 0x8235B0 (index SendMarketSearchByName): request 0x750A, buy an open market search result (the
    // seller, the entry's id and item id; CNIFOpenMarketSearchWnd::SendBuyRequest).
    void SendOpenMarketBuy(LString strSeller, DWORD dwId, DWORD dwRefItemId);
    // 0x8237A0 (index SendMarketSearchByCategory): request 0x750C, the open market search: mode (1
    // first, 2 new, 3 another page), the page, the item group, the class and the item name
    // (CNIFOpenMarketSearchWnd::RequestSearch).
    void SendOpenMarketSearch(BYTE byMode, BYTE byPage, DWORD dwGroupId, BYTE byClass, LString strName);
    // 0x823900 (index SendOpenMarketClose): tell the server the open market window closed.
    void SendOpenMarketClose();
    // 0x823D30 / 0x823DF0 (index SendPartyMatchRegistration / SendPartyMatchUpdate): request 0x7069
    // register / 0x706A edit the party match entry *pReg (written by 0x823C20).
    void SendPartyMatchRegister(const SPartyMatchRegistration* pReg);
    void SendPartyMatchUpdate(const SPartyMatchRegistration* pReg);
    // 0x823EB0 / 0x823F70 (index SendOp747A / SendOp747B): request 0x747A register / 0x747B modify the
    // mentor match registration *pReg (written by 0x823CC0).
    void SendMentorMatchRegister(const SMentorRegPacket* pReg);
    void SendMentorMatchUpdate(const SMentorRegPacket* pReg);
    // 0x821AE0 (index SendOp7461): request 0x7461, the stall network search: mode (1 first, 2 new,
    // 3 another page), the page, the item group and the class (CNIFStallNetwork::SendSearch).
    void SendStallNetworkSearch(BYTE byMode, BYTE byPage, DWORD dwGroupId, BYTE byClass);
    // 0x821BD0 (index SendOp7462): cancel the pending stall network request (CGInterface::ToggleStallNetworkWnd).
    void SendOp7462();
    // 0x821C70 (index SendOp7463): request 0x7463, buy an item found by the stall network search
    // (CNIFStallNetwork::SendBuyRequest; the fields of its SStallNetworkEntry).
    void SendStallNetworkBuy(DWORD dwStallId, BYTE byStallSlot, __int64 n64Price, WORD wQuantity,
                             BYTE byExtraValue, __int64 n64ItemSerial);
    // 0x820840 (index SendOp7250Or7251): the guild storage request; CGInterface::ToggleGuildStorageRoomWnd
    // sends the storage window's +0x7C8 value with 0 on close.
    void SendOp7250Or7251(DWORD dwValue, int nOpen);
    // 0x820980 (index SendOp7252): request 0x7252, the guild storage contents (CNetProcessSecond, the
    // guild storage opened).
    void SendOp7252();
    // 0x820B20 (index SendOp3303AndClose): request 0x3303 {dwRequestA, dwRequestB, bAccept}, answer the
    // friend request.
    void SendFriendRequestReply(DWORD dwRequestA, DWORD dwRequestB, BYTE bAccept);
    // The mail box (CNIFLetter), in address order:
    // 0x820C10 (index SendPacket730B): request 0x730B, the letter list.
    void SendLetterListRequest();
    // 0x820CB0 (index SendPacket7308): request 0x7308 {byIndex}, the text of the letter byIndex.
    void SendLetterRead(BYTE byIndex);
    // 0x820D70 (index SendPacket730A): request 0x730A {byIndex}, delete the letter byIndex.
    void SendLetterDelete(BYTE byIndex);
    // 0x820E30 / 0x820F10 (index SendPacket7202 / SendPacket7203): request 0x7202 / 0x7203 {dwScrollItemId,
    // dwTargetId, byNewLevel}, withdraw the skill / mastery dwTargetId down to byNewLevel with the scroll.
    void SendSkillWithdraw(DWORD dwScrollItemId, DWORD dwSkillId, BYTE byNewLevel);
    void SendMasteryWithdraw(DWORD dwScrollItemId, DWORD dwMasteryId, BYTE byNewLevel);
    // The alchemy processing requests (CIFAlchemyProcess; the inventory slots go out + 13):
    // 0x820FF0 (index SendAlchemySlotPair): request 0x7157 {byCount, bySlotA, bySlotB}, dissolve the
    // equipment piece bySlotB with the Rondo 02 bySlotA.
    void SendAlchemySlotPair(BYTE byCount, BYTE bySlotA, BYTE bySlotB);
    // 0x821250 (index SendAccessoryDecomposition): request 0x7155 {byMode}: mode 2 {2, 1, dwCount,
    // byItemCount, the slots of the used entries of the nine} dissolves, 1 cancels.
    void SendAccessoryDecomposition(BYTE byMode, DWORD dwCount, BYTE byItemCount, const SAlchemyProcessSlot* pSlots);
    // 0x8213B0 (index SendManufacturing): request 0x7155 {byMode}: mode 2 {2, 2, dwCount, byItemCount,
    // the slots of the first five entries} manufactures, 1 cancels.
    void SendAlchemyManufacture(BYTE byMode, DWORD dwCount, BYTE byItemCount, const SAlchemyProcessSlot* pSlots);
    // 0x824760 (index SendMemoRequest): request 0x7309 {name, text} (narrow), send a letter to
    // *pAddressee (refused for an empty or "*" name, or a job suit: UIIT_MSG_MEMO_NOTUSE_JOB).
    void SendLetter(LWString* pAddressee, LWString* pText);
    // 0x8252D0 (index SendOp7515IdList): request 0x7515, the reward items *pItemIds chosen for the
    // quest reward dwRewardId (CNIFQuestReward).
    void SendQuestRewardSelection(LVector<DWORD>::Type* pItemIds, DWORD dwRewardId);
    // 0x825490 (index SendMemoToRecipients): request 0x730C {byKind, count, names, text}, the guild
    // (byKind 1) or union (2) letter to every name of *pNames.
    void SendMultiLetter(LVector<LWString>::Type* pNames, LWString strText, BYTE byKind);
    // 0x825F50 (index SendItemMoveByKinds): request 0x7034, move n64Gold gold from the area nSrcArea to
    // nDstArea (inventory 70, storage 19, guild storage 145, exchange 26, 0 the ground).
    void SendItemMoveByKinds(int nSrcArea, int nDstArea, __int64 n64Gold);
    // 0x821720 (index SendOp715F): request 0x715F {dwSlot, dwArg, byMode}, use the reverse return scroll
    // (byMode 2 the last recall point, 3 the death point, 7 a world map point).
    void SendReverseReturn(DWORD dwSlot, DWORD dwArg, BYTE byMode);
    // 0x821850 (index SendPacket7160): request 0x7160 {dwKind, dwRefItemId}, the state of an item
    // state of the magic state board (CIFMagicStateBoard::RefreshItemStateData).
    void SendItemStateRequest(DWORD dwKind, DWORD dwRefItemId);
    // 0x821D80 (index SendOp7121): request 0x7121 {wShopGroupId}, the stock of the item mall shop.
    void SendItemMallStockRequest(WORD wShopGroupId);
    // The alchemy requests of the CAlchemyMgr pages (pSlots: the inventory slots of the loaded items).
    // 0x8210F0 (index SendAlchemyStart): cancel the reinforcement: byKind 0 (elixir) request 0x7150
    // {1}, 1 / 2 (attribute / magic stone) request 0x7151 {1} (CAlchemyMgrReinforce::SendCancelRequest).
    void SendAlchemyCancel(BYTE byKind);
    // 0x8214F0 (index SendReinforcementSlots): request 0x7150 {byCount, the byCount inventory slots + 13}:
    // the elixir reinforcement of CIFAlchemyReinforce.
    void SendReinforcementSlots(BYTE byCount, const BYTE* pSlots);
    // 0x8215F0 (index SendAdvancedReinforcementSlots): request 0x7151 {4 for byKind 1 / 5 for byKind 2 (nothing
    // otherwise), byCount, the slots + 13}: the attribute (1) / magic (2) stone reinforcement of CIFAlchemyReinforce.
    void SendAdvancedReinforcementSlots(BYTE byCount, const BYTE* pSlots, BYTE byKind);
    // 0x825830 (index SendAccessoryDecompositionSlots): request 0x7155 {byMode}: 2 disjoint *pSlots
    // (count, slots + 13), 1 cancel (NULL).
    void SendAccessoryDecomposition(BYTE byMode, LVector<BYTE>::Type* pSlots);
    // 0x8259A0 (index SendEquipmentDecompositionSlots): dismantle *pSlots.
    void SendEquipmentDecomposition(LVector<BYTE>::Type* pSlots);
    // 0x825AE0 (index SendManufacturingSlots): byMode 2 manufacture from *pSlots.
    void SendManufacturing(BYTE byMode, LVector<BYTE>::Type* pSlots);
    // 0x825C50 (index SendReinforcementSlotVector): reinforce with an elixir: byKind 3 for a 3/3/10/1
    // or 3/2/3/1 ingredient, 8 for a 3/3/10/4 one.
    void SendReinforcement(LVector<BYTE>::Type* pSlots, BYTE byKind);
    // 0x825DC0 (index SendAdvancedReinforcementSlotVector): the attribute (1) / magic (2) stone
    // reinforcement.
    void SendStoneReinforcement(LVector<BYTE>::Type* pSlots, BYTE byKind);
    // 0x826460 (index SendItemMallPurchase): request 0x7034 (operation 24), buy wQuantity of the item
    // mall package dwPackageId (shop dwShopId, tab byTab, slot bySlot; the shop's index and the mall
    // group added), llPointPrice silk points of it unless the point device is the only kind-3 one;
    // strItemCode is logged. nUnused is not read.
    void SendItemMallPurchase(DWORD dwPackageId, DWORD dwShopId, BYTE byTab, BYTE bySlot, WORD wQuantity,
                              int nUnused, __int64 llPointPrice, LString strItemCode);
    // 0x823350 (index SendPacket751A): request 0x751A, summon the party member dwPlayerId.
    void SendPartySummonRequest(DWORD dwPlayerId);
    // 0x823410 (index SendPacket751C): request 0x751C, answer the summon call dwRequestId of the party
    // dwPartyId (bAccept 1 / 0).
    void SendPartySummonReply(DWORD dwRequestId, DWORD dwPartyId, BYTE bAccept);
    // 0x824190 (index SendOp70F4NameString): request 0x70F4 with the narrow name of the guild member
    // dwMemberId, expel it (text 19487 for an invalid name).
    void SendGuildExpel(DWORD dwMemberId);
    // 0x824C30 (index SendOp7302StringAndClose): request 0x7302, ask *pName to be a friend
    // (CNIFFriendWnd).
    void SendFriendRequest(const LWString* pName);
    // 0x824DD0 (index SendOp730DByteAndString): request 0x730D, byOp 1 blocks / 2 unblocks the chat of
    // strName on the server (CNIFBlockWnd).
    void SendChatBlockRequest(BYTE byOp, LWString strName);
    // 0x824F80 (index SendAcademyInvitation): request 0x7473 {name}, the camp master bans the member
    // *pName from the training camp.
    void SendTrainingCampBan(const LWString* pName);
    // 0x825100 (index SendAcademyBan): request 0x7476 {name}, the camp master graduates the member
    // *pName by force.
    void SendTrainingCampForceGraduation(const LWString* pName);
    // 0x820A60 (index SendOp7304): request 0x7304, delete the friend dwFriendId (CNIFFriendWnd).
    void SendDeleteFriend(DWORD dwFriendId);
    // 0x81BA10 (index RequestActionOnTarget): use the skill dwSkillId on the current target
    // (CIFSlotWithHelp::OnRightClick: 0 from the skill window, 1 from a quick-bar skill slot).
    void RequestActionOnTarget(DWORD dwSkillId, int bFromQuickBar);

    // --- further members (InterfaceNetSender.cpp), in address order ---
    // 0x81D610 (index SendOp7031): request 0x7031 {dwArg1, dwArg2, byArg3} (0x65FDD0).
    void SendRequest7031(DWORD dwArg1, DWORD dwArg2, BYTE byArg3);
    // 0x81D6F0: request 0x725A (no body) (0x7A0980).
    void SendRequest725A();
    // 0x81E750: request 0x704F {byMode}, the movement mode (CICPlayer: 2 / 3 / 4; 0x9D4A00).
    void SendRequest704F(BYTE byArg);
    // 0x81E8D0: request 0x7116 {dwArg} (0x7A0980).
    void SendRequest7116(DWORD dwArg);
    // 0x81E990: request 0x70C7 {the NPC talked with (CGInterface +0x62C), 3}.
    void SendNpcRequest70C7();
    // 0x81EA70: request 0x7420 {dwArg1, byArg2, dwArg3} (0x7A0140).
    void SendRequest7420(DWORD dwArg1, BYTE byArg2, DWORD dwArg3);
    // 0x81EB50: request 0x70CB {byKind, dwArg} (0x7A0980).
    void SendRequest70CB(DWORD dwArg, BYTE byKind);
    // 0x81EC20 / 0x81ECE0: request 0x70D8 / 0x70D9 {dwArg} (0x6E4EC0 / 0x6E4A80).
    void SendRequest70D8(DWORD dwArg);
    void SendRequest70D9(DWORD dwArg);
    // 0x81EE60: cancel a casting: 0 / 2 the teleport (0x705B), 1 request 0x70DB {dwArg}, 4 the silk-mall
    // item of the delay gauge board (SendSilkMallItemCancel).
    void SendCastingCancel(BYTE byKind, DWORD dwArg);
    // 0x81F100: request 0x7006 (no body), cancel the restart.
    void SendRestartCancel();
    // 0x81F9E0 / 0x81FAB0: request 0x70FF {dwArg1, byArg2} / 0x7258 {dwArg} (guild windows 0x70C190 /
    // 0x70BCD0).
    void SendRequest70FF(DWORD dwArg1, BYTE byArg2);
    void SendRequest7258(DWORD dwArg);
    // 0x81FDC0: request 0x70FA {the selected object} (0x707CB0).
    void SendRequest70FA();
    // 0x8200D0 (index SendPacket7107): request 0x7107 {dwArg1, dwArg2, byArg3} (CIF_NPCTalk 0x708310).
    void SendRequest7107(DWORD dwArg1, DWORD dwArg2, BYTE byArg3);
    // 0x820450 (index SendGuildWarResponse): request 0x3080 {1, bAccept}, answer the guild war request
    // (the job ids are not sent); the hostile-guild tab's +0x78C flag is set.
    void SendGuildWarResponse(DWORD dwOverlappedJobId, DWORD dwSenderJid, BYTE bAccept);
    // 0x822A30 (index SendGrantMagicAttribute): request 0x34A9 {the inventory slot + 13, *pText (narrow)}.
    void SendGrantMagicAttribute(BYTE bySlot, const LWString* pText);
    // 0x822B70 (index SendPacket74D4): request 0x74D4 {dwArg} (CNIF 0x569DD0).
    void SendRequest74D4(DWORD dwArg);
    // 0x824030 (index SendJobAlias): request 0x70E3 {dwNpcId, byArg, the alias (narrow)}.
    void SendJobAlias(DWORD dwNpcId, BYTE byArg, LWString strAlias);
    // 0x824360 / 0x824560 (index SendGuildNotice / SendAcademyNotice): request 0x70F9 / 0x7477 {title,
    // text} (narrow, quotes and semicolons blanked), the guild / training camp notice.
    void SendGuildNotice(const LWString* pTitle, const LWString* pText);
    void SendTrainingCampNotice(const LWString* pTitle, const LWString* pText);
    // 0x824A30 (index SendGuildWarRequest): request 0x7110 {guild name, 0, dwWarPeriod, byVictoryPointId,
    // the low DWORD of n64Gold}; the hostile-guild tab's +0x78C flag is set.
    void SendGuildWarRequest(const LWString* pGuildName, BYTE byVictoryPointId, DWORD dwWarPeriod, __int64 n64Gold);
};

C_ASSERT(sizeof(CInterfaceNetSender) == (sizeof(void*) == 8 ? 56 : 0x20));

extern CInterfaceNetSender g_InterfaceNetSender;   // 0xEECBF4

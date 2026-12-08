#pragma once

#include <winsock2.h>
#include <windows.h>
#include <sqltypes.h>

#include "GObjPC.h"
#include "SR_ShardManager/PackedDateTime.h"   // PackedDateTime_GetLocal (game server copy 0x4F9320)
#include "GObjPCProvidedB.h"
#include "GObjPCTokenMap.h"       // ITEM_OPTION_BLOCK, Timestamp_GetSpanToNow
#include "GObjPCState.h"        // the GS34 state setters, CGObjPC::SendStatUpdate

// What the CGObjPC slot bodies of 0x4EB860 .. 0x4F1A2F (GObjPC_*.cpp) call in the classes of
// later parts. Each block names the part that owns the declarations; the owner replaces them
// with its members (the register conventions of the original are in the comments).

// ---------------------------------------------------------------------------------------------
// The quest manager of a player (CGObjPC::m_QuestManager, +0x1D98): GObjPC_QuestManager.cpp
// defines them (parts 56 and 57).

// sub_56FF50 (manager in eax, ID pushed): the quest data of the quest ID, NULL without one.
BYTE* QuestMgr_FindQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);

// sub_56FFB0 (manager in eax, ID pushed): the volatile event data of the ID.
BYTE* QuestMgr_FindVolatileEventData(CGObjPC_QuestManager* pMgr, DWORD dwID);

// sub_570CB0 / sub_570F10 / sub_571170 (manager, ID pushed): the AQ_QuestDataManager operations
// 0 / 1 / 2 of the quest (AQQuestDataManager.h).
int QuestMgr_PrepareQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);

int QuestMgr_PrepareClosedQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);

int QuestMgr_SaveClearQuestNow(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);

// sub_570C90 (ID in eax, manager pushed): the status of the quest.
BYTE QuestMgr_GetQuestStatus(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);

// sub_5709C0 (manager and the four arguments pushed)
BOOL QuestMgr_UpdateQuestStatus(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                DWORD dwArg3, DWORD dwArg4);

// sub_571600 (ID in ecx, manager pushed)
BOOL QuestMgr_SaveQuestNow(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);

// sub_5713D0 (ID in eax, manager pushed)
WORD QuestMgr_GetAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);

// sub_5713F0 (ID in eax, out in esi, manager pushed): the end date of the quest into pOut; pOut.
void* QuestMgr_GetQuestEndDate(DWORD dwQuestID, void* pOut, CGObjPC_QuestManager* pMgr);

// sub_571450 (name in esi, manager pushed)
WORD QuestMgr_GetAchievementCountByName(DWORD dwName, CGObjPC_QuestManager* pMgr);

// sub_571520 (ID in eax, manager pushed)
BOOL QuestMgr_AddAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);

// sub_571590 (ID in eax, manager and count pushed)
BOOL QuestMgr_SetAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr, BYTE byCount);

// sub_5714B0 (manager in ecx)
BYTE QuestMgr_GetRecvQuestCount(CGObjPC_QuestManager* pMgr);

// sub_5703B0 (manager and the nine arguments pushed)
BOOL QuestMgr_UpdateContentsString(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                   DWORD dwArg3, DWORD dwArg4, DWORD dwArg5, DWORD dwArg6,
                                   DWORD dwArg7, DWORD dwArg8, DWORD dwArg9);

// sub_5707E0 (argument in eax, manager pushed)
BOOL QuestMgr_UpdateStartDataAll(DWORD dwArg1, CGObjPC_QuestManager* pMgr);

// sub_570650 (the first argument in ecx, the third in eax; manager, the second and the fourth
// pushed)
BOOL QuestMgr_UpdateTimeLimit(DWORD dwArg1, DWORD dwArg3, CGObjPC_QuestManager* pMgr,
                              DWORD dwArg2, DWORD dwArg4);

// sub_570960 (manager in eax, the first argument in esi, the second pushed)
BOOL QuestMgr_UpdateNpcID(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);

// sub_572150 / sub_5721D0 / sub_572230 / sub_5722D0 (manager in eax, the arguments of the slot):
// the instance dungeon and the event result infos.
BOOL QuestMgr_SetInsDungeonInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);

int QuestMgr_GetInsDungeonInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1);

BOOL QuestMgr_SetEventResultInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                 DWORD dwArg3);

BYTE QuestMgr_GetEventResultInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);

// sub_571F10 (manager pushed) / sub_571FB0 (the first argument in ecx, manager in edx, the second
// pushed) / sub_572080 (the first argument in ecx, manager in eax, the second pushed) /
// sub_572100 (manager in eax, argument in edi): the NPC interaction block of the quests.
int QuestMgr_ResetQuestBlock(CGObjPC_QuestManager* pMgr);

BYTE QuestMgr_RegisterNPCInteractionBlock(DWORD dwArg1, CGObjPC_QuestManager* pMgr, DWORD dwArg2);

BYTE QuestMgr_UnregisterNPCInteractionBlock(DWORD dwArg1, CGObjPC_QuestManager* pMgr,
                                            DWORD dwArg2);

int QuestMgr_IsInteractionAble(CGObjPC_QuestManager* pMgr, DWORD dwArg1);

// ---------------------------------------------------------------------------------------------
// Provided by GS59: the quest reference manager (g_pQuestManager).

// ---------------------------------------------------------------------------------------------
// GObjPC_SpotManager.cpp: the spot manager of a player (CGObjPC::m_SpotManager, +0x1DE8).

// sub_5797E0 (the first argument in eax; manager, kind, the third, the object ID, the fifth and
// the place pushed): registers a spot; 0x82 / 2 the kind of an object spot, 1 of a position.
int SpotMgr_RegisterSpot(DWORD dwArg1, CGObjPC_SpotManager* pMgr, BYTE byKind, DWORD dwArg3,
                         DWORD dwObjID, DWORD dwArg5, GOBJ_PLACE place);

// sub_5798B0 (ID in ecx, manager pushed): the head node or a stack address (see there)
BOOL SpotMgr_UnregisterSpot(DWORD dwSpotID, CGObjPC_SpotManager* pMgr);

// sub_579950 (manager, quest pushed): the address of the list
BOOL SpotMgr_UnregisterSpotByQuest(CGObjPC_SpotManager* pMgr, DWORD dwQuestID);

// The COS of a player (CGObjPC::m_COSManager, +0x1CE8) is CGObjPC_COSManager (GS38): sub_4FD150
// FindCartWithInventory, sub_4FD990 AddMonster, sub_4FDA20 FindMonster, sub_4FDA80
// RemoveMonster, sub_4FC4D0 Mount, sub_4FC6D0 Dismount, sub_4FBE20 ReleaseCOSByID, sub_4FD820
// SetRideSpeedMode, sub_4FD620 CartHasTradeItem, sub_4FD720 HasCart, sub_4FD6A0 CartHas188,
// sub_4FD5E0 StopRide, sub_4FD1D0 CanMoveBy; j_STL_tree_Xiter_56 GetCart.

// ---------------------------------------------------------------------------------------------
// Provided by GS67: the party (CGObjPC::m_pParty, +0x1CB8).

// sub_5BB970 / sub_5BB9E0: CParty::SetShareNext / FillShare (Party.h).
// sub_5BC730: CParty::SendMemberInfoToShard (Party.h).

// sub_5BDD70: CParty::GetInfo (Party.h).

// ---------------------------------------------------------------------------------------------
// sub_5DCE80: CTrainingCamp::OnMemberMoved (TrainingCamp.h).
// sub_5DE6C0 (DB_Update_CHAR: kind 7, the RefObjID of the new model): CTrainingCamp::
// SendMemberChanged (TrainingCamp.h).

// ---------------------------------------------------------------------------------------------
// Provided by later parts: the helpers of the training camp, the reference data and the others.

struct TrainingCampMember;

// GS34 (GObjPCState.h): the states 7 / 8 / 13 / 15 of CGObjPC::vf171 are CGObjPC::SetPKState
// (sub_4E2940), CGObjPC::SetStateByte0D (sub_4E2910), CGObjPC::SetStateByte12 (sub_4E0C20) and
// CGObjPC::SetStateByte14 (sub_4E0DB0); sub_4E3FB0 CGObjPC::SendStatUpdate, sub_4E4410
// CGObjPC::Sub4E4410. GS37 / GS38 (included above): sub_4F9820 Timestamp_GetSpanToNow, sub_4F76E0
// Msg_WriteStorageUpdate, sub_4F8A50 GameReferenceData_FindB0CByName (the binding option list of
// a name), sub_4F89F0 DwordPtrMap_Find (the teleport map +0xB8), sub_4F88D0 Vector3C_Front (the
// first link of a teleport), sub_4F8860 SystemTime_Pack, sub_4F8E90 ItemOptionBlock_Reset.

// GS104: sub_6AD800 (list in eax): the items of the list may go onto a stack (CGObjPC::vf139).
BOOL BindingOptionList_Sub6AD800(void* pList);

// GS107: sub_6BEA80 (reference data from sub_404CA0, record in ecx): the random magic options of
// a new item record.
class CInstanceItem;

// GameReferenceData_RollMagicOptions: CInstanceItem::InitVariance (sub_6BEA80; the reference data argument is not passed; LINKGAP pass 3).

// GS123: sub_725720 (record in esi, values pushed; the reference data asserted by the caller):
// the values of a gacha capsule (ITEM_OPTION_BLOCK, GObjPCRecord.h) go into the record.
// ItemMutation_Apply: CRefDropData::InitItemOptions (sub_725720, ServerCommon\RefData\RefDataDrop.h; LINKGAP pass 3).

// The teleport rows of the reference data (RefTeleportRow::GetLinkCount, GameRefDataLookup2.h);
// sub_513A70 CGObjPC::CheckTeleportLink (GS42) is declared in GObjPC_Teleport.h.
struct RefTeleportRow;

// GS77: sub_5F9890 (the world pushed, the argument in esi, the event in ebx; the manager
// asserted by the caller): the event of the world (CGObjPC::vf309, 0x10301).
class CGameEventArg;

// GameWorld_RaiseEvent: CGameWorldMgr::FireTriggerEvent (sub_5F9890: world, event type, argument; LINKGAP pass 3).

// The work of a service entry (+0x14): sub_653F70 / sub_653F90 / sub_653F20 are
// CCompositeItemWork::GetRemainCount / GetMaxCount / UseOnce (CompositeItemWork.h), sub_653510
// CTJ_PremiumKeeper::IsBonusTime (TimedJob.h); slot 7 (+0x1C) of the work (sub_653540) is still
// a placeholder; slot 32 (+0x80) of a service record is ITimedJobCommonData::GetData4.
// TimedJob_Slot7: CUsedObjectLimit::Use (slot 7; the work of the UQL1 service is a CUsedQuestLimit, 0x6544A0; asm 0x4F0F9C; LINKGAP pass 3).

// sub_59E650 / sub_59E770: CGCharSkillBlock::GetWeaponSkillID / GetSkillMasteryLevel
// (GObjChar.h).
// GS63: sub_59EB30 (block in eax, character pushed; sub_4EFD10): the skills of a COS that
// became another reference object.
// SkillBlock_ResetForOwner: CGCharSkillBlock::ResetDefaultSkills (sub_59EB30; LINKGAP pass 3).

// GS49: slot 16 (+0x40) of the command source of a COS (sub_4EFD10).
class CCmdSource;

// CmdSource_Slot16: AI::CTactics::InitSkills (slot 16, 0x53FB90; LINKGAP pass 3).

// sub_5E3A20: TrainingCampMember::CountDonorBuffs (TrainingCampCommon.h).

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_*.cpp for the other parts (the callers are named in the comments).

// ---------------------------------------------------------------------------------------------
// The menu end of a player (GObjPC_NPCTalk.cpp).


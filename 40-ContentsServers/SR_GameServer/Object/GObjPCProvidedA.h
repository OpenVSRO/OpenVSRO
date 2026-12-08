#pragma once

#include <winsock2.h>
#include <windows.h>


class CGObjPC;
class CGObjPC_COSManager;
class CGObjPC_QuestManager;
class CGObjPC_SpotManager;
class CTimedJobManagerForPC;
class CMsg;
class CGameWorld;
class CBattleArenaManager;
class CMessengerMgr;
struct PC_BLOCK_1F40;
struct PC_TRIJOB_BLOCK;
struct PC_BLOCK_22C0;

// GObjPCProvidedA.h: what the CGObjPC bodies of GObjPC_Life.cpp, GObjPC_State.cpp and the
// other GObjPC_*.cpp files of this part call in classes and parts that come later. Each block
// names its owner; the owner replaces the declaration with its definition (or a member).

// The COS manager of the player is CGObjPC_COSManager (GObjPC_COSManager.h: Initialize
// sub_4F9DC0, Release sub_4F9FA0, RemoveAll sub_4FA1F0, SendOwnerState sub_4FC880). The column
// setters of the player record (sub_4F95A0 .. sub_4F9950) are CInstancePC::SetColumn,
// sub_4F9850 is CInstancePC::SetPosition (GObjPCRecord.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS56 / GS58 / GS63 / GS80 / GS90 / GS103 (the member blocks of CGObjPC)

// sub_579AC0 (__stdcall; CGObjPC::vf214; GObjPC_SpotManager.cpp): every spot let go; the
// list's head node.
int SpotManager_Clear(CGObjPC_SpotManager* pMgr);
// sub_655F10 / sub_655AC0: CTimedJobManager::Init / Clear (TimedJob.h).
// sub_656500: CTimedJobManagerForPC::OnPKStateChanged (TimedJob.h).
// sub_59A680: CGCharSkillBlock::LoadPCSkills (GCharSkillBlock.h).
// sub_59E870 is CGCharSkillBlock::GetMaxMasteryLevel (GCharSkillBlock.h).
// sub_60D9D0 / sub_60D960: PC_TRIJOB_BLOCK::Init / Release (GObjPC.h).
// sub_64B340 (CGObjPC::vf214): PC_BLOCK_1F40::Clear (CoolTime.h).
// sub_69E1F0 / sub_69E210: PC_BLOCK_22C0::Init / Release (GObjPC.h, CollectionBook.cpp).

// GS36 (GObjPC_Calls.h): sub_4F0540 CGObjPC::ClearTalkMenu, sub_4EB860 / sub_4EBA60
// CGObjPC::NotifyTrainingCampExpBuff / _Buffs. GS37: sub_4F1DA0 CGObjPC::ReleaseTokens
// (GObjPC_Token.h), sub_4F23C0 / 0x4F2250 CGObjPC::DeleteAlchemyMeritOps / _Create..
// (AlchemyMeritOp.h).

// ---------------------------------------------------------------------------------------------
// The stall and the party of the player (part 42: GObjPC_FMarket.cpp / GObjPC_Party.cpp) and
// the open market search (part 43: GObjPC_OpenMarket.cpp)

// ---------------------------------------------------------------------------------------------
// Provided by the guild, training camp, messenger, battle arena, skill and game world parts

// sub_5D7580: CMessengerMgr::Logout (MessengerMgr.h).
// sub_669C20 (player in esi; manager, 4 pushed; sub_4DF050): the battle arena game of the
// player ends.
// BattleArenaMgr_Sub669C20: CBattleArenaManager::OnMemberEvent (sub_669C20; LINKGAP pass 3).
// sub_59ACD0: CGCharSkillBlock::EngagePassiveSkills (ZoeZoeRnd.h).
// CGameWorld slot 36 (+0x90): CGameWorld::GetReturnPoint (GameWorld.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS194


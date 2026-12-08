#pragma once

#include <winsock2.h>
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <string>

class CByteStream;
class CGameWorldMgr;
class CGObjPC;
class CGObjPC_COSManager;
class CGuild;
class CGuildManager;
class CMsg;
class CMsgStream;
class CSiegeFortressMgr;
class CTimedJobManagerForPC;
class CTrainingCampCommon;
struct TrainingCampMember;
struct TrainingCampMemberBuffData;
class CStreamBuffer;
struct PC_BLOCK_1F40;
struct STORAGE_UPDATE;

// GObjPCProvidedB.h: what the CGObjPC bodies of GObjPC_Enter.cpp and the other GObjPC_*.cpp
// files of the second run of this part call in later parts. Each block names its owner; the
// owner replaces the declaration with its definition (or a member).

// GS37 / GS38: sub_4F76E0 Msg_WriteStorageUpdate (GObjPC_StorageMsg.h), sub_4FA430
// CGObjPC_COSManager::SpawnLoaded, sub_4F9820 Timestamp_GetSpanToNow / sub_4F9380
// GameRefData_FindQuestID (GObjPCRecord.h).

// GS56: the quest manager calls (QuestMgr_GetQuestStatus, QuestMgr_GetAchievementCount,
// QuestMgr_FindQuestData, ..) are declared in GObjPC_Calls.h (GS36).

// ---------------------------------------------------------------------------------------------
// Provided by the guild part (CGuild, CGuildManager, the alliance)

// sub_5C3770: CGuild::AttachPC (Guild.h).
// CGuild slot 5 (+0x14; stream, mask pushed) / slot 8 (+0x20; message pushed).
// Guild_WriteToStream: CGuild::Serialize (slot 5, 0x5C37A0; LINKGAP pass 3).
// Guild_WriteSlot8: CGuild::WriteHostileWars (slot 8, 0x5C38A0; LINKGAP pass 3).
// The byte +0x44 of a guild: CGuild::GetByte44 (Guild.h).
// CGuildManager slot 9: CGuildMgrCommon::FindAlliance (GuildCommon.h).
// sub_5B8EB0: CAlliance::WriteToMsg (GuildCommon.h, SR_GameServer\Community\AssociationReputationMgr.cpp).
// sub_5C4BA0 is CGuild::GetChestSize (Guild.h).
// The data buffer 0xC66A00 that g_PCDataStream (0xCD3A80) attaches to; its positions are
// cleared before the attach. CGame::InitializeGame reserves 10000000 bytes (Game.cpp).
extern CStreamBuffer g_PCDataBuffer;
// The data buffer 0xC66A14 (the one after it, 10000 bytes) that CGuildManager::OnGuildJoined
// (sub_5C8D40) attaches g_PCDataStream to.
extern CStreamBuffer g_GuildDataBuffer;

// ---------------------------------------------------------------------------------------------
// Provided by GS74 (the training camp of the game server)

// sub_5DCDE0: CTrainingCamp::AttachPC (TrainingCamp.h).
// sub_5DE820: CTrainingCamp::ReloadMemberBuffs (TrainingCamp.h).
// 0x5E3A00 (IDA's j_STL_vector_Xran_85) is TrainingCampMember::GetSaveUpBuff
// (TrainingCampCommon.h).
// sub_5E3A20 / 0x5E3AB0: TrainingCampMember::CountDonorBuffs / IsSaveUpBuffType2
// (TrainingCampCommon.h).
// sub_5E3900: TrainingCampMember::FindDonorBuff (TrainingCampCommon.h).
// sub_5DD350: CTrainingCampCommon::GetFirstWeekSecondsLeft (TrainingCampCommon.h).
class CTrainingCampManager;
// sub_5E1870: CTrainingCampManager::OnSaveUpBuffChanged (TrainingCamp.h).
// sub_5E1E50: CTrainingCampManager::UpdateExpBuffOfPC (TrainingCamp.h).

// ---------------------------------------------------------------------------------------------
// Provided by the siege fortress and game world parts

// sub_62EBE0: CSiegeFortressMgr::WriteGuildInfo (SiegeFortress.h).
// sub_635190 (fortress in eax, player in edi; manager, stream pushed; sub_4E05A0): FALSE when
// nothing was written.
// CSiegeFortressMgr::WriteFortressOwnerState (SiegeFortress.h).
// sub_635170 (fortress in eax; manager, stream pushed; sub_4E0680).
// CSiegeFortressMgr::WriteFortressGuildList (SiegeFortress.h).
// sub_6351C0 (fortress in eax; manager, player, stream pushed; sub_4E0750): FALSE when nothing
// was written.
// CSiegeFortressMgr::WriteFortressBattleRecord (SiegeFortress.h).
// CGameWorld slot 28 (+0x70, no argument): CGameWorld::Slot28 (GameWorld.h).
// sub_5F88C0 (manager in ecx; world / layer, player pushed; CGObjPC::vf391): the player entered a
// siege world.
// CGameWorldMgr::Sub5F88C0: GameWorldMgr.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS90 / GS9x (the member blocks of CGObjPC)

// sub_656060 (manager in eax; CGObjPC::vf391): CTimedJobManager::Start (TimedJob.h).
// sub_64BAE0 (CGObjPC::vf391): PC_BLOCK_1F40::OnEnterWorld (CoolTime.h).

// GS35: CGObjPC::CallController8 (GObjPC_Basic.h), CGObjPC::OffsetTotalPK / _OffsetPKPenaltyPoint
// / _OffsetDailyPK, CGObjPC::IsJobEnemyOf, CGObjPC::IsHostileGuild, CGObjPC::GetTrainingCampID and
// the
// flag world / battle arena calls (GObjPC_Social.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS80 (the trijob block, +0x1FB4) and the party / guild parts

// sub_60DD90: PC_TRIJOB_BLOCK::AddExp (GObjPC.h). sub_60E080 (block in esi): the trijob
// experience.
DWORD TrijobBlock_GetExp(void* pBlock);
// sub_5BD7F0: CParty::ShareTrijobExp (Party.h).
// sub_5C6FB0: CGuildManager::OnWarKill (Guild.h).
// sub_5C5760: CGuild::IsInSiege (Guild.h).

// ---------------------------------------------------------------------------------------------
// Provided by the quest, serialisation and manager parts (sub_4E3BB0)

namespace Quest { class CQuestManager; }
class CManager_D6A9B0;
// sub_580900 Quest::CQuestManager::FindQuestByName: GItemExpendableUse.h.

// sub_4F0E80 CGObjPC::SerializeClientConfig (GS36, GObjPC_Calls.h).

// sub_6149E0: CManager_D6A9B0::WriteToPCDataStream (Manager_D6A9B0.h).
// The game server's copy of PackedDateTime_GetLocal (0x4F9320) is declared by
// SR_ShardManager/PackedDateTime.h (SR_ShardManager 0x43F8C0).

// ---------------------------------------------------------------------------------------------
// Provided by the owners of the service set (0x4114D0) and of the date-time class (0x4B51D0,
// 0x975530; sub_4E4680)

// sub_4114D0 GObjServiceSet_FindEntry: GItemExpendable.h (Game.cpp).
// The date-time object of the game server (0x28 bytes on the stack of sub_4E4680; its owner
// replaces this view).
struct GS_DATETIME
{
    BYTE    ab[0x28];
};
// CDateTime::GetCurrent_4B51D0 (out in esi): now. LINKGAP pass 3: the engine uses BSLib's
// CDateTime (BSLib\Util\TimeSpan.h, the same 0x28 bytes); this forwarder (GObjPC.cpp) stays for
// the quest caller. DateTime_FromTime / DateTime_Diff: CDateTime(__time32_t) / operator-.
void DateTime_GetCurrent(GS_DATETIME* pOut);

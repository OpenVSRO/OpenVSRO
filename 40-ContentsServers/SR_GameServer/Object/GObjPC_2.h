#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSiegeFortressMgr;

// GObjCombat.cpp / GObjPC_Combat.cpp: the death, damage, enemy and attack check slots of the
// characters (306 / 307, 317 / 318, 356 / 357, 394 .. 396; 0x528CF0 .. 0x52DAD0). Slot 306 /
// 317 / 356 / 394 are the default rules, 307 / 318 / 357 / 395 the rules of a siege world and
// 396 the rules of a battle arena; the world context controller (slots 3, 5, 9, 10) picks one.
//
// The error codes of the attack checks (WORD out):
//   0x3006 not attackable, 0x3009 no target / region, 0x3010 out of sight (arena),
//   0x3014 / 0x3015 the daily PK count / the PK penalty points, 0x3016 / 0x3017 the level of
//   the attacker / the target below 20, 0x3018 not a PK region, 0x3019 job PvP, 0x3020 a safe
//   body mode or one free battle team, 0x3022 a party member, 0x3024 a hunter against a weak
//   trader, 0x3025 a teenage server, 0x3027 the job state 4 does not match; the siege checks
//   0x303C the own guild / alliance, 0x303E / 0x303F the own structure, 0x3040 / 0x3046 the
//   gate, 0x3041 no siege running, 0x3042 refused / out of sight, 0x3043 not now, 0x3044 a
//   structure of level 0, 0x3045 a structure for a COS.

// ---------------------------------------------------------------------------------------------
// Provided by GS85 / GS86 (CSiegeFortressMgr, 0xD6A9EC), the fortress ID in eax unless noted.

// sub_634F60 (the manager and the RefEventStructID pushed): a structure of type 6 is destroyed.
// CSiegeFortressMgr::Sub634F60 (SiegeFortress.h).
// sub_634FD0 (all pushed): a structure of type 5 is destroyed.
// CSiegeFortressMgr::Sub634FD0 (SiegeFortress.h).
// sub_6352C0 (attacker in ecx, damage in ebx, manager pushed): a structure of type 1 is hit.
// CSiegeFortressMgr::Sub6352C0 (SiegeFortress.h).
// sub_630F90: CSiegeFortressMgr::GetSiegeQuestType (SiegeFortressMgr.h).
// sub_6317D0 (attacker in eax; the manager, the character and the damage pushed).
// CSiegeFortressMgr::AddQuestDamage (SiegeFortressMgr.h).
// sub_635290 (the manager, the attacker and the killed character pushed): a kill in a siege.
// CSiegeFortressMgr::Sub635290 (SiegeFortress.h).
// sub_631050 (all pushed): the kill of a character with a siege quest type.
// CSiegeFortressMgr::OnQuestKill (SiegeFortressMgr.h).

// ---------------------------------------------------------------------------------------------
// Provided by the other parts: what the enemy and attack check slots call.

class CBattleArenaManager;
class CFlagWorldManager;
class CGameWorldMgr;
class CGObjPC;
class CSiegeFortress;

// sub_667700 is CBattleArenaManager::IsArenaInPlay (BattleArenaInfoFlag.h, chunk 110).
// sub_64A6F0: CFlagWorldManager::GetState (FlagWorld.h).
// sub_60E4D0: PC_TRIJOB_BLOCK::GetSafeTradeStatus (GObjPC.h).
// GS77: sub_5F89E0 (manager in esi, the world pushed): a siege world allows the attack of the
// fortress gate (CGObjPC slot 395, 0x3046 when not).
// CGameWorldMgr::Sub5F89E0: GameWorldMgr.h.
// GS77: sub_5F87E0 (manager in ecx, the world / instance pushed): the open state of an instance
// world (the Seth temple teleport, sub_52B040).
// CGameWorldMgr::GetLayerUserCount (sub_5F87E0): EventArg.h.
// sub_60E690: PC_TRIJOB_BLOCK::WriteSafeTradeState (GObjPC.h).
// GS85: the DWORD +0x0C of a fortress: CSiegeFortressCommon::GetDword0C (SiegeFortress.h).
// sub_6560C0: CTimedJobManager::Update (TimedJob.h).

inline DWORD ForcedTarget_GetTargetID(void* pForced)
{
    return *(DWORD*)(*(BYTE**)((BYTE*)pForced + 0x18) + 0x28);
}

// ---------------------------------------------------------------------------------------------
// GObjCombat.cpp / GObjPC_Combat.cpp: the helpers of this part the other parts call.

// sub_52BBD0 (TypeID in eax; CGObjChar slot 394): a COS of TypeID 1-2-3-7.
BOOL TypeID_Is1_2_3_7(const WORD* pwTypeID);
// sub_52CA50 (error in eax; CSiegeWorldContextController::vf06): 0x18A2, FALSE.
BOOL SiegeWorldContext_RefuseJobMode(WORD* pwError);

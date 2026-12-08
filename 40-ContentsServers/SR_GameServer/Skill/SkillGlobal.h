#pragma once

#include <winsock2.h>
#include <windows.h>
#include <deque>
#include <list>

#include "ServerCommon/RefData/RefRecords.h"    // RefSkill

class CGObjChar;

class CSkillData;

class CSkillAction;

// SkillGlobal.cpp (skill\SkillGlobal.cpp): the skill system's globals and its start (sub_5893E0:
// the parameters of every reference skill, the level chains, the basic attacks of the weapons,
// the IDs of the skill actions), the action handler table (SkillActionHandler) and the kind
// tests of a skill's parameters.

// ---------------------------------------------------------------------------------------------
// The parameters of a skill. CSkillData is the RefSkill of the reference data (RefRecords.h,
// 0x5AC bytes): the _RefSkill row (0x230 bytes; Param1 at +0x168 is the action kind, Param2 ..
// Param50 the coded parameters) followed by the pointers sub_587630 sets
// (RefSkill::m_apParamValue: for every known code the pointer to its values, the DWORD after the
// code, at a fixed offset, NULL when the skill has no such parameter) and the four links. The
// offsets below name the places; the readers go through the RefSkill members.

enum
{
    SKILLDATA_PARAM_FIRST   = 0x16C,    // Param2
    SKILLDATA_PTR_FIRST     = 0x230,    // the parsed pointers (0x37C bytes cleared)
    SKILLDATA_PTR_SIZE      = 0x37C,
    SKILLDATA_PREV_LEVEL    = 0x59C,    // the skill of the group one level lower
    SKILLDATA_NEXT_LEVEL    = 0x5A0,    // the skill of the group one level higher
    SKILLDATA_CHAIN         = 0x5A4,    // the skill of Basic_ChainCode
    SKILLDATA_CHAINED_FROM  = 0x5A8,    // the skill whose Basic_ChainCode this one is
};

// The places of the parsed codes (by offset; efr1 .. 3 by the first value of 'efr', setv / reqi
// five slots each, GET_ the second value of 'getv').
enum
{
    SKILLPTR_att             = 0x230,
    SKILLPTR_pdmg            = 0x234,
    SKILLPTR_pdm2            = 0x238,
    SKILLPTR_ko              = 0x23C,
    SKILLPTR_da              = 0x240,
    SKILLPTR_cr              = 0x244,
    SKILLPTR_ck              = 0x248,
    SKILLPTR_hr              = 0x24C,
    SKILLPTR_ru              = 0x250,
    SKILLPTR_kb              = 0x254,
    SKILLPTR_saps            = 0x258,
    SKILLPTR_defp            = 0x25C,
    SKILLPTR_defr            = 0x260,
    SKILLPTR_spda            = 0x264,
    SKILLPTR_ar              = 0x268,
    SKILLPTR_dar             = 0x26C,
    SKILLPTR_odar            = 0x270,
    SKILLPTR_ao              = 0x274,
    SKILLPTR_br              = 0x278,
    SKILLPTR_er              = 0x27C,
    SKILLPTR_dura            = 0x280,
    SKILLPTR_onff            = 0x284,
    SKILLPTR_mc              = 0x288,
    SKILLPTR_efr1            = 0x28C,
    SKILLPTR_efr2            = 0x290,
    SKILLPTR_efr3            = 0x294,
    SKILLPTR_eshp            = 0x298,
    SKILLPTR_esht            = 0x29C,
    SKILLPTR_cnsm            = 0x2A0,
    SKILLPTR_rhru            = 0x2A4,
    SKILLPTR_dcmp            = 0x2A8,
    SKILLPTR_hpi             = 0x2AC,
    SKILLPTR_mpi             = 0x2B0,
    SKILLPTR_pw              = 0x2B4,
    SKILLPTR_hste            = 0x2B8,
    SKILLPTR_hst2            = 0x2BC,
    SKILLPTR_hst3            = 0x2C0,
    SKILLPTR_tctc            = 0x2C4,
    SKILLPTR_hitm            = 0x2C8,
    SKILLPTR_rpkt            = 0x2CC,
    SKILLPTR_irgc            = 0x2D0,
    SKILLPTR_apru            = 0x2D4,
    SKILLPTR_apau            = 0x2D8,
    SKILLPTR_terd            = 0x2DC,
    SKILLPTR_thrd            = 0x2E0,
    SKILLPTR_tpdd            = 0x2E4,
    SKILLPTR_tpad            = 0x2E8,
    SKILLPTR_tele            = 0x2EC,
    SKILLPTR_tel2            = 0x2F0,
    SKILLPTR_tel3            = 0x2F4,
    SKILLPTR_bgra            = 0x2F8,
    SKILLPTR_reat            = 0x2FC,
    SKILLPTR_real            = 0x300,
    SKILLPTR_pola            = 0x304,
    SKILLPTR_summ            = 0x308,
    SKILLPTR_fz              = 0x30C,
    SKILLPTR_fb              = 0x310,
    SKILLPTR_es              = 0x314,
    SKILLPTR_bu              = 0x318,
    SKILLPTR_ps              = 0x31C,
    SKILLPTR_zb              = 0x320,
    SKILLPTR_heal            = 0x324,
    SKILLPTR_mwhh            = 0x328,
    SKILLPTR_mwmh            = 0x32C,
    SKILLPTR_resu            = 0x330,
    SKILLPTR_cura            = 0x334,
    SKILLPTR_pmhp            = 0x338,
    SKILLPTR_pmmp            = 0x33C,
    SKILLPTR_pmdg            = 0x340,
    SKILLPTR_pmdp            = 0x344,
    SKILLPTR_php1            = 0x348,
    SKILLPTR_pmp1            = 0x34C,
    SKILLPTR_pao             = 0x350,
    SKILLPTR_ssou            = 0x354,
    SKILLPTR_cbuf            = 0x358,
    SKILLPTR_nbuf            = 0x35C,
    SKILLPTR_bbuf            = 0x360,
    SKILLPTR_pcdu            = 0x364,
    SKILLPTR_chcr            = 0x368,
    SKILLPTR_cmcr            = 0x36C,
    SKILLPTR_lnks            = 0x370,
    SKILLPTR_lks2            = 0x374,
    SKILLPTR_lkcp            = 0x378,
    SKILLPTR_ovl2            = 0x37C,
    SKILLPTR_scls            = 0x380,
    SKILLPTR_puls            = 0x384,
    SKILLPTR_setv            = 0x388,
    SKILLPTR_reqc            = 0x39C,
    SKILLPTR_reqi            = 0x3A0,
    SKILLPTR_reqn            = 0x3B4,
    SKILLPTR_reqa            = 0x3B8,
    SKILLPTR_atca            = 0x3BC,
    SKILLPTR_pwtt            = 0x3C0,
    SKILLPTR_mwtt            = 0x3C4,
    SKILLPTR_tant            = 0x3C8,
    SKILLPTR_tnt2            = 0x3CC,
    SKILLPTR_dtnt            = 0x3D0,
    SKILLPTR_pwdt            = 0x3D4,
    SKILLPTR_mwdt            = 0x3D8,
    SKILLPTR_dmgt            = 0x3DC,
    SKILLPTR_lkdh            = 0x3E0,
    SKILLPTR_dru             = 0x3E4,
    SKILLPTR_dru2            = 0x3E8,
    SKILLPTR_expi            = 0x3EC,
    SKILLPTR_stri            = 0x3F0,
    SKILLPTR_inti            = 0x3F4,
    SKILLPTR_abir            = 0x3F8,
    SKILLPTR_tkss            = 0x3FC,
    SKILLPTR_lfst            = 0x400,
    SKILLPTR_mwhs            = 0x404,
    SKILLPTR_tran            = 0x408,
    SKILLPTR_curt            = 0x40C,
    SKILLPTR_curl            = 0x410,
    SKILLPTR_rcur            = 0x414,
    SKILLPTR_dmgr            = 0x418,
    SKILLPTR_abnb            = 0x41C,
    SKILLPTR_dtt             = 0x420,
    SKILLPTR_dttp            = 0x424,
    SKILLPTR_hide            = 0x428,
    SKILLPTR_dcri            = 0x42C,
    SKILLPTR_se              = 0x430,
    SKILLPTR_rt              = 0x434,
    SKILLPTR_sl              = 0x438,
    SKILLPTR_fe              = 0x43C,
    SKILLPTR_my              = 0x440,
    SKILLPTR_bl              = 0x444,
    SKILLPTR_stns            = 0x448,
    SKILLPTR_dn              = 0x44C,
    SKILLPTR_st              = 0x450,
    SKILLPTR_ds              = 0x454,
    SKILLPTR_ca              = 0x458,
    SKILLPTR_cssr            = 0x45C,
    SKILLPTR_csit            = 0x460,
    SKILLPTR_cspd            = 0x464,
    SKILLPTR_csmd            = 0x468,
    SKILLPTR_cshp            = 0x46C,
    SKILLPTR_csmp            = 0x470,
    SKILLPTR_tb              = 0x474,
    SKILLPTR_lkdr            = 0x478,
    SKILLPTR_lkag            = 0x47C,
    SKILLPTR_lkdd            = 0x480,
    SKILLPTR_thld            = 0x484,
    SKILLPTR_tcmd            = 0x488,
    SKILLPTR_hntp            = 0x48C,
    SKILLPTR_skc             = 0x490,
    SKILLPTR_slcc            = 0x494,
    SKILLPTR_pchr            = 0x498,
    SKILLPTR_qest            = 0x49C,
    SKILLPTR_trap            = 0x4A0,
    SKILLPTR_msch            = 0x4A4,
    SKILLPTR_mcap            = 0x4A8,
    SKILLPTR_rmut            = 0x4AC,
    SKILLPTR_efta            = 0x4B0,
    SKILLPTR_alcu            = 0x4B4,
    SKILLPTR_luck            = 0x4B8,
    SKILLPTR_mstc            = 0x4BC,
    SKILLPTR_mscc            = 0x4C0,
    SKILLPTR_msid            = 0x4C4,
    SKILLPTR_gdr             = 0x4C8,
    SKILLPTR_dgmp            = 0x4CC,
    SKILLPTR_hwir            = 0x4D0,
    SKILLPTR_GET_E1SA        = 0x4D4,
    SKILLPTR_GET_E2SA        = 0x4D8,
    SKILLPTR_GET_E2AA        = 0x4DC,
    SKILLPTR_GET_E2AH        = 0x4E0,
    SKILLPTR_GET_WIMD        = 0x4E4,
    SKILLPTR_GET_WIRU        = 0x4E8,
    SKILLPTR_GET_EAAT        = 0x4EC,
    SKILLPTR_GET_COAT        = 0x4F0,
    SKILLPTR_GET_FIAT        = 0x4F4,
    SKILLPTR_GET_LIAT        = 0x4F8,
    SKILLPTR_GET_RPDU        = 0x500,
    SKILLPTR_GET_RPTU        = 0x504,
    SKILLPTR_GET_RPBU        = 0x508,
    SKILLPTR_GET_CBRA        = 0x50C,
    SKILLPTR_GET_CBAT        = 0x510,
    SKILLPTR_GET_STSP        = 0x514,
    SKILLPTR_GET_STDU        = 0x518,
    SKILLPTR_GET_DGAT        = 0x51C,
    SKILLPTR_GET_DGHR        = 0x520,
    SKILLPTR_GET_DGAA        = 0x524,
    SKILLPTR_GET_DTAT        = 0x528,
    SKILLPTR_GET_DTDR        = 0x52C,
    SKILLPTR_GET_BLAT        = 0x530,
    SKILLPTR_GET_BSHP        = 0x534,
    SKILLPTR_GET_SAAA        = 0x538,
    SKILLPTR_GET_TRAA        = 0x53C,
    SKILLPTR_GET_MUAT        = 0x540,
    SKILLPTR_GET_MUER        = 0x544,
    SKILLPTR_GET_MUCR        = 0x548,
    SKILLPTR_GET_DSER        = 0x54C,
    SKILLPTR_GET_DSCR        = 0x550,
    SKILLPTR_GET_BDMD        = 0x554,
    SKILLPTR_GET_HLRU        = 0x558,
    SKILLPTR_GET_HLMD        = 0x55C,
    SKILLPTR_GET_HLAT        = 0x560,
    SKILLPTR_GET_HLFS        = 0x564,
    SKILLPTR_GET_HLMI        = 0x568,
    SKILLPTR_GET_HLBP        = 0x56C,
    SKILLPTR_GET_HLSM        = 0x570,
    SKILLPTR_GET_MAAT        = 0x574,
    SKILLPTR_fitp            = 0x578,
    SKILLPTR_mom             = 0x57C,
    SKILLPTR_expu            = 0x580,
    SKILLPTR_spi             = 0x584,
    SKILLPTR_hwit            = 0x588,
    SKILLPTR_bldr            = 0x58C,
    SKILLPTR_msr             = 0x590,
    SKILLPTR_nmf             = 0x594,
    SKILLPTR_nmh             = 0x598,
};

// The parameter pointer of the SKILLPTR_* place nOffset.
inline const DWORD* SkillData_Ptr(const CSkillData* pSkill, int nOffset)
{
    return reinterpret_cast<const RefSkill*>(pSkill)->ParamValueAt(nOffset);
}

// The links of a skill (RefSkill +0x59C .. +0x5A8).
inline const CSkillData* SkillData_PrevLevel(const CSkillData* pSkill)
{
    return reinterpret_cast<const CSkillData*>(
        reinterpret_cast<const RefSkill*>(pSkill)->m_pPrevLevel);
}

inline const CSkillData* SkillData_NextLevel(const CSkillData* pSkill)
{
    return reinterpret_cast<const CSkillData*>(
        reinterpret_cast<const RefSkill*>(pSkill)->m_pNextLevel);
}

inline const CSkillData* SkillData_ChainedFrom(const CSkillData* pSkill)
{
    return reinterpret_cast<const CSkillData*>(
        reinterpret_cast<const RefSkill*>(pSkill)->m_pChainedFrom);
}

// The kinds of a parsed code (the table of sub_587630).
enum
{
    SKILLPARAM_PTR      = 0,    // the pointer to the values
    SKILLPARAM_FLAGS    = 1,    // the pointer; a first value 4 / 8 / 12 gets bits 1 | 2, a first
                                // value 1 / 2 / 3 bits 4 | 8
};

// sub_587630 (skill in esi): parses Param2 .. Param50 of the skill into the pointers +0x230 ..
// +0x5AB (0x16C on, at most 50 DWORDs; 0xC63F60 / 0xC826BC hold the count and the position).
// eax: the last position, the position of 'ssou' (the parse ends there) or BSAssertFail's result
// when the five 'reqi' / 'setv' slots are taken.
INT_PTR SkillData_ParseParams(CSkillData* pSkill);

extern DWORD g_nSkillParamCount;            // 0xC63F60 (1 statically)

extern const DWORD* g_pSkillParamPos;       // 0xC826BC

// sub_589D20 (skill in eax): TRUE for a skill that hurts its target (any of the damage or
// state-effect parameters) and has no 'abnb'.
BOOL SkillData_589D20(const CSkillData* pSkill);

// sub_589EE0 (skill in eax): TRUE with one of the pointers +0x248, +0x400, +0x234, +0x238.
BOOL SkillData_589EE0(const CSkillData* pSkill);

// sub_589F10 (skill in eax): TRUE for a skill with a state-effect parameter (the list of
// sub_589D20 without its first entries) and without +0x230.
BOOL SkillData_589F10(const CSkillData* pSkill);

// ---------------------------------------------------------------------------------------------
// The actions of a skill (Param1, +0x168): the handler of the kind gets the event of the action
// (ebx), the character (esi) and the action (edi).

typedef int (__cdecl* SKILL_ACTION_HANDLER)(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                            int nZero);

// 0xC63C7C: kinds 0, 1, 3 and 4 have a handler.
extern SKILL_ACTION_HANDLER g_apfnSkillActionHandler[7];

// 0xC826B8: the kind of the last action handled.
extern DWORD g_dwSkillActionKind;

// SkillActionHandler (0x589B50; event in ebx, action in edi, character in esi): 1 without an
// action; the result of the kind's handler; 2 (a player is disconnected) for kind 4 without an
// event ("Macro Detected!") and for a kind without a handler ("ActionList empty!").
int SkillActionHandler(int nEvent, CGObjChar* pChar, CSkillAction* pAction);

// ---------------------------------------------------------------------------------------------
// The start of the skill system

// The basic attack of a weapon kind (0xC82638, 32 entries cleared by sub_5893E0): 1 punch, 2 / 3
// Chinese sword and blade, 4 / 5 spear and glaive, 6 bow, 7 European sword, 8 two-handed sword,
// 9 axe, 10 warlock wand, 11 staff, 12 crossbow, 13 dagger, 14 harp, 15 cleric wand.
extern DWORD g_adwBasicAttackSkillID[32];

extern DWORD g_dwChFortressWeaponSkillID;   // 0xC8262C SKILL_CH_FORTRESSWEAPON

extern DWORD g_dwEuFortressWeaponSkillID;   // 0xC82630 SKILL_EU_FORTRESSWEAPON

extern DWORD g_dwAutoMobRefObjID;           // 0xC82628 MOB_AUTOMOB

// 0xCE266C: the skills SKILL_OP_HARMONY_A_01 (sub_589390).
extern std::list<CSkillData*> g_listHarmonySkill;

// The IDs of the skill actions (0xCE2650; dynamic initializer sub_587310, atexit sub_587390):
// the free IDs from dwNextID on, grown by dwGrowCount when they run low (sub_5A9420).
struct SKILL_ACTION_ID_POOL
{
    DWORD               dwGrowCount;        // +00 5000, 50000 after sub_5893E0
    DWORD               dwNextID;           // +04 1
    std::deque<DWORD>   deqFree;            // +08

    SKILL_ACTION_ID_POOL()
    {
        dwNextID = 1;
        dwGrowCount = 5000;
    }
};

extern SKILL_ACTION_ID_POOL g_SkillActionIDPool;

// sub_5873E0 (count in edi): the next nCount IDs (0 skipped) become free; eax: the new next ID.
DWORD SkillActionIDPool_Grow(DWORD nCount);

// sub_5A9420 (__cdecl; sTargetHitResult.cpp): a free action ID. The pool grows by dwGrowCount
// when it is empty or holds less than a fifth of dwGrowCount; still empty asserts (BSAssertFail)
// and front() throws the deque's out_of_range. An ID 0 asserts too (and is returned).
DWORD SkillActionIDPool_Pop();

// sub_589390 (__cdecl): a SKILL_OP_HARMONY_A_01 skill goes into g_listHarmonySkill.
void SkillData_RegisterHarmony(CSkillData* pSkill);

// sub_5893E0 (InitializeGame): the parameters of every skill (Action_CastingTime +=
// Action_PreparingTime, ReqCast_Weapon1/2 asserted), the level and chain links, the basic
// attacks, 500000 action IDs and MOB_AUTOMOB.
void SkillSystem_Initialize();

// ---------------------------------------------------------------------------------------------
// SkillEngage.cpp

// CheckSkillPreEngageCondition_2_wrap (0x58D8D0; action in eax): CheckSkillPreEngageCondition_2
// of the action's target block (+0x14) and skill (+0x18 -> +8); the kind is a BYTE.
WORD CheckSkillPreEngageCondition_2_wrap(CSkillAction* pAction, CGObjChar* pChar, int nKind);

// EngageSkill (0x593540; character in eax, action in edi): SkillEngage.h lists its parts.
void EngageSkill(CGObjChar* pChar, CSkillAction* pAction);

class CGObjChar;

class CSkillData;

class CSkillAction;

class CMsg;

// SkillAction*.cpp: the handlers of the action kinds (g_apfnSkillActionHandler, SkillGlobal.h)
// and their helpers: the event of an action (ebx of SkillActionHandler) runs the stage of the
// cast (0 the check of the request, 3 the engage, 4 / 5 the hits, 6 the end ...).

// ---------------------------------------------------------------------------------------------
// Provided by GS65: CSkillAction, as far as the handlers read it. +0x14 the target block
// (sub_5AA0B0: +08 skill ID, +0C flags, +10 target ID, +3C the targets), +0x18 the parameter
// block (+08 the skill, +0C the action ID, +10 / +14 the costs, +18 a flag, +20 the state ...).

inline BYTE* SkillAction_Targets(CSkillAction* pAction)
{
    return *(BYTE**)((BYTE*)pAction + 0x14);
}

inline BYTE* SkillAction_Params(CSkillAction* pAction)
{
    return *(BYTE**)((BYTE*)pAction + 0x18);
}

inline const CSkillData* SkillAction_GetSkill(CSkillAction* pAction)
{
    return *(const CSkillData**)(SkillAction_Params(pAction) + 8);
}

// ---------------------------------------------------------------------------------------------
// The handlers (SKILL_ACTION_HANDLER)

// CheckSkillPreEngageCondition (0x586700): kind 0.
int __cdecl CheckSkillPreEngageCondition(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                         int nZero);

// sub_5857B0: kind 1.
int __cdecl SkillActionHandler_Kind1(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);

// sub_5830B0: kind 3.
int __cdecl SkillActionHandler_Kind3(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);

// sub_587260: kind 4 (3 engage and add the action to the character's skill block, 4 / 5 1, 6
// sub_587210, others asserted, 1).
int __cdecl SkillActionHandler_Kind4(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);

// ---------------------------------------------------------------------------------------------
// The helpers (SkillAction.cpp, SkillAction_Kind*.cpp)

class CGObjRelation;

class CGObjRelationMgr;

// sub_587210 (action in ecx, character in edx): the end (event 6) of a kind 4 action: 'dmgr'
// clears +0xC34 of the character, 'real' goes back through sub_59DF20 (its eax), else eax is the
// skill.
INT_PTR SkillAction_587210(CSkillAction* pAction, CGObjChar* pChar);

// sub_5875D0 (owner in eax, key pushed; sub_58CA60, sub_5A0650): the value of the key in the
// std::map<DWORD, void*> at +4 of the owner, NULL without one.
void* SkillOwnerMap_Find(BYTE* pOwner, DWORD dwKey);

// sub_582750 (character in eax, action pushed; sub_5830B0): the summoned object of the action
// hits its target with the fixed damage of 'summ' every interval (0x30D1 to the region).
void SkillAction_SummonTick(CGObjChar* pChar, CSkillAction* pAction);

// sub_5829D0 (__cdecl; sub_5830B0): the end of an action (state +0x20 of the parameter block 1
// done, 2 cancelled): its summon or area buff, the marks on the skill block, HP / MP caps. 3.
int SkillAction_End(CGObjChar* pChar, CSkillAction* pAction);

// sub_585730 (result in eax, message in ebx), sub_5856D0 (target in eax, message in ecx),
// sub_5855F0 (hit in eax, message in esi): the attack result into the message; eax the message.
CMsg* SkillResult_Write(BYTE* pResult, CMsg* pMsg);

CMsg* SkillResultTarget_Write(BYTE* pTarget, CMsg* pMsg);

CMsg* SkillResultHit_Write(const BYTE* pHit, CMsg* pMsg);

// sub_5862B0 (place in eax, message in esi): the region (+6) and the position (+8).
CMsg* SkillPlace_Write(const BYTE* pPlace, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// The skill block of a character (CGObjChar +0xA30): CGCharSkillBlock::FindBuff (sub_59EF90) /
// AddAction (sub_59E220) (GCharSkillBlock.h), Buff_End (sub_59EFF0): GSkillObject.h.

// sub_59DF20: CGCharSkillBlock::UpdateStatusResist (edi the second value of 'real', ebx the
// third: the level, esi 1).
// sub_59DE00 (block in edx, value in edi, the parameter block or NULL in esi):
// CGCharSkillBlock::UpdateFlags.
// sub_59DC00 / sub_59E3C0 / sub_59E350 / sub_59E430: CGCharSkillBlock::SetOverlapBits /
// RemoveBreakable / RemoveLink / RemovePartyLink (GCharSkillBlock.h).

// The manager 0xD6A9B4 (GetSingleton_D6A9B4, GameExtern.h): CManager_D6A9B4::HasRefObj /
// GetFixedDamage (sub_6159E0 / sub_615A20, Manager_D6A9B4.h), the monsters with a fixed damage.

// sub_5862E0 (first in eax, action in ebx, character in edi; 'tel2', 'tel3' pushed): the
// destination of a moving attack ('tele' / 'tel2' / 'tel3'); 1 and the place in the parameter
// block, 0 when there is no target or the move is refused.
int SkillAction_CalcMoveDest(const DWORD* pTel, CSkillAction* pAction, CGObjChar* pChar,
                             const DWORD* pTel2, const DWORD* pTel3);

// ---------------------------------------------------------------------------------------------
// Provided by GS62 / GS63 / GS65 / GS90

// sub_59AE10 / sub_59E8F0: CGCharSkillBlock::SendResult / SendCastStart (GCharSkillBlock.h).
// sub_5AA270: a place block (+6 region, +8 .. +10 the integer position) from its pool.
BYTE* SkillPlace_New();

// sub_64C700 (the cool times of a player at +0x1F40 in ecx, skill in edx): the reuse delay
// starts; PC_BLOCK_1F40::StartSkillCoolTime (CoolTime.h).
// sub_5AA2D0: a flight block (+8 the start tick, +0xC the flight time) from its pool.
BYTE* SkillFlight_New();

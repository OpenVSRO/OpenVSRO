#pragma once

#include <windows.h>

#include "GameSingleton.h"
#include "BSLib/SingletonT.h"

class CFormulae;
class CGObjChar;
class CSkillData;
class CGameReferenceData;

// 0xD6A8E4
#define g_pFormulae (CSingletonT<CFormulae>::ms_pInstance)

// The defence block of an object that is attacked with a fixed defence (40EBE0 / 40EEF0):
// the attack flags it takes (SKILL_ATTACK_PHYSICAL / _MAGICAL), the defence subtracted and the
// defence rate (percent) the attack is divided by.
struct FORMULA_DEFENCE
{
    DWORD   dwFlags;        // +00
    DWORD   dw04;           // +04
    DWORD   dwDefence;      // +08
    DWORD   dwDefenceRate;  // +0C
};

// The fixed damage of an attack without a skill (40F1B0 / 40F3D0).
struct FORMULA_FIXED_DAMAGE
{
    DWORD   adw00[3];       // +00
    DWORD   dwPhysical;     // +0C
    DWORD   dwMagical;      // +10
};

// The combat and experience formulas of the game server (the static object 0xCC3F8C, only a
// vtable). The formulas use no member; the callers reach them through the singleton. The
// original passes most arguments in registers; the order here is the one of the description.
// Damage results are clamped to 0 .. 16777215, attack points to 0 .. 999999. Float locals of
// the original are float here too (the results are rounded where the binary stores them).
class CFormulae : public CSingletonT<CFormulae>
{
public:
    // Dynamic initializer 0x40da70 / sub_40DB00 (vf00 0x40dae0)
    CFormulae() {}
    virtual ~CFormulae() {}                                                 // 0

    // --- attack points ------------------------------------------------------------------
    // sub_40DA20: the attack rate of a monster (slot 192: 0 -> 1.0, 1 -> 1.2; x1.5 when the
    // low nibble of +0x1CD8 is 6).
    float GetMobAttackRate(CGObjChar* pChar) const;
    // sub_40DB50 / sub_40DC10: the minimum (bMax 0) or maximum attack point of the character
    // (parameters 13 / 14, 15 / 16) plus the range of the skill.
    float GetPhyAttackPoint(CGObjChar* pChar, BOOL bMax, const CSkillData* pSkill) const;
    float GetMagAttackPoint(CGObjChar* pChar, BOOL bMax, const CSkillData* pSkill) const;
    // sub_40DCE0 / sub_40DFF0: the attack power of the skill, a random place between the
    // attack points (rate of GetAttackRate, buff parameters of the skill).
    float CalcPhyAttackPower(const CSkillData* pSkill, CGObjChar* pAttacker, CGObjChar* pTarget,
                             BYTE byBonus) const;
    float CalcMagAttackPower(const CSkillData* pSkill, CGObjChar* pAttacker, CGObjChar* pTarget,
                             BYTE byBonus) const;

    // --- damage -------------------------------------------------------------------------
    // sub_40E450 / sub_40E830: the damage of the skill against a character. byFlags: 0x02
    // double critical (physical only), 0x04 critical, 0x08 add parameter 0x524 (physical
    // only), 0x20 ignore the defence. pTargetSkill: the skill data whose attack flags select
    // the resistance of the target.
    int CalcPhyDamage(const CSkillData* pSkill, CGObjChar* pTarget, BYTE byFlags,
                      CGObjChar* pAttacker, BYTE byBonus, const CSkillData* pTargetSkill) const;
    int CalcMagDamage(const CSkillData* pSkill, CGObjChar* pTarget, BYTE byFlags,
                      CGObjChar* pAttacker, BYTE byBonus, const CSkillData* pTargetSkill) const;
    // sub_40EBE0 / sub_40EEF0: the damage of the skill against an object with a fixed defence.
    int CalcPhyDamageToObject(const CSkillData* pSkill, CGObjChar* pAttacker, CGObjChar* pTarget,
                              DWORD dwFlags, BYTE byBonus, const FORMULA_DEFENCE* pDefence) const;
    int CalcMagDamageToObject(const CSkillData* pSkill, CGObjChar* pAttacker, CGObjChar* pTarget,
                              DWORD dwFlags, BYTE byBonus, const FORMULA_DEFENCE* pDefence) const;
    // sub_40F1B0 / sub_40F3D0: a fixed damage against the target (no skill).
    int CalcPhyFixedDamage(CGObjChar* pTarget, CGObjChar* pAttacker,
                           const FORMULA_FIXED_DAMAGE* pDamage, BYTE byBonus) const;
    int CalcMagFixedDamage(CGObjChar* pTarget, CGObjChar* pAttacker,
                           const FORMULA_FIXED_DAMAGE* pDamage, BYTE byBonus) const;

    // --- other skill values -------------------------------------------------------------
    // sub_40F5F0: *pnBase plus the parameter, lowered by 2.5% per level the target is above
    // the attacker (at least 10% of the value).
    int CalcLevelReducedValue(const DWORD* pdwParamID, CGObjChar* pTarget, const int* pnBase,
                              CGObjChar* pAttacker) const;
    // sub_40F6F0: the percent of the maximum HP.
    int GetMaxHPPercent(CGObjChar* pChar, const DWORD* pdwPercent) const;
    // sub_40F750: the amount the attacker takes from the target's HP and gets back.
    int CalcAbsorb(const CSkillData* pSkill, CGObjChar* pTarget, CGObjChar* pAttacker,
                   BYTE byPercent) const;
    // sub_40F890: a random value from 5 x level up to 10 x level.
    int RandomByLevel(CGObjChar* pChar) const;
    // sub_40F8D0 / sub_40F930: a random value of the parameter ranges 191 .. 190 / 193 .. 192.
    int RandomParamRangeA(CGObjChar* pChar) const;
    int RandomParamRangeB(CGObjChar* pChar) const;
    // sub_40F990: the value of the type (2 .. 16) from those ranges; 1 for other types.
    int CalcValueByType(CGObjChar* pChar, WORD wType) const;
    // sub_40FCB0: 2a / (a + level) x b, 0 .. 75.
    BYTE CalcLevelShareRate(CGObjChar* pChar, DWORD dwA, DWORD dwB) const;

    // --- rates --------------------------------------------------------------------------
    // sub_40FD60: 3% per level a is above b, 0 .. 0.3.
    float GetLevelAdvantage(CGObjChar* pA, CGObjChar* pB) const;
    // sub_40FDD0: the attack rate (percent, 10 .. 90) of the attacker against the target
    // (parameter 11 of the attacker against 9 of the target).
    float GetAttackRate(CGObjChar* pTarget, CGObjChar* pAttacker) const;
    // sub_40FE60: the band of a - b (0: -3 .. 10, 1: above 10, 2: below -3).
    static int GetLevelBand(BYTE byA, BYTE byB);
    // sub_40FE90: the grade of a - b (0: 4 and more, 1: 1 .. 3, 2: -3 .. 0, 3: -6 .. -4,
    // 4: below -6).
    static int GetLevelGrade(BYTE byA, BYTE byB);
    // sub_40FED0: the experience rate of the level difference (0.1 .. 1.0); pReceiver gets
    // the experience of pSource.
    float GetExpLevelRate(CGObjChar* pReceiver, CGObjChar* pSource) const;
    // sub_40FFE0: the level bonus of the experience (1.0 .. 4.0).
    float GetExpBonusRate(CGObjChar* pSource, CGObjChar* pReceiver) const;

    // --- experience ---------------------------------------------------------------------
    // sub_410110: the experience pReceiver gets for fDamage of pSource's HP (*pfFull: the
    // experience of the whole HP); 0 without damage or for other receivers, at least 1.
    unsigned __int64 CalcExp(CGObjChar* pSource, float* pfFull, CGObjChar* pReceiver,
                             float fDamage) const;
    // sub_410370: 3 x the level value of a player (0 for other characters).
    int GetPCLevelValue(CGObjChar* pChar) const;
    // sub_4103E0: the level value of b scaled by b / a (0.5 .. 1.5), halved for slot 71 = 1.
    int CalcLevelValueRate(CGObjChar* pA, CGObjChar* pB) const;
    // sub_410520: the value by the kind of slot 71 (1: 0.8 or 0.5, 2: 0.4, 3: 1.0).
    int CalcValueByKind(CGObjChar* pChar, __int64 nValue) const;
    // sub_4105D0: the experience between two players (level data of the lower one).
    int CalcPCExp(CGObjChar* pA, CGObjChar* pB) const;
    // sub_4106B0: the skill experience pReceiver gets for fDamage of pSource's HP.
    int CalcSkillExp(CGObjChar* pReceiver, CGObjChar* pSource, float fDamage) const;
    // sub_410880: a value of the level difference and the monster rarity (*pdwKind 1, 5 for
    // rarity 3 / 8); scaled by parameter 184 of b.
    WORD CalcLevelWeight(CGObjChar* pA, CGObjChar* pB, DWORD* pdwKind) const;
    // sub_410A00 / sub_410AB0: the attack rate of a player's strength / intelligence
    // (parameters 1 / 2) for the level, 0 .. 1.2 (1.0 for other characters).
    float GetStrRate(CGObjChar* pChar) const;
    float GetIntRate(CGObjChar* pChar) const;
    // sub_410B40: the cost of wCount of the type.
    static int GetCountCost(BYTE byType, WORD wCount);
    // sub_410BB0: the resistance rate of the target for the attack flags of both skills.
    float GetResistRate(DWORD dwAttackFlags, DWORD dwTargetFlags, CGObjChar* pTarget) const;
    // sub_410C20: the reference parameter of the attack flags (0x88 .. 0x8B).
    float GetAttackTypeRate(DWORD dwFlags, CGObjChar* pChar) const;
    // sub_410C80 / sub_410DF0 / sub_410EA0 / sub_410F10: the sums over the lower levels of a
    // skill and over levels.
    int SumSkillLevelCost(const BYTE* pSkill, BYTE byLevel, CGObjChar* pChar) const;
    int SumLevelCost(CGObjChar* pChar, BYTE byFrom, BYTE byTo) const;
    int SumSkillLevelValue(const BYTE* pSkill, BYTE byLevel, BOOL bFull) const;
    static int __stdcall SumLevelDataValue(BYTE byFrom, BYTE byTo, BOOL bFull);
    // sub_410FD0: 1.0 when a >= b, otherwise 0.5.
    static float GetReachedRate(int nA, int nB);
    // sub_411000 / sub_411080: the percent of the weapon's average attack (slot 6) for the
    // strength / intelligence rate.
    int CalcWeaponPhyValue(CGObjChar* pChar, DWORD dwPercent) const;
    int CalcWeaponMagValue(CGObjChar* pChar, DWORD dwPercent) const;
    // sub_4111F0: 10 x the level value / 8.
    static int GetLevelValue(CGameReferenceData* pRef, int nLevel);
};

C_ASSERT(sizeof(CFormulae) == 4);

// sub_411110
inline CFormulae* GetSingleton_CFormulae()
{
    return GameSingleton_Get(g_pFormulae);
}

#pragma once

#include <windows.h>
#include <string>

// _RefSkill row (560 bytes, the data of the CRefSkill record): RefSkill::InitMembers 0x4a43d0 /
// DestroyMembers 0x515670 are the implicit constructor / destructor; RefSkill::CopyFrom
// (0x4971d0) shows the offsets.
struct RefSkillRow
{
    BYTE             Service;                    // +0
    int              ID;                         // +4
    int              GroupID;                    // +8
    std::string      Basic_Code;                 // +C
    std::string      Basic_Name;                 // +28
    std::string      Basic_Group;                // +44
    int              Basic_Original;             // +60
    BYTE             Basic_Level;                // +64
    BYTE             Basic_Activity;             // +65
    int              Basic_ChainCode;            // +68
    int              Basic_RecycleCost;          // +6C
    int              Action_PreparingTime;       // +70
    int              Action_CastingTime;         // +74
    int              Action_ActionDuration;      // +78
    int              Action_ReuseDelay;          // +7C
    int              Action_CoolTime;            // +80
    int              Action_FlyingSpeed;         // +84
    BYTE             Action_Interruptable;       // +88
    int              Action_Overlap;             // +8C
    BYTE             Action_AutoAttackType;      // +90
    BYTE             Action_InTown;              // +91
    short            Action_Range;               // +92
    BYTE             Target_Required;            // +94
    BYTE             TargetType_Animal;          // +95
    BYTE             TargetType_Land;            // +96
    BYTE             TargetType_Building;        // +97
    BYTE             TargetGroup_Self;           // +98
    BYTE             TargetGroup_Ally;           // +99
    BYTE             TargetGroup_Party;          // +9A
    BYTE             TargetGroup_Enemy_M;        // +9B
    BYTE             TargetGroup_Enemy_P;        // +9C
    BYTE             TargetGroup_Neutral;        // +9D
    BYTE             TargetGroup_DontCare;       // +9E
    BYTE             TargetEtc_SelectDeadBody;   // +9F
    int              ReqCommon_Mastery1;         // +A0
    int              ReqCommon_Mastery2;         // +A4
    BYTE             ReqCommon_MasteryLevel1;    // +A8
    BYTE             ReqCommon_MasteryLevel2;    // +A9
    short            ReqCommon_Str;              // +AA
    short            ReqCommon_Int;              // +AC
    int              ReqLearn_Skill1;            // +B0
    int              ReqLearn_Skill2;            // +B4
    int              ReqLearn_Skill3;            // +B8
    BYTE             ReqLearn_SkillLevel1;       // +BC
    BYTE             ReqLearn_SkillLevel2;       // +BD
    BYTE             ReqLearn_SkillLevel3;       // +BE
    int              ReqLearn_SP;                // +C0
    BYTE             ReqLearn_Race;              // +C4
    BYTE             Req_Restriction1;           // +C5
    BYTE             Req_Restriction2;           // +C6
    BYTE             ReqCast_Weapon1;            // +C7
    BYTE             ReqCast_Weapon2;            // +C8
    short            Consume_HP;                 // +CA
    short            Consume_MP;                 // +CC
    short            Consume_HPRatio;            // +CE
    short            Consume_MPRatio;            // +D0
    BYTE             Consume_WHAN;               // +D2
    BYTE             UI_SkillTab;                // +D3
    BYTE             UI_SkillPage;               // +D4
    BYTE             UI_SkillColumn;             // +D5
    BYTE             UI_SkillRow;                // +D6
    std::string      UI_IconFile;                // +D8
    std::string      UI_SkillName;               // +F4
    std::string      UI_SkillToolTip;            // +110
    std::string      UI_SkillToolTip_Desc;       // +12C
    std::string      UI_SkillStudy_Desc;         // +148
    short            AI_AttackChance;            // +164
    BYTE             AI_SkillType;               // +166
    int              Param[50];                  // +168  Param1..Param50
};

C_ASSERT(sizeof(RefSkillRow) == (sizeof(void*) == 8 ? 600 : 560));

// The skill of the reference data (m_mapSkill): both servers allocate 0x5AC bytes per skill
// (CRefInstanceGenerator::LoadSkill SM 0x4a42a0 / GS 0x6B52B0; the ctor, SM 0x4a43d0 / GS
// 0x6B5390, constructs only the row, the dtor GS 0x71FFA0 destroys only the row) and copy the
// row into the first 560 bytes. The rest is the game server's parsed skill data
// (RefSkill::ParseParams GS 0x587630 clears all 0x37C bytes; skill\SkillGlobal.cpp sets the
// level / chain links); the shard manager never writes it.
struct RefSkill : RefSkillRow
{
    enum
    {
        PARAM_VALUE_FIRST = 0x230,              // byte offset of m_apParamValue[0]
        PARAM_VALUE_COUNT = 0xDB,
    };

    // The pointer to the values of a parsed code (the DWORD after the code in Param2 ..
    // Param50), NULL when the skill has no such code. The game server names the places by
    // their byte offset in the object (SKILLPTR_* of skill\SkillGlobal.h, 0x230 .. 0x598).
    const DWORD*     m_apParamValue[PARAM_VALUE_COUNT];  // +230
    RefSkill*        m_pPrevLevel;               // +59C  the skill of the group one level lower
    RefSkill*        m_pNextLevel;               // +5A0  the skill of the group one level higher
    RefSkill*        m_pChain;                   // +5A4  the skill of Basic_ChainCode
    RefSkill*        m_pChainedFrom;             // +5A8  the skill whose Basic_ChainCode this is

    // The parameter pointer at the byte offset nOffset (a SKILLPTR_* place).
    const DWORD*& ParamValueAt(int nOffset)
    {
        return m_apParamValue[(nOffset - PARAM_VALUE_FIRST) / 4];
    }

    const DWORD* ParamValueAt(int nOffset) const
    {
        return m_apParamValue[(nOffset - PARAM_VALUE_FIRST) / 4];
    }

    const DWORD* const* ParamSlotsAt(int nOffset) const
    {
        return &m_apParamValue[(nOffset - PARAM_VALUE_FIRST) / 4];
    }

    // Former free functions (R4b, RefSkill placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    DWORD GetDurationSec() const;                           // rewrite helper
    DWORD GetID() const;                                    // rewrite helper

#ifdef SR_GAMESERVER
    // The game server's skill engine (skill\SkillGlobal.cpp, ZoeZoeRnd.cpp).
    // sub_587630 (skill in esi): parses Param2 .. Param50 into m_apParamValue (0x16C on, at
    // most 50 DWORDs; 0xC63F60 / 0xC826BC hold the count and the position); the parse ends at
    // 'ssou' and asserts when the five 'reqi' / 'setv' slots are taken.
    void ParseParams();
    // sub_589390 (__cdecl): a SKILL_OP_HARMONY_A_01 skill goes into g_listHarmonySkill.
    void RegisterHarmony();
    // sub_589D20 (skill in eax): TRUE for a skill that hurts its target (any of the damage or
    // state-effect parameters) and has no 'abnb'.
    BOOL IsHurting() const;
    // sub_589EE0 (skill in eax): TRUE with 'ck', 'lfst', 'pdmg' or 'pdm2': the hit does not
    // give the target's shield a hit result of its own.
    BOOL PiercesShield() const;
    // sub_589F10 (skill in eax): TRUE for a skill with a state-effect parameter (the list of
    // IsHurting without its first entries) and without 'att'.
    BOOL HasStateEffect() const;
    // sub_5A1840 (skill in eax, other skill in ecx): TRUE when a byte of the other skill's
    // overlap is 29 and the same byte of pSkill is 29, or it is 35 and the byte is 35 or 29;
    // FALSE when either skill is NULL (the original tests both).
    static BYTE IsOverlappedBy(const RefSkill* pSkill, const RefSkill* pOther);
#endif
};

C_ASSERT(FIELD_OFFSET(RefSkill, m_apParamValue) == (sizeof(void*) == 8 ? 600 : 0x230));
C_ASSERT(FIELD_OFFSET(RefSkill, m_pPrevLevel) == (sizeof(void*) == 8 ? 2352 : 0x59C));
C_ASSERT(FIELD_OFFSET(RefSkill, m_pNextLevel) == (sizeof(void*) == 8 ? 2360 : 0x5A0));
C_ASSERT(FIELD_OFFSET(RefSkill, m_pChain) == (sizeof(void*) == 8 ? 2368 : 0x5A4));
C_ASSERT(FIELD_OFFSET(RefSkill, m_pChainedFrom) == (sizeof(void*) == 8 ? 2376 : 0x5A8));
C_ASSERT(sizeof(RefSkill) == (sizeof(void*) == 8 ? 2384 : 0x5AC));

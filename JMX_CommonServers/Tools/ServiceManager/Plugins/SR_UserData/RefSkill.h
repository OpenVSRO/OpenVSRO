#pragma once

#include <windows.h>
#include <string>

class CRefDataParser;

// A SkillData row, _RefSkill (RTTI RefSkill, vftable 0x100A78DC, 1 slot: Parse; 0x260 bytes).
// The Service column is read and dropped.
class RefSkill
{
public:
    // 0x10032750
    RefSkill();

    // 0x10027160
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwID; }

public:
    DWORD       m_dwID;                         // +4
    DWORD       m_dwGroupID;                    // +8
    std::string m_strBasic_Code;                // +C
    std::string m_strBasic_Name;                // +28
    std::string m_strBasic_Group;               // +44
    DWORD       m_dwBasic_Original;             // +60
    BYTE        m_byBasic_Level;                // +64
    BYTE        m_byBasic_Activity;             // +65
    DWORD       m_dwBasic_ChainCode;            // +68
    DWORD       m_dwBasic_RecycleCost;          // +6C
    DWORD       m_dwAction_PreparingTime;       // +70
    DWORD       m_dwAction_CastingTime;         // +74
    DWORD       m_dwAction_ActionDuration;      // +78
    DWORD       m_dwAction_ReuseDelay;          // +7C
    DWORD       m_dwAction_CoolTime;            // +80
    DWORD       m_dwAction_FlyingSpeed;         // +84
    DWORD       m_dwAction_Interruptable;       // +88
    DWORD       m_dwAction_Overlap;             // +8C
    DWORD       m_dwAction_AutoAttackType;      // +90
    DWORD       m_dwAction_InTown;              // +94
    DWORD       m_dwAction_Range;               // +98
    BYTE        m_byTarget_Required;            // +9C
    BYTE        m_byTargetType_Animal;          // +9D
    BYTE        m_byTargetType_Land;            // +9E
    BYTE        m_byTargetType_Building;        // +9F
    BYTE        m_byTargetGroup_Self;           // +A0
    BYTE        m_byTargetGroup_Ally;           // +A1
    BYTE        m_byTargetGroup_Party;          // +A2
    BYTE        m_byTargetGroup_Enemy_M;        // +A3
    BYTE        m_byTargetGroup_Enemy_P;        // +A4
    BYTE        m_byTargetGroup_Neutral;        // +A5
    BYTE        m_byTargetGroup_DontCare;       // +A6
    BYTE        m_byTargetEtc_SelectDeadBody;   // +A7
    DWORD       m_adwReqCommon_Mastery[2];      // +A8
    BYTE        m_abyReqCommon_MasteryLevel[2]; // +B0
    DWORD       m_dwReqCommon_Str;              // +B4
    DWORD       m_dwReqCommon_Int;              // +B8
    DWORD       m_adwReqLearn_Skill[3];         // +BC
    BYTE        m_abyReqLearn_SkillLevel[3];    // +C8
    DWORD       m_dwReqLearn_SP;                // +CC
    DWORD       m_dwReqLearn_Race;              // +D0
    DWORD       m_adwReq_Restriction[2];        // +D4
    DWORD       m_adwReqCast_Weapon[2];         // +DC
    DWORD       m_dwConsume_HP;                 // +E4
    DWORD       m_dwConsume_MP;                 // +E8
    WORD        m_wConsume_HPRatio;             // +EC
    WORD        m_wConsume_MPRatio;             // +EE
    DWORD       m_dwConsume_WHAN;               // +F0
    DWORD       m_dwUI_SkillTab;                // +F4
    DWORD       m_dwUI_SkillPage;               // +F8
    DWORD       m_dwUI_SkillColumn;             // +FC
    DWORD       m_dwUI_SkillRow;                // +100
    DWORD       m_dwAI_AttackChance;            // +104
    DWORD       m_dwAI_SkillType;               // +108
    std::string m_strUI_IconFile;               // +10C
    std::string m_strUI_SkillName;              // +128 key of the text tables
    std::string m_strUI_SkillToolTip;           // +144
    std::string m_strUI_SkillToolTip_Desc;      // +160
    std::string m_strUI_SkillStudy_Desc;        // +17C
    DWORD       m_adwParam[50];                 // +198
};

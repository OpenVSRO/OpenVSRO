#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerCommon/RefData/RefRecords.h"            // RefSkill
#include "SR_GameServer/GameServerExtern.h"
#include "GObjChar.h"              // CGObjChar (GObjPC_RefField88)

// The calls the formulas and the game world (CGame) make into the game objects and the data
// they read. The classes belong to later parts; the free functions stand for their virtual slots
// (numbers in the comments) and the inline accessors for fields at fixed offsets. The owners
// replace them with the members.

class CGObjChar;

class CGObjPC;

class CSkillData;

class CGItem;

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (CGObjChar, the base of the players, monsters and NPCs)

// slot 87 (+0x15C, __cdecl): the debug message of the character.
// A wrapper cannot forward the variadic slot (OutputChatMsg): the owner calls
// GObj_Cast(pChar)->OutputChatMsg(...) at the call sites.
// GObjChar_DebugPrintf: IGObj::OutputChatMsg (slot 87; nullsub_1 0x66B100 for the characters; LINKGAP pass 3).

// GObjChar_GetSlot332: CGObjChar::GetRefObjDword250 (slot 332).

// GObjChar_GetEquippedItem: CGObjChar::GetInventoryItem (slot 350).

// GObjChar_GetSlot359: CGObjChar::vf359 (slot 359).

// sub_5A0330: the active parameter (buff value) with the ID in the list at +0xA30, NULL when
// there is none.
struct GOBJ_PARAM_VALUE
{
    DWORD   dwID;           // +0
    DWORD   dwValue;        // +4
};

// GObjChar_FindParamValue: CGCharSkillBlock::FindParam (sub_5A0330 on +0xA30; asm 0x40F60D; LINKGAP pass 3).

// Fields of the monster and the player the formulas read.
inline BYTE GObjMob_Field1CD8(CGObjChar* pChar)
{
    return *((BYTE*)pChar + 0x1CD8);
}

// The experience / SP rates (+0x1CD8 / +0x1CDC) are CGObjPC::m_fExpRate / m_fSpRate, the party
// (+0x1CB8; BYTE +0x10 bit 0 enables the level bonus of the experience, 40FFE0)
// CGObjPC::GetParty (GObjPC.h). +0x34 -> +0x18 -> BYTE +0x88: 1 selects the larger bonus table.
inline BYTE GObjPC_RefField88(CGObjChar* pChar)
{
    const BYTE* pRef = (BYTE*)pChar->m_pRecord;
    const BYTE* pData = *(const BYTE**)(pRef + 0x18);
    return pData[0x88];
}

// ---------------------------------------------------------------------------------------------
// The attack ranges of a weapon: CGItem::GetPhyAttackMin .. GetMagAttackMax (GItemEquip.cpp).

// ---------------------------------------------------------------------------------------------
// Provided by the skill part (CSkillData, the data of a skill the formulas get)

// +0x230: the attack block of the skill.
struct SKILL_ATTACK
{
    DWORD   dwFlags;        // +0  SKILL_ATTACK_*
    DWORD   dwPercent;      // +4  damage percent
    DWORD   dwMin;          // +8  added minimum attack point
    DWORD   dwMax;          // +C  added maximum attack point
};

enum
{
    SKILL_ATTACK_RATE_A     = 0x01,     // parameters 0x80 / 0x82 raise the damage
    SKILL_ATTACK_RATE_B     = 0x02,     // parameters 0x81 / 0x83 raise the damage
    SKILL_ATTACK_PHYSICAL   = 0x04,
    SKILL_ATTACK_MAGICAL    = 0x08,
};

inline const SKILL_ATTACK* SkillData_GetAttack(const CSkillData* pSkill)
{
    return (const SKILL_ATTACK*)reinterpret_cast<const RefSkill*>(pSkill)->ParamValueAt(0x230);
}

// The pointers to parameter IDs at +0x400 .. +0x560 (the parameters that change the formulas;
// NULL without one).
inline const DWORD* SkillData_GetParamID(const CSkillData* pSkill, DWORD dwOffset)
{
    return reinterpret_cast<const RefSkill*>(pSkill)->ParamValueAt((int)dwOffset);
}

// The chain of the skill's lower levels (+0x59C) and the fields the cost sums read.
inline const BYTE* SkillData_GetLower(const BYTE* pSkill)
{
    return (const BYTE*)reinterpret_cast<const RefSkill*>(pSkill)->m_pPrevLevel;
}

inline BYTE SkillData_GetLevel(const BYTE* pSkill)
{
    return reinterpret_cast<const RefSkill*>(pSkill)->Basic_Level;
}

// g_bFormulaDebugMessage (0xC82530): GameConfig.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (CGameReferenceData)

// sub_7243E0 is RefMagicOptTables::GetDropGoldMin (ServerCommon\RefData\ReferenceData.h), reached
// through CReferenceData::m_MagicOpt (+0x268).
// 0x411130 (Formulae.cpp; CReferenceData::m_vecLevel): the record of the level (index
// level - 1), NULL out of range. Records: DWORD +0x10, DWORD +0x1C.
const BYTE* GameReferenceData_GetLevelData(CGameReferenceData* pRef, int nLevel);

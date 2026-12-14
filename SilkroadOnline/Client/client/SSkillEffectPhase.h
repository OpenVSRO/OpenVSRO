#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LString

// SSkillEffectPhase: one 0xA0-byte effect entry of a skill effect phase group (SSkillEffectPhaseGroup;
// one "#section skilleffectset" row of textdata\skilleffect.txt, read by ReadSkillObjectEffectRecord
// 0xA9D0F0, post-processed by FinalizeSkillEffectTables 0xA95310). Trivially destructible: the phase
// vectors free their storage without destroying elements (the LString* members are interned). No
// RTTI; name ours (the original's local was "SETOE", its m_byAniType is in an assert). The columns
// whose meaning is not known yet are named after their offset.
struct SSkillEffectPhase
{
    enum
    {
        FLAG_KEY           = 0x01,   // a key entry of its group (the row's TRUE / FALSE column)
        FLAG_LAST_KEY      = 0x02,   // the definition's last key entry (FinalizeSkillEffectTables)
        FLAG_LAST_TYPED    = 0x04,   // the definition's last entry of type 3..11
        FLAG_LAST          = 0x08    // the definition's last entry
    };

    // The script flag values (g_mapEffectScriptFlag) that take extra numbers.
    enum
    {
        SCRIPT_ROTATE      = 0x0002,  // fScriptAngle
        SCRIPT_COLOR       = 0x0800,  // dwColorFrom / dwColorTo / nColorTime
        SCRIPT_0x1000      = 0x1000,  // fScript8C / fScriptSeconds90
        SCRIPT_0x2000      = 0x2000   // fScript94
    };

    // The target kinds of a target column (wTargetKindA / wTargetKindB), from the first character of
    // the name ('*' and '#' are markers; '@' and '#' are not part of the name).
    enum
    {
        TARGET_NONE_OR_AT  = 0,   // "none", or a name after '@'
        TARGET_STAR_B      = 1,   // '*' in the second column (BUG(CL-2007))
        TARGET_NAME        = 2,   // a plain name
        TARGET_STAR        = 3,   // '*' in the first column
        TARGET_HASH        = 6    // a name after '#'
    };

    BYTE         byAniType;          // +0x00 g_mapEffectSkillPhase (READY .. S_RETURN): the phase,
                                     //       below SSkillEffectDef::PHASE_COUNT
    BYTE         byGroupIndex;       // +0x01 the group of the phase; 0xFF (-1): the default group
    BYTE         byFlags;            // +0x02 FLAG_*
    BYTE         byHitTypeMask;      // +0x03 g_mapEffectHitType values of a '|' list, or-ed
    BYTE         byBaseType;         // +0x04 g_mapEffectBaseType
    BYTE         byColumn05;         // +0x05
    BYTE         byColumn06;         // +0x06
    BYTE         byColumn07;         // +0x07
    BYTE         byColumn08;         // +0x08
    BYTE         byRepeatCount;      // +0x09 how many times the effect is started (CIParticleObj: particle count)
    WORD         wColumn0A;          // +0x0A
    WORD         wColumn0C;          // +0x0C
    BYTE         byType;             // +0x0E g_mapEffectAttachType (AT_*); 3..11: typed (FLAG_LAST_TYPED);
                                     //       7..11: the light entry of the definition (pLightPhase)
    BYTE         byMoveType;         // +0x0F g_mapEffectMoveType (MOV_*)
    WORD         wColumn10;          // +0x10
    WORD         wColumn12;          // +0x12
    WORD         wColumn14;          // +0x14
    WORD         wReserved16;
    int          nColumn18;          // +0x18
    int          nColumn1C;          // +0x1C
    int          nColumn20;          // +0x20
    bool         bColumn24;          // +0x24 TRUE / FALSE
    BYTE         abReserved25[3];
    float        fAngle28;           // +0x28 degrees in the row, radians here
    float        fColumn2C;          // +0x2C an integer in the row
    float        fColumn30;          // +0x30 an integer in the row
    WORD         wColumn34;          // +0x34
    bool         bColumn36;          // +0x36 TRUE / FALSE
    BYTE         byResourceKind;     // +0x37 g_mapEffectResourceType of pResourceFile's extension
                                     //       (0 "none", 5 "WEAPON": the weapon itself)
    LString*     pResourceFile;      // +0x38 interned lower-case path (wav files under prim\snd\)
    LString*     pTargetA;           // +0x3C interned name of the first target column
    D3DXVECTOR3* pOffsetA;           // +0x40 &vOffsetA, NULL when it is zero
    WORD         wTargetKindA;       // +0x44 TARGET_*
    WORD         wReserved46;
    D3DXVECTOR3  vOffsetA;           // +0x48
    LString*     pTargetB;           // +0x54 interned name of the second target column
    D3DXVECTOR3* pOffsetB;           // +0x58 &vOffsetB, NULL when it is zero
    WORD         wTargetKindB;       // +0x5C TARGET_*
    WORD         wReserved5E;
    D3DXVECTOR3  vOffsetB;           // +0x60
    BYTE         byRotationTurns;    // +0x6C the row's angle: 0 up to 360, 1 up to 720, 2 above
    BYTE         abReserved6D[3];
    float        fRotation;          // +0x70 the rest of that angle, radians
    LString*     pFile74;            // +0x74 interned lower-case file of the column after the targets
    DWORD        dwScriptFlags;      // +0x78 g_mapEffectScriptFlag (SCRIPT_*)
    float        fScriptAngle;       // +0x7C SCRIPT_ROTATE: degrees in the row, radians here
    DWORD        dwColorFrom;        // +0x80 SCRIPT_COLOR: r,g,b with alpha 0xFF
    DWORD        dwColorTo;          // +0x84 SCRIPT_COLOR: r,g,b with alpha 0xFF
    int          nColorTime;         // +0x88 SCRIPT_COLOR
    float        fScript8C;          // +0x8C SCRIPT_0x1000
    float        fScriptSeconds90;   // +0x90 SCRIPT_0x1000: milliseconds in the row
    float        fScript94;          // +0x94 SCRIPT_0x2000
    LString*     pSound98;           // +0x98 interned lower-case path under prim\snd\, NULL for "none"
    LString*     pSound9C;           // +0x9C interned lower-case path under prim\snd\, NULL for "none"
};
C_ASSERT(sizeof(SSkillEffectPhase) == (sizeof(void*) == 8 ? 192 : 0xA0));
C_ASSERT(offsetof(SSkillEffectPhase, byFlags)         == 0x02);
C_ASSERT(offsetof(SSkillEffectPhase, byBaseType)      == 0x04);
C_ASSERT(offsetof(SSkillEffectPhase, wColumn0A)       == 0x0A);
C_ASSERT(offsetof(SSkillEffectPhase, byType)          == 0x0E);
C_ASSERT(offsetof(SSkillEffectPhase, wColumn10)       == 0x10);
C_ASSERT(offsetof(SSkillEffectPhase, nColumn18)       == 0x18);
C_ASSERT(offsetof(SSkillEffectPhase, bColumn24)       == 0x24);
C_ASSERT(offsetof(SSkillEffectPhase, fAngle28)        == 0x28);
C_ASSERT(offsetof(SSkillEffectPhase, wColumn34)       == 0x34);
C_ASSERT(offsetof(SSkillEffectPhase, byResourceKind)  == 0x37);
C_ASSERT(offsetof(SSkillEffectPhase, pResourceFile)   == 0x38);
C_ASSERT(offsetof(SSkillEffectPhase, pTargetA) == (sizeof(void*) == 8 ? 64 : 0x3C));
C_ASSERT(offsetof(SSkillEffectPhase, pOffsetA) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(offsetof(SSkillEffectPhase, wTargetKindA) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(offsetof(SSkillEffectPhase, vOffsetA) == (sizeof(void*) == 8 ? 84 : 0x48));
C_ASSERT(offsetof(SSkillEffectPhase, pTargetB) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(offsetof(SSkillEffectPhase, pOffsetB) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(offsetof(SSkillEffectPhase, wTargetKindB) == (sizeof(void*) == 8 ? 112 : 0x5C));
C_ASSERT(offsetof(SSkillEffectPhase, vOffsetB) == (sizeof(void*) == 8 ? 116 : 0x60));
C_ASSERT(offsetof(SSkillEffectPhase, byRotationTurns) == (sizeof(void*) == 8 ? 128 : 0x6C));
C_ASSERT(offsetof(SSkillEffectPhase, fRotation) == (sizeof(void*) == 8 ? 132 : 0x70));
C_ASSERT(offsetof(SSkillEffectPhase, pFile74) == (sizeof(void*) == 8 ? 136 : 0x74));
C_ASSERT(offsetof(SSkillEffectPhase, dwScriptFlags) == (sizeof(void*) == 8 ? 144 : 0x78));
C_ASSERT(offsetof(SSkillEffectPhase, dwColorFrom) == (sizeof(void*) == 8 ? 152 : 0x80));
C_ASSERT(offsetof(SSkillEffectPhase, nColorTime) == (sizeof(void*) == 8 ? 160 : 0x88));
C_ASSERT(offsetof(SSkillEffectPhase, fScript94) == (sizeof(void*) == 8 ? 172 : 0x94));
C_ASSERT(offsetof(SSkillEffectPhase, pSound98) == (sizeof(void*) == 8 ? 176 : 0x98));
C_ASSERT(offsetof(SSkillEffectPhase, pSound9C) == (sizeof(void*) == 8 ? 184 : 0x9C));

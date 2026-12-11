#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SGameOptions: the game option switches of CGame (embedded at CGame+0x543, global 0x00EED3C3; the
// inlined accessor 0x4F9D00 returns its address). No RTTI; name ours. Byte flags, 0x1D bytes (CGame's
// next member starts at +0x560). Only the switches whose readers are ported are named; the constructor
// (0x7776C0) gives every byte its default.
struct SGameOptions
{
    // 0x7776C0 (index InitDefaultFlags): the defaults below.
    SGameOptions();
    // 0x5016D0 (stdcall in the original, the object is not used; index SetCharacterOptionBit): when the
    // beginner mark switch bOn differs from the local player's name flag, bit 0 of the player's name
    // effects is set / cleared and the effects are sent (CGInterface::SendNameEffects).
    void SetBeginnerMark(BYTE bOn);
    static bool CanEnableBeginnerMark();

    BYTE abOption00[9];       // +0x00 .. +0x08 default 1
    BYTE bWindowed;           // +0x09 default 0; set: CGame::ApplyWindowMode uses the windowed layout
    BYTE byOption0A;          // +0x0A default 1
    BYTE bHidePickPets;       // +0x0B default 0; the other players' TypeID 1/2/3/4 COS are not drawn (CICCos)
    BYTE bShowOwnName;        // +0x0C default 1
    BYTE bShowPlayerNames;    // +0x0D default 1
    BYTE bShowMonsterNames;   // +0x0E default 1; monsters and COS
    BYTE bShowNpcNames;       // +0x0F default 1
    BYTE bShowGuildNames;     // +0x10 default 1; players of the own guild
    BYTE bShowSiegeIcons;     // +0x11 default 1; the siege authority icons over players (CICUser::OnTransformChanged)
    BYTE byOption12;          // +0x12 default 0
    BYTE byOption13;          // +0x13 default 0
    BYTE byOption14;          // +0x14 not written by the constructor
    BYTE bShowOwnBars;        // +0x15 default 0
    BYTE bShowCosBars;        // +0x16 default 0
    BYTE bShowPartyBars;      // +0x17 default 0
    BYTE bShowTargetBars;     // +0x18 default 0; the selected monster
    BYTE byOption19;          // +0x19 default 1
    BYTE byOption1A;          // +0x1A default 0
    BYTE byOption1B;          // +0x1B default 1
    BYTE byOption1C;          // +0x1C default 0
};
C_ASSERT(sizeof(SGameOptions) == 0x1D);
C_ASSERT(offsetof(SGameOptions, bWindowed)       == 0x09);
C_ASSERT(offsetof(SGameOptions, bHidePickPets)   == 0x0B);
C_ASSERT(offsetof(SGameOptions, bShowOwnName)    == 0x0C);
C_ASSERT(offsetof(SGameOptions, bShowGuildNames) == 0x10);
C_ASSERT(offsetof(SGameOptions, bShowSiegeIcons) == 0x11);
C_ASSERT(offsetof(SGameOptions, byOption14)      == 0x14);
C_ASSERT(offsetof(SGameOptions, bShowOwnBars)    == 0x15);
C_ASSERT(offsetof(SGameOptions, bShowTargetBars) == 0x18);
C_ASSERT(offsetof(SGameOptions, byOption1C)      == 0x1C);

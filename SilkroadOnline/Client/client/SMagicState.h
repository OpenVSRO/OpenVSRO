#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

class CIFStateSlot;

// SMagicState (0x60, no RTTI; name ours): one icon of the magic state board (CIFMagicStateBoard's two
// lists, list node 0x68): a skill buff, an abnormal state, an item / premium timer or one of the
// special states (kinds 4..14, GetStateIconPath). Times are in milliseconds. Constructor 0x7FE850,
// destructor 0x7FE730 (the name's own), copy constructor 0x7FEC30 (every field but the padding).
struct SMagicState
{
    enum
    {
        KIND_SKILL        = 1,
        KIND_ABNORMAL     = 2,
        KIND_PREMIUM_ITEM = 3,      // the "gold time" items: two pausable timers
        KIND_COMPOSITE    = 5,      // a click opens the composite item window
        KIND_TC_BUFF      = 7,      // a click past an hour offers to pass the buff
        KIND_TIMED_EVENT  = 14,     // removed when its time is up
    };

    // 0x7FE850
    SMagicState()
        : bTimed(1)
        , byKind(0)
        , dwId(0)
        , llDuration(0)
        , llSecondTotal(0)
        , llElapsed(0)
        , dwFirstTimer(0)
        , dwSecondTimer(0)
        , dwToken(0)
        , dwStartTime(0)
        , wAbnormalValue(0)
        , byAbnormalLevel(0)
        , bPaused(0)
        , byPremiumCategory(0)
        , dwPremiumFlag(0)
        , pSlot(NULL)
    {
    }

    BYTE           bTimed;              // +0x00 1: the timed (upper) list, 0: the lower list
    BYTE           byKind;              // +0x01 KIND_* / GetStateIconPath kinds
    BYTE           abyPad02[2];         // +0x02
    DWORD          dwId;                // +0x04 skill id / state bit / item id / special id
    __int64        llDuration;          // +0x08 -1: no end
    __int64        llSecondTotal;       // +0x10 premium items: the total of the two timers (Param3)
    __int64        llElapsed;           // +0x18
    DWORD          dwFirstTimer;        // +0x20 premium items: the timers left
    DWORD          dwSecondTimer;       // +0x24
    DWORD          dwToken;             // +0x28 skill instance (the second key of FindSkillState)
    DWORD          dwStartTime;         // +0x2C skill buffs: the start time of the duration
    LString        strName;             // +0x30 the caster's name (AddSkillState)
    WORD           wAbnormalValue;      // +0x4C SAbnormalState::wValue02
    BYTE           byAbnormalLevel;     // +0x4E SAbnormalState::byLevel
    BYTE           bPaused;             // +0x4F premium items: paused (the "_off" icon)
    BYTE           byPremiumCategory;   // +0x50
    BYTE           abyPad51[3];         // +0x51
    DWORD          dwPremiumFlag;       // +0x54 SetPremiumStateFlag
    CIFStateSlot*  pSlot;               // +0x58 the icon window
    DWORD          dwPad5C;             // +0x5C (alignment of the 64-bit times)
};

C_ASSERT(offsetof(SMagicState, dwId)              == 0x04);
C_ASSERT(offsetof(SMagicState, llDuration)        == 0x08);
C_ASSERT(offsetof(SMagicState, llSecondTotal)     == 0x10);
C_ASSERT(offsetof(SMagicState, llElapsed)         == 0x18);
C_ASSERT(offsetof(SMagicState, dwFirstTimer)      == 0x20);
C_ASSERT(offsetof(SMagicState, dwToken)           == 0x28);
C_ASSERT(offsetof(SMagicState, strName)           == 0x30);
C_ASSERT(offsetof(SMagicState, wAbnormalValue) == (sizeof(void*) == 8 ? 80 : 0x4C));
C_ASSERT(offsetof(SMagicState, bPaused) == (sizeof(void*) == 8 ? 83 : 0x4F));
C_ASSERT(offsetof(SMagicState, byPremiumCategory) == (sizeof(void*) == 8 ? 84 : 0x50));
C_ASSERT(offsetof(SMagicState, dwPremiumFlag) == (sizeof(void*) == 8 ? 88 : 0x54));
C_ASSERT(offsetof(SMagicState, pSlot) == (sizeof(void*) == 8 ? 96 : 0x58));
C_ASSERT(sizeof(SMagicState) == (sizeof(void*) == 8 ? 112 : 0x60));

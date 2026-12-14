#pragma once

#include <windows.h>                // BYTE, WORD, DWORD, C_ASSERT
#include <stddef.h>                 // offsetof
#include "STrajectory.h"
#include "IEasyFxEffect.h"

// stAbsorptionParticle (pool tag "S10002", CMemPool<0x5331303030320000, stAbsorptionParticle, 100, 1>
// at 0xEF1AF0, 0x40 bytes): one Hwan orb flying from a hit target into the local character
// (CICPlayer::CreateAbsorptionParticles / UpdateAbsorptionParticles). Field names from SN10.
struct stAbsorptionParticle
{
    // Values of byColor: the flight effect / the arrival ("indraft") effect.
    enum
    {
        COLOR_GREEN   = 0,  // battle\hwan_g.efp, then battle\hwn_blue_indraft.efp
        COLOR_YELLOW  = 1,  // battle\hwan_y.efp, then battle\hwn_red_indraft.efp
        COLOR_VIOLET  = 2,  // battle\hwan_v.efp, then battle\hwn_violet_indraft.efp (one Hwan orb)
        COLOR_TARGET  = 3,  // battle\hwan_g.efp aimed at dwTargetGID, then the blue indraft
        COLOR_COUNT   = 4,
    };
    // Values of byState.
    enum
    {
        STATE_FLYING  = 1,
        STATE_ARRIVED = 2,  // the indraft effect plays; the particle is freed when it ends
    };

    BYTE                 byColor;       // +0x00 COLOR_*
    BYTE                 byState;       // +0x01 STATE_*
    WORD                 wPad02;        // +0x02
    IEasyFxEffect* pEffect;       // +0x04 the flight / indraft effect
    STrajectory          trajectory;    // +0x08 (position +0x14, target +0x20)
    DWORD                dwTargetGID;   // +0x3C 0: fly to the local character
};
C_ASSERT(offsetof(stAbsorptionParticle, pEffect)     == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(stAbsorptionParticle, trajectory)  == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(stAbsorptionParticle, dwTargetGID) == (sizeof(void*) == 8 ? 68 : 0x3C));
C_ASSERT(sizeof(stAbsorptionParticle) == (sizeof(void*) == 8 ? 72 : 0x40));

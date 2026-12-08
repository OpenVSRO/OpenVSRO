#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SAudioOptions: the three volumes of the sound options and their mute flags (embedded at
// CGame+0x560; CGame::ApplyAudioOptions 0x835280 copies one in as four dwords and hands the volumes
// to the sound body). No RTTI; name ours. Volume i goes to the sound body (CGEffSoundBody) setter of
// channel i: 0 SetMusicVolume, 1 SetMasterVolume (the effect sounds), 2 SetEnvironmentVolume.
struct SAudioOptions
{
    enum
    {
        CHANNEL_MUSIC  = 0,
        CHANNEL_EFFECT = 1,       // CGEffSoundBody slot 16
        CHANNEL_ENVIRONMENT = 2,  // CGEffSoundBody slot 17
        CHANNEL_COUNT  = 3
    };

    int  anVolume[CHANNEL_COUNT];   // +0x00 0..100 (CGame's defaults 30 / 50 / 50)
    BYTE abMute[CHANNEL_COUNT];     // +0x0C nonzero: the channel is silent (-10000)
    BYTE byReserved0F;              // +0x0F copied with the rest
};
C_ASSERT(sizeof(SAudioOptions) == 0x10);
C_ASSERT(offsetof(SAudioOptions, abMute) == 0x0C);

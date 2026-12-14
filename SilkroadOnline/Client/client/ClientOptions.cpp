#include "ClientOptions.h"

#include "SAudioOptions.h"
#include "SDisplaySettings.h"
#include "SGameOptions.h"

namespace
{
    enum
    {
        OPTION_FILE_VERSION    = 13,

        KEY_SELECTED_CONFIG    = 9999,
        KEY_CONFIG_STRIDE      = 100,    // configuration n adds 100 * n to its keys
        KEY_CONFIG_LEVEL_FIRST = 1,      // .. 15: the quality entries 1..15
        KEY_CONFIG_LEVEL_LAST  = 15,
        KEY_CONFIG_PRESET      = 501,
        KEY_CONFIG_OPTION21    = 502,
        KEY_CONFIG_WIDTH       = 503,
        KEY_CONFIG_HEIGHT      = 504,
        KEY_AUDIO_VOLUME       = 1001,   // .. 1003
        KEY_AUDIO_MUTE         = 1004,   // .. 1006
        KEY_GAME_OPTION        = 2001,   // .. 2028
        KEY_HOTKEY_DROPPED     = 3028,   // read and dropped (no hotkey has it)
        KEY_OPTION_FLAG        = 3101,

        GAME_OPTION_KEY_COUNT  = 28
    };

    // The switch of key KEY_GAME_OPTION + i (2001..2009 are abOption00[0..8]).
    BYTE SGameOptions::* const s_apGameOptionOfKey[GAME_OPTION_KEY_COUNT - 9] =
    {
        &SGameOptions::bShowOwnName,        // 2010
        &SGameOptions::bShowPlayerNames,    // 2011
        &SGameOptions::bShowMonsterNames,   // 2012
        &SGameOptions::bShowNpcNames,       // 2013
        &SGameOptions::bShowGuildNames,     // 2014
        &SGameOptions::bWindowed,           // 2015
        &SGameOptions::byOption0A,          // 2016
        &SGameOptions::bShowSiegeIcons,     // 2017
        &SGameOptions::bHidePickPets,       // 2018
        &SGameOptions::byOption12,          // 2019
        &SGameOptions::byOption13,          // 2020
        &SGameOptions::bShowOwnBars,        // 2021
        &SGameOptions::bShowCosBars,        // 2022
        &SGameOptions::bShowPartyBars,      // 2023
        &SGameOptions::bShowTargetBars,     // 2024
        &SGameOptions::byOption19,          // 2025
        &SGameOptions::byOption1A,          // 2026
        &SGameOptions::byOption1B,          // 2027
        &SGameOptions::byOption1C           // 2028
    };

    // The key of each hotkey (0: hotkey 29 is not stored).
    const DWORD s_adwHotkeyKey[CLIENT_HOTKEY_COUNT] =
    {
        3001, 3002, 3003, 3004, 3005, 3006, 3007, 3008, 3009,
        3011, 3012, 3013, 3014, 3015, 3016, 3017, 3018, 3019, 3020, 3021,
        3023, 3024, 3025, 3026, 3027,
        3029, 3030, 3031, 3032,
        0,
        3033, 3034, 3035
    };

    BYTE& GameOptionOfKey(SGameOptions* pGame, int nKeyIndex)
    {
        if ( nKeyIndex < 9 )
            return pGame->abOption00[nKeyIndex];
        return pGame->*s_apGameOptionOfKey[nKeyIndex - 9];
    }

    void WriteKey(HANDLE hFile, DWORD dwKey)
    {
        DWORD dwWritten;
        WriteFile(hFile, &dwKey, sizeof(dwKey), &dwWritten, NULL);
    }

    void WriteValue(HANDLE hFile, const void* pValue, DWORD cbValue)
    {
        DWORD dwWritten;
        WriteFile(hFile, pValue, cbValue, &dwWritten, NULL);
    }

    // Where the value of dwKey goes: its size in *pcbValue and, for the quality entries, the byte of
    // the custom set (read second) in *ppSecond. NULL for an unknown key.
    void* FindOptionValue(DWORD dwKey, SDisplaySettings* pDisplay, SAudioOptions* pAudio, SGameOptions* pGame,
                          DWORD* padwHotkey, BYTE* pbyOptionFlag, DWORD* pdwDropped, DWORD* pcbValue,
                          BYTE** ppSecond)
    {
        *ppSecond = NULL;
        *pcbValue = sizeof(BYTE);

        if ( dwKey < KEY_AUDIO_VOLUME )
        {
            // The configuration index comes from the hundreds (1..100 and 501..600 are configuration 0).
            int nConfig = 0;
            if ( dwKey >= KEY_CONFIG_PRESET )
            {
                if ( dwKey > KEY_CONFIG_PRESET + KEY_CONFIG_STRIDE - 1 )
                    nConfig = (dwKey - (KEY_CONFIG_PRESET + KEY_CONFIG_STRIDE)) / KEY_CONFIG_STRIDE + 1;
            }
            else if ( dwKey > KEY_CONFIG_STRIDE )
            {
                nConfig = (dwKey - (KEY_CONFIG_STRIDE + 1)) / KEY_CONFIG_STRIDE + 1;
            }
            DWORD dwField = dwKey - KEY_CONFIG_STRIDE * nConfig;

            // A key of 201..500 or above 700 names no configuration: an unknown key (the original
            // writes past aConfig).
            if ( nConfig >= SDisplaySettings::CONFIG_COUNT )
                return NULL;
            SDisplayConfig& config = pDisplay->aConfig[nConfig];
            if ( dwField >= KEY_CONFIG_LEVEL_FIRST && dwField <= KEY_CONFIG_LEVEL_LAST )
            {
                *ppSecond = &config.custom.abEntry[dwField];
                return &config.current.abEntry[dwField];
            }
            switch ( dwField )
            {
            case KEY_CONFIG_PRESET:
                return &config.byPreset;
            case KEY_CONFIG_OPTION21:
                return &config.byOption21;
            case KEY_CONFIG_WIDTH:
                *pcbValue = sizeof(config.nScreenWidth);
                return &config.nScreenWidth;
            case KEY_CONFIG_HEIGHT:
                *pcbValue = sizeof(config.nScreenHeight);
                return &config.nScreenHeight;
            }
            return NULL;
        }

        if ( dwKey < KEY_AUDIO_VOLUME + SAudioOptions::CHANNEL_COUNT )
        {
            *pcbValue = sizeof(pAudio->anVolume[0]);
            return &pAudio->anVolume[dwKey - KEY_AUDIO_VOLUME];
        }
        if ( dwKey >= KEY_AUDIO_MUTE && dwKey < KEY_AUDIO_MUTE + SAudioOptions::CHANNEL_COUNT )
            return &pAudio->abMute[dwKey - KEY_AUDIO_MUTE];
        if ( dwKey >= KEY_GAME_OPTION && dwKey < KEY_GAME_OPTION + GAME_OPTION_KEY_COUNT )
            return &GameOptionOfKey(pGame, dwKey - KEY_GAME_OPTION);
        if ( dwKey == KEY_HOTKEY_DROPPED )
        {
            *pcbValue = sizeof(*pdwDropped);
            return pdwDropped;
        }
        for ( int i = 0; i < CLIENT_HOTKEY_COUNT; ++i )
        {
            if ( s_adwHotkeyKey[i] && s_adwHotkeyKey[i] == dwKey )
            {
                *pcbValue = sizeof(padwHotkey[i]);
                return &padwHotkey[i];
            }
        }
        if ( dwKey == KEY_OPTION_FLAG )
            return pbyOptionFlag;
        if ( dwKey == KEY_SELECTED_CONFIG )
            return &pDisplay->nSelected;
        return NULL;
    }
}

// 0x7778B0
BOOL FillDefaultHotkeyVKs(DWORD* padwHotkey, int nCount)
{
    if ( nCount != CLIENT_HOTKEY_COUNT )
        return FALSE;

    static const DWORD s_adwDefault[CLIENT_HOTKEY_COUNT] =
    {
        'C', 'I', 'S', 'A', 'P', 'Q', 'U', 'M', VK_TAB,
        'H', 'Z', 'X', 'N', 'G', VK_INSERT, VK_HOME, VK_PRIOR, VK_DELETE, VK_END, VK_NEXT,
        'R', 'T', 'W', 'E', 'Y',
        0, 0, 0, 0,
        'V', 'L', 0, 0
    };
    for ( int i = 0; i < CLIENT_HOTKEY_COUNT; ++i )
        padwHotkey[i] = s_adwDefault[i];
    return TRUE;
}

// 0x502680
BOOL LoadClientOptions(const char* pszPath, SDisplaySettings* pDisplay, SAudioOptions* pAudio,
                       SGameOptions* pGame, DWORD* padwHotkey, BYTE* pbyOptionFlag)
{
    HANDLE hFile = CreateFileA(pszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                               NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return FALSE;

    DWORD dwRead;
    DWORD dwVersion = 0;
    ReadFile(hFile, &dwVersion, sizeof(dwVersion), &dwRead, NULL);
    if ( dwVersion != OPTION_FILE_VERSION )
    {
        CloseHandle(hFile);
        return TRUE;
    }

    // Records until the end of the file or a short value. An unknown key has no value to skip: the
    // next dword is taken as the next key.
    DWORD dwKey = 0;
    DWORD dwDropped;
    BOOL bOk;
    do
    {
        bOk = ReadFile(hFile, &dwKey, sizeof(dwKey), &dwRead, NULL);
        if ( dwRead != sizeof(dwKey) || !bOk )
            break;
        dwRead = 0;

        DWORD cbValue;
        BYTE* pSecond;
        void* pValue = FindOptionValue(dwKey, pDisplay, pAudio, pGame, padwHotkey, pbyOptionFlag, &dwDropped,
                                       &cbValue, &pSecond);
        if ( !pValue )
            continue;
        if ( pSecond )
        {
            // A quality entry: the current set's byte (its result is not checked), then the custom one.
            ReadFile(hFile, pValue, cbValue, &dwRead, NULL);
            pValue = pSecond;
        }
        bOk = ReadFile(hFile, pValue, cbValue, &dwRead, NULL);
        if ( dwRead != cbValue )
            break;
    }
    while ( bOk );
    CloseHandle(hFile);

    for ( int nConfig = 0; nConfig < SDisplaySettings::CONFIG_COUNT; ++nConfig )
    {
        SDisplayConfig& config = pDisplay->aConfig[nConfig];
        BYTE byPreset = config.byPreset;
        if ( byPreset != SDisplayConfig::PRESET_CUSTOM )
            config.ApplyPreset(byPreset);
    }
    return TRUE;
}

// 0x501720
BOOL SaveClientOptions(const char* pszPath, const SDisplaySettings* pDisplay, const SAudioOptions* pAudio,
                       const SGameOptions* pGame, const DWORD* padwHotkey, BYTE byOptionFlag)
{
    HANDLE hFile = CreateFileA(pszPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return FALSE;

    DWORD dwVersion = OPTION_FILE_VERSION;
    WriteValue(hFile, &dwVersion, sizeof(dwVersion));
    WriteKey(hFile, KEY_SELECTED_CONFIG);
    WriteValue(hFile, &pDisplay->nSelected, sizeof(BYTE));

    for ( int nConfig = 0; nConfig < SDisplaySettings::CONFIG_COUNT; ++nConfig )
    {
        const SDisplayConfig& config = pDisplay->aConfig[nConfig];
        DWORD dwBase = KEY_CONFIG_STRIDE * nConfig;
        for ( DWORD dwField = KEY_CONFIG_LEVEL_FIRST; dwField <= KEY_CONFIG_LEVEL_LAST; ++dwField )
        {
            WriteKey(hFile, dwBase + dwField);
            WriteValue(hFile, &config.current.abEntry[dwField], sizeof(BYTE));
            WriteValue(hFile, &config.custom.abEntry[dwField], sizeof(BYTE));
        }
        WriteKey(hFile, dwBase + KEY_CONFIG_PRESET);
        WriteValue(hFile, &config.byPreset, sizeof(config.byPreset));
        WriteKey(hFile, dwBase + KEY_CONFIG_OPTION21);
        WriteValue(hFile, &config.byOption21, sizeof(config.byOption21));
        WriteKey(hFile, dwBase + KEY_CONFIG_WIDTH);
        WriteValue(hFile, &config.nScreenWidth, sizeof(config.nScreenWidth));
        WriteKey(hFile, dwBase + KEY_CONFIG_HEIGHT);
        WriteValue(hFile, &config.nScreenHeight, sizeof(config.nScreenHeight));
    }

    for ( int nChannel = 0; nChannel < SAudioOptions::CHANNEL_COUNT; ++nChannel )
    {
        WriteKey(hFile, KEY_AUDIO_VOLUME + nChannel);
        WriteValue(hFile, &pAudio->anVolume[nChannel], sizeof(pAudio->anVolume[nChannel]));
    }
    for ( int nChannel = 0; nChannel < SAudioOptions::CHANNEL_COUNT; ++nChannel )
    {
        WriteKey(hFile, KEY_AUDIO_MUTE + nChannel);
        WriteValue(hFile, &pAudio->abMute[nChannel], sizeof(pAudio->abMute[nChannel]));
    }

    SGameOptions* pGameOptions = const_cast<SGameOptions*>(pGame);   // only read
    for ( int i = 0; i < GAME_OPTION_KEY_COUNT; ++i )
    {
        WriteKey(hFile, KEY_GAME_OPTION + i);
        WriteValue(hFile, &GameOptionOfKey(pGameOptions, i), sizeof(BYTE));
    }

    for ( int i = 0; i < CLIENT_HOTKEY_COUNT; ++i )
    {
        if ( !s_adwHotkeyKey[i] )
            continue;
        WriteKey(hFile, s_adwHotkeyKey[i]);
        WriteValue(hFile, &padwHotkey[i], sizeof(padwHotkey[i]));
    }

    WriteKey(hFile, KEY_OPTION_FLAG);
    WriteValue(hFile, &byOptionFlag, sizeof(byOptionFlag));
    CloseHandle(hFile);
    return TRUE;
}

#pragma once

#include <windows.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/GMLevelManager.h"

// 0x406d40: g_pGMLevelManager (0x8A894C), asserted.
inline CGMLevelManager* GetSingleton_CGMLevelManager()
{
    if (!g_pGMLevelManager)
        BSAssertFail();
    return g_pGMLevelManager;
}

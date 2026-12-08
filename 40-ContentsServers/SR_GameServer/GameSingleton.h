#pragma once

#include <windows.h>

#include "BSLib/BSDebug.h"

// The getters of the singletons (sub_40BAD0 and the others): assert without an object.
template <class T>
inline T* GameSingleton_Get(T* pInstance)
{
    if (!pInstance)
        BSAssertFail();
    return pInstance;
}

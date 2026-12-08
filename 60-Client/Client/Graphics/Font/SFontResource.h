#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SFontResource: one font file CGFXMainFrame::AddTrackedFontResource registered with
// AddFontResourceA (element of CGFXMainFrame::m_fontResources, 261 bytes; no RTTI, name ours). The
// main frame's destructor removes each one again with RemoveFontResourceA(szPath).
struct SFontResource
{
    BYTE byUnused;            // +0x000 never written (the original pushes an uninitialised stack byte)
    CHAR szPath[MAX_PATH];    // +0x001 the font file path
};

C_ASSERT(sizeof(SFontResource) == 261);
C_ASSERT(offsetof(SFontResource, szPath) == 0x001);

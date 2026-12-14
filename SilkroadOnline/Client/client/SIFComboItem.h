#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CGFontTexture.h"

// SIFComboItem: one entry of a CIFComboBox (operator new 0x6C in InsertItem 0x6331D0; no RTTI, name
// ours; the twin of SNIFComboItem): a value word (always 0; nothing reads it) and the entry's laid-out
// text in the main frame's default font.
struct SIFComboItem
{
    DWORD         dwData;   // +0x00 0
    CGFontTexture font;     // +0x04 the entry text (g_pMainFrame->GetFontHandle(0))

    SIFComboItem() : dwData(0) {}
};
C_ASSERT(sizeof(SIFComboItem) == (sizeof(void*) == 8 ? 128 : 0x6C));
C_ASSERT(offsetof(SIFComboItem, font) == (sizeof(void*) == 8 ? 8 : 0x04));

#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "Client/Graphics/Font/CNGFontTexture.h"

// SNIFComboItem: one entry of a CNIFComboBox (operator new 0x70 in InsertItem 0x487480; no RTTI, name
// ours): a value word (always 0; nothing reads it) and the entry's laid-out text in the default font.
struct SNIFComboItem
{
    DWORD          dwData;   // +0x00 0
    CNGFontTexture font;     // +0x04 the entry text (g_NGFontCharManager.m_fonts[0])

    SNIFComboItem() : dwData(0) {}
};
C_ASSERT(sizeof(SNIFComboItem) == 0x70);
C_ASSERT(offsetof(SNIFComboItem, font) == 0x04);

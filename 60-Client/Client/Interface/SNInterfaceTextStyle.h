#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SNInterfaceTextStyle: the four text-style bytes of a sriflib interface layout entry (layout file
// record +0x398, copied as one dword into SNInterfaceRecord +0xB0). CNInterfaceManager::
// CreateInterfaceWindow applies them to the new window's text board font (the CNGFontTexture style
// bits of every state, the underline, the font) and, for a CNIFTextBox, packs them
// into the line flags (byStyle2 -> 0x02, bState68 -> 0x10, byStyle1 -> 0x01).
struct SNInterfaceTextStyle
{
    BYTE byStyle1;     // +0x00 CNGFontTexture::STYLE_SHADOW on / off
    BYTE bState68;     // +0x01 CNGFontTexture::m_dwUnderline 1 / 0
    BYTE byStyle2;     // +0x02 CNGFontTexture::STYLE_BOLD on / off
    BYTE byFontIndex;  // +0x03 index into g_NGFontCharManager.m_fonts (the font provider)
};

C_ASSERT(sizeof(SNInterfaceTextStyle) == 4);
C_ASSERT(offsetof(SNInterfaceTextStyle, byFontIndex) == 3);

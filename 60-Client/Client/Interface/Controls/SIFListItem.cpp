#include "SIFListItem.h"
#include "Client/Graphics/Font/CGFontTexture.h"

// 0x639000
void SIFListItem::CreateText(int nFontHandle, DWORD dwColor, LWString strText, DWORD dwStateColor)
{
    pFont = new CGFontTexture(nFontHandle);
    pFont->SetAllColorSlots(dwColor);
    pFont->SetMaskSlot(5, dwStateColor);
    pFont->SetText(&strText);
}

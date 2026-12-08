#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>      // D3DXVECTOR3

// SEFRibbonPoint (no RTTI, the name is ours; 20 bytes, the element of the scratch tables 0x01114FCC /
// 0x01114FDC of the ribbon renderers). One point of the centre line of a ribbon the elements of a
// group draw (CEFElement::RenderRibbon / RenderSplineRibbon / RenderTrail): its position, colour and
// half width (the element's scale.x).
struct SEFRibbonPoint
{
    D3DXVECTOR3 vPosition;      // +0x00
    DWORD       dwColor;        // +0x0C
    float       fHalfWidth;     // +0x10
};

C_ASSERT(offsetof(SEFRibbonPoint, dwColor)    == 0x0C);
C_ASSERT(offsetof(SEFRibbonPoint, fHalfWidth) == 0x10);
C_ASSERT(sizeof(SEFRibbonPoint) == 0x14);

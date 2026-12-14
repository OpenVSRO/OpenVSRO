#pragma once

#include "CNIFWnd.h"

class CIFWnd;

// SNIFSilkCaptionHostView: control 400 of the silk history windows (CNIFSilkBuyList /
// CNIFSilkRecieveList). Its class is not identified yet; the windows only read its first own member,
// the CIFWnd caption at +0x348, and set the caption's text through CIFWnd::SetText (slot 45).
struct SNIFSilkCaptionHostView : public CNIFWnd
{
    CIFWnd* pCaption;   // +0x348
};

C_ASSERT(sizeof(CNIFWnd) == (sizeof(void*) == 8 ? 968 : 0x348));
C_ASSERT(offsetof(SNIFSilkCaptionHostView, pCaption) == sizeof(CNIFWnd));

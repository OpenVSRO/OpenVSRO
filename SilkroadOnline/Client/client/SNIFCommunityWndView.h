#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CGWnd;

// SNIFCommunityWndView: the NIF community window (interface 176, CNIFCommunityWnd; unported). Only
// the tab window it holds at +0x7A4 is named: the receiver of CNIFCommunityWnd::OpenCommunityTab
// 0x58EEC0 (CGInterface::GetCommunityTabWnd 0x7994F0 reads it). No sizeof claim.
struct SNIFCommunityWndView
{
    BYTE   reserved_000[0x7A4];   // +0x000 .. +0x7A3
    CGWnd* pTabWnd;               // +0x7A4
};
C_ASSERT(offsetof(SNIFCommunityWndView, pTabWnd) == (sizeof(void*) == 8 ? 1960 : 0x7A4));

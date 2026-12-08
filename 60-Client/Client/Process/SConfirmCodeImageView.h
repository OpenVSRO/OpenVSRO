#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SConfirmCodeImageView: the confirmation-code (captcha) picture the network layer keeps for the
// login screen (pointer at 0x0115E4A0, filled by CClientProcess::OnMsg_2322 through
// ReadConfirmCodeImage, defined in client/Process/ClientProcess.cpp).
// CPSTitle passes it to the confirmation box (control 47, CIFConfirmbox::LoadConfirmationBitmap
// 0x62CAB0) on notification 0x1002. Field names follow the argument order of that call and are
/// hedged (the producer copies the bytes of 0x2322 as they come). No sizeof claim: the picture data
// follows the header.
struct SConfirmCodeImageView
{
    WORD wPackedSize;   // +0x00
    WORD wDataSize;     // +0x02
    WORD wWidth;        // +0x04
    WORD wHeight;       // +0x06
    BYTE abyData[1];    // +0x08 the picture data
};
C_ASSERT(offsetof(SConfirmCodeImageView, wWidth)  == 0x04);
C_ASSERT(offsetof(SConfirmCodeImageView, abyData) == 0x08);

extern SConfirmCodeImageView* g_pConfirmCodeImage;   // 0x0115E4A0

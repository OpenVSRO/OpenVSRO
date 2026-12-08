#pragma once

#include <windows.h>

// The item mall's web links (free, cdecl; reached through the one-jump thunks 0x7DD680 / 0x7DD690):
// Internet Explorer opens "http://" + the link text.

// 0x7DD4F0 (index OpenBuySilkPage): the silk purchase page (UIIT_STT_SILKMALL_BUY_SILK_LINK).
HINSTANCE OpenBuySilkPage();
// 0x7DD590 (index OpenCouponExchangePage): the coupon exchange page
// (UIIT_STT_SILKMALL_COUPON_EXCHANGE_LINK).
HINSTANCE OpenCouponExchangePage();

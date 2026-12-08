#include "ItemMallLinks.h"
#include <stdio.h>                  // swprintf_s
#include <shellapi.h>               // ShellExecuteW
#include "Client/CTextStringManager.h"     // g_TextStringManager

namespace
{
    const int MAX_LINK_LENGTH = 260;

    // Internet Explorer on "http://" + the text of pszLinkKey.
    HINSTANCE OpenLinkInBrowser(const wchar_t* pszLinkKey)
    {
        wchar_t szParameters[MAX_LINK_LENGTH];
        wchar_t szFile[MAX_LINK_LENGTH];
        swprintf_s(szFile, MAX_LINK_LENGTH, L"IEXPLORE.EXE");
        swprintf_s(szParameters, MAX_LINK_LENGTH, L"http://%s", g_TextStringManager.GetText(pszLinkKey)->c_str());
        return ShellExecuteW(NULL, L"open", szFile, szParameters, NULL, SW_SHOWNORMAL);
    }
}

// 0x7DD4F0
HINSTANCE OpenBuySilkPage()
{
    return OpenLinkInBrowser(L"UIIT_STT_SILKMALL_BUY_SILK_LINK");
}

// 0x7DD590
HINSTANCE OpenCouponExchangePage()
{
    return OpenLinkInBrowser(L"UIIT_STT_SILKMALL_COUPON_EXCHANGE_LINK");
}

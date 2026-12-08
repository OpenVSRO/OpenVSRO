#include "SMagicAttributeText.h"
#include "Client/CTextStringManager.h"    // g_TextStringManager (0x8C9BB0)
#include <stdio.h>                 // swprintf_s

namespace
{
    // The text of a text key (g_TextStringManager 0x8C9BB0) as a C string.
    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    // Whether the attribute's value is an absolute amount (strength, intellect, HP, MP) rather than a
    // percent: its name key contains "STR" / "INT" or is the HP / MP key.
    bool IsAbsoluteAttribute(const LWString& strNameKey)
    {
        return strNameKey.find(L"STR", 0, 3) != LWString::npos || strNameKey.find(L"INT", 0, 3) != LWString::npos
               || strNameKey == L"PARAM_HP" || strNameKey == L"PARAM_MP";
    }
}

// 0x669E20
const SMagicAttributeText* __cdecl FindAvatarAttributeDescription(LWString strAttrName)
{
    // 0x00EE9B68: the known attributes (28 entries of 0x54, the last one empty).
    static const SMagicAttributeText s_aTexts[] =
    {
        { L"MATTR_AVATAR_STR",         L"PARAM_STR",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_INT",         L"PARAM_INT",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_STR_2",       L"PARAM_STR",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_INT_2",       L"PARAM_INT",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_STR_3",       L"PARAM_STR",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_INT_3",       L"PARAM_INT",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_STR_4",       L"PARAM_STR",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_INT_4",       L"PARAM_INT",                L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_ER",          L"PARAM_ER",                 L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_MP",          L"PARAM_MP",                 L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_HP",          L"PARAM_HP",                 L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_HR",          L"PARAM_HR",                 L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_DRUA",        L"PARAM_AVATAR_DRUA",        L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_DARA",        L"PARAM_AVATAR_DARA",        L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_MDIA",        L"PARAM_AVATAR_MDIA",        L"UIIT_STT_PROBABILITY" },
        { L"MATTR_AVATAR_MDIA_2",      L"PARAM_AVATAR_MDIA",        L"UIIT_STT_PROBABILITY" },
        { L"MATTR_AVATAR_MDIA_3",      L"PARAM_AVATAR_MDIA",        L"UIIT_STT_PROBABILITY" },
        { L"MATTR_AVATAR_MDIA_4",      L"PARAM_AVATAR_MDIA",        L"UIIT_STT_PROBABILITY" },
        { L"MATTR_AVATAR_HPRG",        L"PARAM_AVATAR_HPRG",        L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_MPRG",        L"PARAM_AVATAR_MPRG",        L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_LUCK",        L"PARAM_LUCK",               L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_LUCK_2",      L"PARAM_LUCK",               L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_LUCK_3",      L"PARAM_LUCK",               L"PARAM_INCREASE" },
        { L"MATTR_AVATAR_LUCK_4",      L"PARAM_LUCK",               L"PARAM_INCREASE" },
        { L"MATTR_APE",                L"PARAM_ATTR_ASSIMILATION",  L"UIIT_STT_COUNT" },
        { L"MATTR_REINFORCE_ITEM_SET", L"PARAM_REINFORCE_ITEM_SET", L"PARAM_REINFORCE" },
        { L"MATTR_RESIST_ALL_SET",     L"PARAM_RESIST_ALL_SET",     L"PARAM_INCREASE" },
        { L"",                         L"",                         L"" },
    };
    const int nCount = _countof(s_aTexts);
    for ( int i = 0; i < nCount; ++i )
    {
        if ( strAttrName == s_aTexts[i].strAttrName )
            return &s_aTexts[i];
    }
    return &s_aTexts[nCount - 1];
}

// 0x66A8C0
LWString __cdecl FormatAvatarAttributeDescription(LWString strAttrName, WORD wMax, WORD wMin, DWORD dwValue,
                                                  bool bDetailed)
{
    LWString strResult;
    wchar_t szLine[128];
    memset(szLine, 0, sizeof(szLine));
    // the place of the value in the range in percent (an empty range gives the integer
    // indefinite, negative, so 0)
    int nPercent = (int)(((double)dwValue - (double)wMin) / ((double)wMax - (double)wMin) * 100.0);
    if ( nPercent < 0 )
        nPercent = 0;

    const SMagicAttributeText* pText = FindAvatarAttributeDescription(strAttrName);
    if ( pText->strNameKey.empty() )
    {
        strResult.clear();
        return strResult;
    }
    if ( bDetailed )
        swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(pText->strNameKey), dwValue, Text(pText->strUnitKey),
                   nPercent);
    else if ( IsAbsoluteAttribute(pText->strNameKey) )
        swprintf_s(szLine, 128, L"%s %d %s", Text(pText->strNameKey), dwValue, Text(pText->strUnitKey));
    else
        swprintf_s(szLine, 128, L"%s %d%% %s", Text(pText->strNameKey), dwValue, Text(pText->strUnitKey));
    strResult = szLine;
    return strResult;
}

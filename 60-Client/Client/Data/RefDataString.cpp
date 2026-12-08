#include "RefDataString.h"

#include <string.h>

// 0x97F860. With REFDATA_FOLDER_NONE the value is assigned a second time (as in the binary).
void SetRefDataString(LString* pstr, const char* psz, int nFolder)
{
    if (!lstrcmpA(psz, "xxx"))
    {
        pstr->assign("", (size_t)0);
        return;
    }
    pstr->assign(psz, strlen(psz));
    switch (nFolder)
    {
    case REFDATA_FOLDER_NONE:
        pstr->assign(psz, strlen(psz));
        break;
    case REFDATA_FOLDER_ICON:
        if (pstr->size())
        {
            pstr->assign("icon\\");
            pstr->append(psz);
        }
        break;
    case REFDATA_FOLDER_RES:
        if (pstr->size())
        {
            pstr->assign("res\\");
            pstr->append(psz);
        }
        break;
    }
}

// 0x97F920
void SetRefDataString(LWString* pstr, const wchar_t* psz, int nFolder)
{
    if (!lstrcmpW(psz, L"xxx"))
    {
        pstr->assign(L"", (size_t)0);
        return;
    }
    pstr->assign(psz, wcslen(psz));
    switch (nFolder)
    {
    case REFDATA_FOLDER_NONE:
        pstr->assign(psz);
        break;
    case REFDATA_FOLDER_ICON:
        if (pstr->size())
        {
            pstr->assign(L"icon\\");
            pstr->append(psz);
        }
        break;
    case REFDATA_FOLDER_RES:
        if (pstr->size())
        {
            pstr->assign(L"res\\");
            pstr->append(psz);
        }
        break;
    }
}

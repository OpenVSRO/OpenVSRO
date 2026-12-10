#pragma once

#include <errno.h>
#include <stdlib.h>

inline bool ServerSecurity_ParseUnsignedConfig(const char* pszValue,
                                               unsigned int dwMaximum,
                                               bool bAllowZero,
                                               unsigned int* pdwValue)
{
    if (!pszValue || !pdwValue)
        return false;

    char* pszEnd = NULL;
    errno = 0;
    unsigned long ulValue = strtoul(pszValue, &pszEnd, 10);
    if (errno == ERANGE || pszEnd == pszValue || *pszEnd
        || (!bAllowZero && !ulValue) || ulValue > dwMaximum)
        return false;

    *pdwValue = (unsigned int)ulValue;
    return true;
}

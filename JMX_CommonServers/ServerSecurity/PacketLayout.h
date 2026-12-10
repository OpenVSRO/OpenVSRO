#pragma once

#include <stddef.h>

// Validates fixed prefix/suffix bytes and length-prefixed byte strings without
// reading outside an untrusted packet buffer.
inline bool ServerSecurity_HasLengthPrefixedLayout(const unsigned char* pData, size_t cbData,
                                                   size_t cbPrefix, size_t nStrings,
                                                   size_t cbSuffix)
{
    if (!pData || cbPrefix > cbData || cbSuffix > cbData - cbPrefix)
        return false;

    size_t pos = cbPrefix;
    for (size_t i = 0; i < nStrings; ++i)
    {
        size_t remainingStrings = nStrings - i - 1;
        size_t required = cbSuffix + remainingStrings * 2;
        if (pos > cbData || cbData - pos < 2 || cbData - pos - 2 < required)
            return false;

        size_t stringLength = (size_t)pData[pos] | ((size_t)pData[pos + 1] << 8);
        pos += 2;
        if (pos > cbData || stringLength > cbData - pos - required)
            return false;
        pos += stringLength;
    }

    return pos <= cbData && cbData - pos == cbSuffix;
}

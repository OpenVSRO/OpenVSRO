#include "UsedObjectLimit.h"

#include <stdlib.h>     // atol

// 0x82E580: NAME, target letter, VALUE1 (each up to ','), VALUE2 up to ']'.
BOOL UsedObjectLimit::Parse(const LString& strData, int* pnPos)
{
    LString strToken;
    if ( !sDataStream_NextToken(strData, pnPos, ",", strToken) )
        return FALSE;
    m_strName = strToken;
    if ( !sDataStream_NextToken(strData, pnPos, ",", strToken) )
        return FALSE;
    SetTagFromText(strToken);
    if ( !sDataStream_NextToken(strData, pnPos, ",", strToken) )
        return FALSE;
    m_nValue1 = atol(strToken.c_str());
    if ( !sDataStream_NextToken(strData, pnPos, "]", strToken) )
        return FALSE;
    m_nValue2 = atol(strToken.c_str());
    return TRUE;
}

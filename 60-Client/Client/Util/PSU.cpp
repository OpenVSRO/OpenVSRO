#include "PSU.h"

#include <stdlib.h>     // atol

// 0x82E430: NAME up to ',', VALUE up to ']'.
BOOL PSU::Parse(const LString& strData, int* pnPos)
{
    LString strToken;
    if ( !sDataStream_NextToken(strData, pnPos, ",", strToken) )
        return FALSE;
    m_strName = strToken;
    m_nTarget = TARGET_P;
    if ( !sDataStream_NextToken(strData, pnPos, "]", strToken) )
        return FALSE;
    m_nValue = atol(strToken.c_str());
    return TRUE;
}

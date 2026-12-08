#include "BUF_CHARACTER_STATUS.h"

#include <stdlib.h>     // atol

// 0x82F740: NAME, target letter, VALUE and V1..V4 (each up to ','), V5 up to ']'.
BOOL BUF_CHARACTER_STATUS::Parse(const LString& strData, int* pnPos)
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
    m_nValue = atol(strToken.c_str());
    for ( int i = 0; i < 4; ++i )
    {
        if ( !sDataStream_NextToken(strData, pnPos, ",", strToken) )
            return FALSE;
        m_vecStatus.push_back(atol(strToken.c_str()));
    }
    if ( !sDataStream_NextToken(strData, pnPos, "]", strToken) )
        return FALSE;
    m_vecStatus.push_back(atol(strToken.c_str()));
    return TRUE;
}

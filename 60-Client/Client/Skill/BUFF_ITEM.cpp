#include "BUFF_ITEM.h"

#include <stdlib.h>     // atol

// 0x82E730: NAME, target letter (each up to ','), VALUE up to ']'.
BOOL BUFF_ITEM::Parse(const LString& strData, int* pnPos)
{
    LString strToken;
    if ( !sDataStream_NextToken(strData, pnPos, ",", strToken) )
        return FALSE;
    m_strName = strToken;
    if ( !sDataStream_NextToken(strData, pnPos, ",", strToken) )
        return FALSE;
    SetTagFromText(strToken);
    if ( !sDataStream_NextToken(strData, pnPos, "]", strToken) )
        return FALSE;
    m_nValue = atol(strToken.c_str());
    return TRUE;
}

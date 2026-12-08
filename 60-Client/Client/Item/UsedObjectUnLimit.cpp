#include "UsedObjectUnLimit.h"

// 0x82E340: NAME up to ']'.
BOOL UsedObjectUnLimit::Parse(const LString& strData, int* pnPos)
{
    LString strToken;
    if ( !sDataStream_NextToken(strData, pnPos, "]", strToken) )
        return FALSE;
    m_strName = strToken;
    m_nTarget = TARGET_P;
    return TRUE;
}

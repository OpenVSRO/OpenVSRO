#include "SIFTVariable.h"

#include "EngineCommon/MemPool.h"       // CMemPool<tag,T,count,flag>
#include "IFTText.h"             // UnescapeString, EscapeString

#include <stdio.h>      // sprintf_s
#include <stdlib.h>     // atof, atol
#include <string.h>     // strlen

// 0xDF9E80: the number of comma-separated components per EIFTVarType (STRING: none).
static const int s_anComponentCount[7] = { 1, 1, 2, 3, 4, 4, 0 };

// The seven shared IFT variant pools (owned elsewhere; declared here for New()/Delete()). Tag bytes
// spell "IFT001".."IFT007"; each is CMemPool<tag, T, 100, 1>.
// The variable pools (static initialisers 0xD78A90 .. 0xD78C10).
CMemPool<0x4946543030310000ui64, int,           100, 1> g_poolIFTInt;      // 0x110D3C8
CMemPool<0x4946543030320000ui64, float,         100, 1> g_poolIFTFloat;    // 0x110D420
CMemPool<0x4946543030330000ui64, Vector2,       100, 1> g_poolIFTVector2;  // 0x110D478
CMemPool<0x4946543030340000ui64, Vector3,       100, 1> g_poolIFTVector;   // 0x110D4D0
CMemPool<0x4946543030350000ui64, Vector4,       100, 1> g_poolIFTVector4;  // 0x110D528
CMemPool<0x4946543030360000ui64, unsigned long, 100, 1> g_poolIFTDword;    // 0x110D580
CMemPool<0x4946543030370000ui64, LString,       100, 1> g_poolIFTString;   // 0x110D5D8

// 0xB364F0
SIFTVariable::SIFTVariable(int nType, char bFlag)
    : m_bFlag(bFlag)
    , m_pValue(NULL)
{
    m_nType = IFT_NONE;     // base leaves it uninitialised; start at "none" before SetType
    SetType(nType);
}

// 0xB36560
SIFTVariable::~SIFTVariable()
{
    SetType(IFT_NONE);      // frees the pooled element; the name tears itself down
}

int*           SIFTVariable::GetInt()     { return (int*)m_pValue; }            // slot 0, 0xB35360
float*         SIFTVariable::GetFloat()   { return (float*)m_pValue; }          // slot 1, 0xB35370
Vector2*       SIFTVariable::GetVector2() { return (Vector2*)m_pValue; }        // slot 2, 0xB35380
Vector4*       SIFTVariable::GetVector4() { return (Vector4*)m_pValue; }        // slot 3, 0xB353A0
unsigned long* SIFTVariable::GetColor()   { return (unsigned long*)m_pValue; }  // slot 4, 0xB353B0
LString*       SIFTVariable::GetString()  { return (LString*)m_pValue; }        // slot 5, 0xB353C0
Vector3*       SIFTVariable::GetVector3() { return (Vector3*)m_pValue; }        // slot 7, 0xB35390

// 0xB36380
void SIFTVariable::SetType(int nType)
{
    switch (m_nType)
    {
    case IFT_INT:     g_poolIFTInt.Delete((int*)m_pValue); break;
    case IFT_FLOAT:   g_poolIFTFloat.Delete((float*)m_pValue); break;
    case IFT_VECTOR2: g_poolIFTVector2.Delete((Vector2*)m_pValue); break;
    case IFT_VECTOR:  g_poolIFTVector.Delete((Vector3*)m_pValue); break;
    case IFT_VECTOR4: g_poolIFTVector4.Delete((Vector4*)m_pValue); break;
    case IFT_DWORD:   g_poolIFTDword.Delete((unsigned long*)m_pValue); break;
    case IFT_STRING:  g_poolIFTString.Delete((LString*)m_pValue); break;    // runs the LString dtor
    default: break;
    }
    m_pValue = NULL;
    m_nType = nType;
    switch (nType)
    {
    case IFT_INT:     m_pValue = g_poolIFTInt.New(); break;
    case IFT_FLOAT:   m_pValue = g_poolIFTFloat.New(); break;
    case IFT_VECTOR2: m_pValue = g_poolIFTVector2.New(); break;
    case IFT_VECTOR:  m_pValue = g_poolIFTVector.New(); break;
    case IFT_VECTOR4: m_pValue = g_poolIFTVector4.New(); break;
    case IFT_DWORD:   m_pValue = g_poolIFTDword.New(); break;
    case IFT_STRING:  m_pValue = g_poolIFTString.New(); break;   // default-constructs the LString
    default: break;     // IFT_NONE or an out-of-range tag leaves m_pValue NULL (quirk 4)
    }
}

// 0xB367B0
void SIFTVariable::SetFromString(const char* pszValue)
{
    LString strValue;
    if (pszValue)
        strValue.assign(pszValue, strlen(pszValue));

    int  nCount;
    bool bFloat;
    switch (m_nType)
    {
    case IFT_INT:     nCount = 1; bFloat = false; break;
    case IFT_FLOAT:   nCount = 1; bFloat = true;  break;
    case IFT_VECTOR2: nCount = 2; bFloat = true;  break;
    case IFT_VECTOR:  nCount = 3; bFloat = true;  break;
    case IFT_VECTOR4: nCount = 4; bFloat = true;  break;
    case IFT_DWORD:   nCount = 4; bFloat = false; break;
    case IFT_STRING:
        GetString()->assign(strValue, 0, LString::npos);
        UnescapeString(GetString());
        return;
    default:
        // BUG(CL-2002): the original runs the component loop with uninitialised count / float
        // locals here (the count register holds this); the parsed values are never stored.
        return;
    }

    LString strRest(strValue, 0, LString::npos);
    float afValue[4];
    for (int i = 0; i < nCount; ++i)
    {
        LString::size_type nComma = strRest.find(",", 0, 1);
        if (nComma != LString::npos)
            strRest[nComma] = 0;
        if (bFloat)
            afValue[i] = (float)atof(strRest.c_str());
        else
            afValue[i] = (float)atol(strRest.c_str());
        strRest.erase(0, nComma + 1);       // npos + 1 == 0: the last component erases nothing
    }

    switch (m_nType)
    {
    case IFT_INT:
        *GetInt() = (int)afValue[0];
        break;
    case IFT_FLOAT:
        *GetFloat() = afValue[0];
        break;
    case IFT_VECTOR2:
        GetVector2()->x = afValue[0];
        GetVector2()->y = afValue[1];
        break;
    case IFT_VECTOR:
        GetVector3()->x = afValue[0];
        GetVector3()->y = afValue[1];
        GetVector3()->z = afValue[2];
        break;
    case IFT_VECTOR4:
        GetVector4()->x = afValue[0];
        GetVector4()->y = afValue[1];
        GetVector4()->z = afValue[2];
        GetVector4()->w = afValue[3];
        break;
    case IFT_DWORD:     // "a,r,g,b"
        *GetColor() = ((unsigned long)(BYTE)(int)afValue[0] << 24)
                    | ((unsigned long)(BYTE)(int)afValue[1] << 16)
                    | ((unsigned long)(BYTE)(int)afValue[2] << 8)
                    |  (unsigned long)(BYTE)(int)afValue[3];
        break;
    }
}

// 0xB36F20: a backslash keeps the next character (and itself) in the value. The original parses the
// value twice when the closing quote is found (once at the quote, once after the loop); once is the
// same result.
char* SIFTVariable::ReadQuotedValue(char* psz)
{
    LString strValue;
    if (!psz)
    {
        SetFromString(strValue.c_str());
        return NULL;        // the original returns (char*)1
    }

    bool bOpened = false;
    bool bInside = false;
    bool bEscape = false;
    char* p = psz;
    for (; *p; ++p)
    {
        char ch = *p;
        if (!bEscape && ch == '"')
        {
            if (bInside)
                break;
            bOpened = true;
        }
        else
        {
            if (bEscape)
                bEscape = false;
            else if (ch == '\\')
                bEscape = true;
            if (bInside)
                strValue.append(1, ch);
        }
        bInside = bOpened;
    }
    SetFromString(strValue.c_str());
    return p + 1;
}

// 0xB37030
LString SIFTVariable::ToString()
{
    LString strResult;
    strResult.clear();

    float afValue[4];
    switch (m_nType)
    {
    case IFT_INT:
        afValue[0] = (float)*GetInt();
        break;
    case IFT_FLOAT:
        afValue[0] = *GetFloat();
        break;
    case IFT_VECTOR2:
        afValue[0] = GetVector2()->x;
        afValue[1] = GetVector2()->y;
        break;
    case IFT_VECTOR:
        afValue[0] = GetVector3()->x;
        afValue[1] = GetVector3()->y;
        afValue[2] = GetVector3()->z;
        break;
    case IFT_VECTOR4:
        afValue[0] = GetVector4()->x;
        afValue[1] = GetVector4()->y;
        afValue[2] = GetVector4()->z;
        afValue[3] = GetVector4()->w;
        break;
    case IFT_DWORD:     // a, r, g, b
    {
        unsigned long dwColor = *GetColor();
        afValue[0] = (float)(BYTE)(dwColor >> 24);
        afValue[1] = (float)(BYTE)(dwColor >> 16);
        afValue[2] = (float)(BYTE)(dwColor >> 8);
        afValue[3] = (float)(BYTE)dwColor;
        break;
    }
    case IFT_STRING:
    {
        LString strText(*GetString(), 0, LString::npos);
        EscapeString(&strText);
        return strText;
    }
    default:
        // BUG(CL-2003): the original indexes the component count table with the untyped tag (-1
        // reads the "GER" tail of the "INTEGER" literal before it) and formats garbage floats.
        return strResult;
    }

    char szNumber[1028];
    for (int i = 0; i < s_anComponentCount[m_nType]; ++i)
    {
        if (i)
            strResult.append(",", 1);
        sprintf_s(szNumber, 0x400, "%g", afValue[i]);
        strResult.append(szNumber, strlen(szNumber));
    }
    return strResult;
}

// 0xB37730
LString SIFTVariable::ToQuotedString()
{
    return LString("\"") + ToString() + "\"";
}

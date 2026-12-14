#include "client/Data/SItemExtraData.h"

#include "client/UIU.h"
#include "client/USU.h"
#include "client/PSU.h"
#include "client/UIL.h"
#include "client/USL.h"
#include "client/UQL.h"
#include "client/BUFF_ITEM.h"
#include "client/BUF_CHARACTER_STATUS.h"

// 0x975850: the three maps construct themselves.
SItemExtraData::SItemExtraData()
{
}

// 0x975910
SItemExtraData::~SItemExtraData()
{
    ClearOwnedData();
}

// 0x82F020
void SItemExtraData::ClearOwnedData()
{
    m_mapA.clear();
    m_mapP.clear();
    for ( DataStreamMap::iterator it = m_mapAll.begin(); it != m_mapAll.end(); ++it )
    {
        if ( it->second )
            delete it->second;
    }
    m_mapAll.clear();
}

// The stream object of a tag (inlined into 0x82F310; the derived constructors 0x82DF60 .. 0x82ECA0).
static sDataStream* CreateDataStream(DWORD dwTag)
{
    switch ( dwTag )
    {
    case 'UQL1': return new UQL;
    case 'USL1': return new USL;
    case 'USU1': return new USU;
    case 'UIU1': return new UIU;
    case 'UIL1': return new UIL;
    case 'PSU1': return new PSU;
    case 'BCS1': return new BUF_CHARACTER_STATUS;
    case 'BFI1': return new BUFF_ITEM;
    }
    return NULL;
}

// 0x82F2B0 (thiscall, retn 8; index LookupBufStatusByName)
sDataStream* SItemExtraData::FindStream(DWORD dwTag, const LString& strName)
{
    DataStreamMap::iterator it = m_mapAll.find(strName);
    return it != m_mapAll.end() ? it->second : NULL;
}

// 0x82F310 (thiscall, retn 4). Unlike the server twin there are no asserts and a duplicate name is
// silently kept (map insert).
void SItemExtraData::ParseExpressionObjects(const LString& strDesc)
{
    LString strTag;
    int nPos = sDataStream_ExtractToken(strDesc, 0, NULL, "[", strTag);
    for ( ;; )
    {
        nPos = sDataStream_ExtractToken(strDesc, nPos, NULL, ":", strTag);
        sDataStream* pStream = CreateDataStream(sDataStream_PackFourCC(strTag));
        // An unknown tag (no stream) ends the list like a failed parse (the original calls Parse
        // through the NULL stream).
        if ( !pStream )
            return;
        if ( !pStream->Parse(strDesc, &nPos) )
        {
            delete pStream;
            return;
        }

        m_mapAll.insert(DataStreamMap::value_type(pStream->m_strName, pStream));
        if ( pStream->m_nTarget == sDataStream::TARGET_A )
            m_mapA.insert(DataStreamMap::value_type(pStream->m_strName, pStream));
        else if ( pStream->m_nTarget == sDataStream::TARGET_P )
            m_mapP.insert(DataStreamMap::value_type(pStream->m_strName, pStream));

        nPos = sDataStream_ExtractToken(strDesc, nPos, ",", "[", strTag);
        if ( nPos == -1 )
            return;
    }
}

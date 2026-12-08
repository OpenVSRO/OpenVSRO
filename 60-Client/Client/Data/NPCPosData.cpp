#include "NPCPosData.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x97B8D0: the stores in the binary's order (z, y, x, cell, mesh, region, ID).
CNPCPosData::CNPCPosData()
{
    m_Place.z = 0.0f;
    m_Place.y = 0.0f;
    m_Place.x = 0.0f;
    m_Place.dw00 = 0;
    m_Place.dw04 = 0;
    m_Place.wRegionID = 0;
    m_dwID = 0;
}

// 0x97B840
CNPCPosData::~CNPCPosData()
{
}

// 0x97B8B0
NavPlace* CNPCPosData::GetPlace()
{
    return &m_Place;
}

// 0x97B8C0
DWORD CNPCPosData::GetID()
{
    return m_dwID;
}

// 0x97B850
DWORD CNPCPosData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_dwID = pLine->ReadInt(NULL, true);
    m_Place.wRegionID = (WORD)pLine->ReadInt(NULL, true);
    m_Place.x = pLine->ReadFloat(NULL, true);
    m_Place.y = pLine->ReadFloat(NULL, true);
    m_Place.z = pLine->ReadFloat(NULL, true);
    return m_dwID;
}

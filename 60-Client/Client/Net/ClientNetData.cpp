#include "ClientNetData.h"

#include <string.h>

CClientNetData* g_pClientNetData;    // 0x115B0BC

CClientNetData::CClientNetData()
{
    m_dwLocalIP = 0;
    m_dw21C = 0;
    m_wPeerParam = 0;
    m_bySelfSlot = 0;
    m_pPairTable = new PEER_PAIR_TABLE;
    memset(&m_ServerAddr, 0, sizeof(m_ServerAddr));
    m_ServerAddr.sin_family = AF_INET;
}

CClientNetData::~CClientNetData()
{
    if (m_pPairTable)
    {
        delete m_pPairTable;
        m_pPairTable = NULL;
    }
}

#include "CVBStatic.h"
#include "client/renderer/GfxBuffer.h"
#include <string.h>              // memcpy, memset
#include <stdio.h>              // _snprintf
#include "BSLib/BSDebug.h"      // BSAssertDialog
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device

static const char* const s_szFile =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\VertexBuffer.cpp";


namespace {
}

// ---- ctor / dtor ---------------------------------------------------------------------------------
CVBStatic::CVBStatic()
{
    // The IVertexBuffer / IVBStatic bases construct first (zeroing the descriptor dwords / vptr).
    m_pVB = 0;
    memset(&m_desc, 0, sizeof(m_desc));
    m_pLockedBuf = 0;
    m_iLockedByte = 0;
}

CVBStatic::~CVBStatic()
{
    Release();
}

// ---- IVertexBuffer overrides ---------------------------------------------------------------------
void CVBStatic::Release()
{
    Unlock();
    if (m_pVB)
        m_pVB->Release();
    m_pVB = 0;
}

int CVBStatic::InitializeDescriptor(const int* pFvf, int nStride, const int* pCount, int bUseSW)
{
    // slot 2 == Create. Fill the IVertexBuffer descriptor fields, then build the D3D buffer.
    IVertexBuffer::InitializeDescriptor(pFvf, nStride, pCount, 0);

    DWORD dwUsage = D3DUSAGE_WRITEONLY;                       // 8
    if (bUseSW == 1)
        dwUsage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;   // 0x18

    m_desc.Format = D3DFMT_VERTEXDATA;    // 100
    m_desc.Type = D3DRTYPE_VERTEXBUFFER;  // 6
    m_desc.Usage = dwUsage;
    m_desc.Pool = D3DPOOL_MANAGED;        // 1
    m_desc.Size = nStride * (*pCount);
    m_desc.FVF = (DWORD)*pFvf;

    HRESULT hr = gfx::CreateVertexBuffer(g_RStateMgr.m_pDevice, m_field04 * nStride, dwUsage, (DWORD)*pFvf,
                                              D3DPOOL_MANAGED, &m_pVB);
    if (hr != 0)
    {
        char detail[512];
        // quirk: the 8th value is m_iLockedByte (+0x3C), which is still 0 here.
        _snprintf(detail, sizeof(detail), "\r\n-> (%d, %d, %d, %d, %d, %d, %d, %d)",
                  m_field04, m_field08, m_field0C, m_field10, m_field14, (int)dwUsage, bUseSW, m_iLockedByte);
        BSAssertDialog(270, s_szFile, "(VBStatic) Buffer Create Error. (%d)%s", (int)hr, detail);
        return 0;
    }
    return m_pVB != NULL;   // quirk: an existing m_pVB is not released before re-Create (leak)
}

void* CVBStatic::Lock(unsigned nCount, int* pOutStartVertex)
{
    *pOutStartVertex = 0;
    // quirk: compares against total capacity, not the remaining room (capacity - write position).
    if (nCount > (unsigned)m_field04)
    {
        BSAssertDialog(283, s_szFile, "Static Vertex Lock Error (%d>%d)", nCount, m_field04);
        return 0;
    }
    if (!m_pVB)
        return 0;   // quirk: silent null return

    void* pData = 0;
    HRESULT hr = gfx::LockBuffer(m_pVB, m_field08 * m_field10, nCount * m_field10, &pData, D3DLOCK_NOSYSLOCK);
    if (hr != 0)
    {
        BSDebugOutput("Static Vertex Buffer Lock Error.");
        return 0;
    }
    m_field0C = 1;
    *pOutStartVertex = m_field08;
    m_field08 += nCount;
    return pData;
}

void CVBStatic::Unlock()
{
    if (m_field0C && m_pVB)
    {
        gfx::UnlockBuffer(m_pVB);
        m_field0C = 0;
    }
}

// ---- IVBStatic getters ---------------------------------------------------------------------------
int  CVBStatic::GetVertexCapacity() { return m_field04; }
int  CVBStatic::GetVertexStride()   { return m_field10; }
int  CVBStatic::GetVertexFormat()   { return m_field14; }
int  CVBStatic::IsLocked()          { return m_field0C; }
GfxVertexBuffer* CVBStatic::GetVertexBuffer() { return m_pVB; }

// ---- IVBStatic write cycle -----------------------------------------------------------------------
int CVBStatic::BeginWrite(int nVertexCount)
{
    if (nVertexCount == 0)
        nVertexCount = m_field04;   // whole buffer
    m_field08 = 0;                  // reset the write cursor

    int nStartVertex;
    m_pLockedBuf = Lock((unsigned)nVertexCount, &nStartVertex);
    if (!m_pLockedBuf)
        return 0;
    m_iLockedByte = nVertexCount * m_field10;
    return 1;
}

void CVBStatic::EndWrite()
{
    m_pLockedBuf = 0;
    m_iLockedByte = 0;
    Unlock();
}

void CVBStatic::Write(const void* pSrc, size_t nSize)
{
    if (!(m_pLockedBuf && m_field0C))
        BSAssertDialog(351, s_szFile, "m_pLockedBuf && m_bLocked");
    m_iLockedByte -= (int)nSize;
    if (m_iLockedByte < 0)
        BSAssertDialog(354, s_szFile, "m_iLockedByte >= 0");   // quirk: debug-break only, memcpy proceeds
    memcpy(m_pLockedBuf, pSrc, nSize);
    m_pLockedBuf = (char*)m_pLockedBuf + nSize;
}

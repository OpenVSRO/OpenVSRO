#include "CVBDynamic.h"
#include "client/renderer/GfxBuffer.h"
#include <string.h>              // memcpy, memset
#include <stdio.h>              // _snprintf
#include "BSLib/BSDebug.h"      // BSAssertDialog
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device

static const char* const s_szFile =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\VertexBuffer.cpp";


namespace {
}

CVBDynamic g_DynamicVB;   // 0x1119F58 (static instance; Create/Release are driven externally)

// ---- ctor / dtor ---------------------------------------------------------------------------------
CVBDynamic::CVBDynamic()
{
    m_pVB = 0;
    memset(&m_desc, 0, sizeof(m_desc));
    m_bDiscardNext = 1;   // the first Lock discards
    m_iLockedByte = 0;
}

CVBDynamic::~CVBDynamic()
{
    Release();
}

// ---- IVertexBuffer overrides ---------------------------------------------------------------------
void CVBDynamic::Release()
{
    Unlock();
    if (m_pVB)
        m_pVB->Release();
    m_pVB = 0;
}

int CVBDynamic::InitializeDescriptor(const int* pFvf, int nStride, const int* pCount, int bUseSW)
{
    // slot 2 == Create. Fill the descriptor, then build a DYNAMIC / DEFAULT-pool buffer.
    IVertexBuffer::InitializeDescriptor(pFvf, nStride, pCount, 0);

    DWORD dwUsage = D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY;             // 0x208
    if (bUseSW == 1)
        dwUsage = D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;  // 0x218

    m_desc.Format = D3DFMT_VERTEXDATA;    // 100
    m_desc.Type = D3DRTYPE_VERTEXBUFFER;  // 6
    m_desc.Usage = dwUsage;
    m_desc.Pool = D3DPOOL_DEFAULT;        // 0
    m_desc.Size = nStride * (*pCount);
    m_desc.FVF = (DWORD)*pFvf;

    HRESULT hr = gfx::CreateVertexBuffer(g_RStateMgr.m_pDevice, m_field04 * nStride, dwUsage, (DWORD)*pFvf,
                                              D3DPOOL_DEFAULT, &m_pVB);
    if (hr != 0)
    {
        char detail[512];
        // quirk: argument order differs from CVBStatic (bUseSW before Usage); 9th value is +0x3C (0).
        _snprintf(detail, sizeof(detail), "\r\n-> (%d, %d, %d, %d, %d, %d, %d, %d, %d)",
                  m_field04, m_field08, m_field0C, m_field10, m_field14, bUseSW, (int)dwUsage,
                  m_bDiscardNext, m_iLockedByte);
        // "Craete" typo is from the original.
        BSAssertDialog(197, s_szFile, "(VBDynamic) Buffer Craete Error. (%d)%s", (int)hr, detail);
        return 0;
    }
    return m_pVB != NULL;   // quirk: an existing m_pVB is not released before re-Create (leak)
}

void* CVBDynamic::Lock(unsigned nCount, int* pOutStartVertex)
{
    *pOutStartVertex = 0;
    // quirk: compares against total capacity; overflow is handled by the DISCARD wrap below.
    if (nCount > (unsigned)m_field04)
    {
        BSAssertDialog(111, s_szFile, "Dynamic Vertex Lock Error (%d>%d)", nCount, m_field04);
        return 0;
    }
    if (!m_pVB)
        return 0;   // quirk: silent null return

    DWORD dwFlags = D3DLOCK_NOSYSLOCK | D3DLOCK_NOOVERWRITE;   // 0x1800
    if (m_bDiscardNext || (unsigned)(m_field08) + nCount > (unsigned)m_field04)
    {
        m_bDiscardNext = 0;
        m_field08 = 0;                                         // wrap to the start of the ring
        dwFlags = D3DLOCK_NOSYSLOCK | D3DLOCK_DISCARD;         // 0x2800
    }

    void* pData = 0;
    HRESULT hr = gfx::LockBuffer(m_pVB, m_field08 * m_field10, nCount * m_field10, &pData, dwFlags);
    if (hr != 0)
    {
        // quirk: the error logs the (null) data pointer, not hr.
        BSDebugOutput("Dynamic Vertex Buffer Lock Error (%d,%d, %d, %x)", m_field08, m_field10, nCount, pData);
        return 0;
    }
    m_field0C = 1;
    *pOutStartVertex = m_field08;   // pre-advance cursor
    m_field08 += nCount;
    return pData;
}

void CVBDynamic::Unlock()
{
    if (m_field0C && m_pVB)
    {
        gfx::UnlockBuffer(m_pVB);
        m_field0C = 0;
    }
}

// ---- IVBDynamic getters --------------------------------------------------------------------------
int  CVBDynamic::GetVertexCapacity() { return m_field04; }
int  CVBDynamic::GetVertexStride()   { return m_field10; }
int  CVBDynamic::GetVertexFormat()   { return m_field14; }
int  CVBDynamic::IsLocked()          { return m_field0C; }
GfxVertexBuffer* CVBDynamic::GetVertexBuffer() { return m_pVB; }
int  CVBDynamic::GetLockedByteCount() const { return m_iLockedByte; }

// ---- IVBDynamic upload ---------------------------------------------------------------------------
int CVBDynamic::UploadVertices(const void* pSrc, int nSrcBytes, int* pOutStartVertex)
{
    if (nSrcBytes % m_field10 != 0)
        BSAssertDialog(82, s_szFile, "(iSrcByte %% m_nVSize) == 0");   // debug-break only, then proceeds

    void* pData = Lock((unsigned)(nSrcBytes / m_field10), pOutStartVertex);
    if (!pData)
        return 0;

    __try
    {
        memcpy(pData, pSrc, nSrcBytes);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Unlock();
        return 0;
    }
    Unlock();
    return 1;
}

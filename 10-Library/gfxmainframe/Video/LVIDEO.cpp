#include "LVIDEO.h"

// 0x110FBC0
CLVIDEO g_LVideo;

// 0xBAB4E0
CLVIDEO::CLVIDEO()
{
    m_bInit = false;
    m_bFullScreen = false;
}

// 0xBABA40
CLVIDEO::~CLVIDEO()
{
    Close();
}

// 0xBAB5D0
int CLVIDEO::Close()
{
    m_TextDib.Release();
    if (m_bInit == true)
    {
        if (m_bFullScreen == true)
            CLDDRAW::Release();
        else
            m_DibMem.Release();
    }
    m_bInit = false;
    m_dw838 = 0;
    m_dw83C = 0xFFFFFFFF;
    return 0;
}

// 0xBAB620
BOOL CLVIDEO::IsLocked()
{
    return m_Lock.bLocked;
}

// 0xBAB690
SVideoLock* CLVIDEO::GetMemoryPtr()
{
    if (m_bInit != true)
        return NULL;
    if (!IsLocked())
        MessageBoxA(m_hWnd, "GetMemoryPtr", NULL, 0);
    if (m_Lock.bLocked)
        return &m_Lock;
    return NULL;
}

// 0xBAB6D0
void CLVIDEO::Present()
{
    if (m_bInit)
    {
        if (m_bFullScreen)
        {
            Flip();
            return;
        }
        HDC hDC = GetDC(m_hWnd);
        m_DibMem.Draw(hDC);
        ReleaseDC(m_hWnd, hDC);
    }
}

// 0xBABD60
BOOL CLVIDEO::Lock()
{
    if (m_bInit != true)
        return FALSE;
    if (IsLocked())
    {
        MessageBoxA(m_hWnd, "lock2", NULL, 0);
        *(char*)NULL = 0;
    }
    if (m_bFullScreen)
        return CLDDRAW::Lock(&m_Lock);
    return m_DibMem.Lock(&m_Lock);
}

// 0xBABDC0
BOOL CLVIDEO::Unlock()
{
    if (m_bInit != true)
        return FALSE;
    if (!IsLocked())
        MessageBoxA(m_hWnd, "Unlock2", NULL, 0);
    if (m_bFullScreen)
        return CLDDRAW::Unlock(&m_Lock);
    return m_DibMem.Unlock(&m_Lock);
}

#include "gfx/gfxmainframe/LogViewerMgr.h"

#include "gfx/gfxmainframe/LogViewer.h"

namespace
{
    enum
    {
        MAX_LOG_VIEWERS = 10000
    };
}

// 0xBB9540
CLogViewerMgr::CLogViewerMgr()
{
    m_dwLastHandle = 0;
    m_mapViewer.clear();
}

// 0xBB9500
CLogViewerMgr::~CLogViewerMgr()
{
}

// 0xBB9270
DWORD CLogViewerMgr::Create(BOOL bEnableSave, int nWidth, int nHeight, const char* szName,
                            const char* szLogFolder)
{
    if (m_mapViewer.size() == MAX_LOG_VIEWERS)
    {
        return 0;
    }
    CLogViewer* pViewer = new CLogViewer;
    if (pViewer == NULL)
    {
        return 0;
    }

    // The next free handle; 0 is skipped.
    do
    {
        if (++m_dwLastHandle == 0)
        {
            m_dwLastHandle = 1;
        }
    }
    while (m_mapViewer.find(m_dwLastHandle) != m_mapViewer.end());
    DWORD dwHandle = m_dwLastHandle;

    if (pViewer->Create(this, dwHandle, bEnableSave, nWidth, nHeight, szName, szLogFolder,
                        (HBRUSH)GetStockObject(BLACK_BRUSH)) != TRUE)
    {
        delete pViewer;
        return 0;
    }

    char szText[256];
    wsprintfA(szText, "[ Handle : %d ]\r\n", dwHandle);
    pViewer->AddLog(szText);
    if (bEnableSave)
    {
        wsprintfA(szText, "[ CreateMenu : Enable Save... ]\r\n");
    }
    else
    {
        wsprintfA(szText, "[ CreateMenu : DIsable Save... ]\r\n");
    }
    pViewer->AddLog(szText);
    wsprintfA(szText, "[ Log Out Folder : %s ]\r\n", szLogFolder);
    pViewer->AddLog(szText);
    pViewer->AddHeader("Start Log...");
    m_mapViewer[dwHandle] = pViewer;
    return dwHandle;
}

// 0xBB8D40
DWORD CLogViewerMgr::Remove(DWORD dwHandle)
{
    CLogViewerMap::iterator it = m_mapViewer.find(dwHandle);
    if (it == m_mapViewer.end())
    {
        return 0;
    }
    CLogViewer* pViewer = it->second;
    m_mapViewer.erase(it);
    delete pViewer;
    return dwHandle;
}

// 0xBB8DC0
BOOL CLogViewerMgr::Close(DWORD dwHandle)
{
    CLogViewerMap::iterator it = m_mapViewer.find(dwHandle);
    if (it == m_mapViewer.end())
    {
        return FALSE;
    }
    // Unlike ClearLog / AddLog, no NULL check.
    return it->second->Close();
}

// 0xBB8E20
BOOL CLogViewerMgr::ClearLog(DWORD dwHandle)
{
    CLogViewerMap::iterator it = m_mapViewer.find(dwHandle);
    if (it == m_mapViewer.end())
    {
        return FALSE;
    }
    CLogViewer* pViewer = it->second;
    if (pViewer == NULL)
    {
        return FALSE;
    }
    return pViewer->ClearLog();
}

// 0xBB8E80
BOOL CLogViewerMgr::AddLog(DWORD dwHandle, const char* szText)
{
    CLogViewerMap::iterator it = m_mapViewer.find(dwHandle);
    if (it == m_mapViewer.end())
    {
        return FALSE;
    }
    CLogViewer* pViewer = it->second;
    if (pViewer == NULL)
    {
        return FALSE;
    }
    return pViewer->AddLog(szText);
}

// 0xBB8EE0
BOOL CLogViewerMgr::IsExist(DWORD dwHandle)
{
    return m_mapViewer.find(dwHandle) != m_mapViewer.end();
}

// 0xBB8F20
BOOL CLogViewerMgr::CloseAll()
{
    // Not in the original (fix): in the original, Close destroys the window, whose WM_DESTROY handler erases this entry
    // (Remove); the loop then advances the iterator of the freed tree node.
    for (CLogViewerMap::iterator it = m_mapViewer.begin(); it != m_mapViewer.end(); )
    {
        DWORD dwHandle = it->first;
        ++it;
        Close(dwHandle);
    }
    return TRUE;
}

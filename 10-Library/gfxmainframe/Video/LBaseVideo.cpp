#include "LBaseVideo.h"

#include <string.h>

// 0xBAD3F0 (m_Lock by its inline constructor)
CLBaseVideo::CLBaseVideo()
{
    memset(m_aFont, 0, sizeof(m_aFont));
    memset(m_aFontResource, 0, sizeof(m_aFontResource));
    memset(m_abyBuffer404, 0, sizeof(m_abyBuffer404));
    memset(m_abyBuffer04, 0, sizeof(m_abyBuffer04));
}

// 0xBAD1F0
CLBaseVideo::~CLBaseVideo()
{
    for (int i = 0; i < 3; ++i)
    {
        if (m_aFont[i].bCreated)
        {
            DeleteObject(m_aFont[i].hFont);
            m_aFont[i].bCreated = FALSE;
        }
    }
    for (int i = 0; i < 5; ++i)
    {
        if (m_aFontResource[i].bAdded)
        {
            if (RemoveFontResourceA(m_aFontResource[i].szPath))
                m_aFontResource[i].bAdded = FALSE;
        }
    }
}

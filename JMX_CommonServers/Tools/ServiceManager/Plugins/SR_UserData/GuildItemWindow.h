#pragma once

#include "UserDataUtil.h"

class CGuildItemWindow : public ServerFramework::CWin32Dialog
{
public:
    CGuildItemWindow();
    virtual ~CGuildItemWindow();
    bool Create(HINSTANCE instance, CWindowBase* parent);
    void EnableQuery();
    void Clear();
    void ReadItems(ServerFramework::CMassiveMsg& message);

private:
    LRESULT OnNotify(WPARAM, LPARAM);
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);

    HWND m_hShard;
    HWND m_hItems;
    std::vector<__int64> m_serials;
};

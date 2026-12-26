#pragma once

#include "UserDataUtil.h"
#include "ChildBindOptWindow.h"

class CItemWindow : public ServerFramework::CWin32Dialog
{
public:
    CItemWindow();
    virtual ~CItemWindow();
    bool Create(HINSTANCE instance, CWindowBase* parent);
    void EnableQuery();
    void Clear();
    void ReadItems(ServerFramework::CMassiveMsg& message, BYTE selector);

private:
    LRESULT OnNotify(WPARAM, LPARAM);
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);

    HWND m_hShard;
    HWND m_hTarget;
    HWND m_hItems;
    std::vector<__int64> m_serials;
    std::vector<UD_BIND_OPTION> m_bindOptions;
};

#pragma once
#include <windows.h>
#include <commctrl.h>
#include "project/win32_ui_compat.h"
#include <stdio.h>
#include <string.h>

// Shared by all native server windows; no changes to reconstructed object layouts.
namespace ServerTheme {
class ScopedFont {
    HDC dc;HFONT font;int saved;
public:
    ScopedFont(HDC target,int height=13):dc(target){saved=SaveDC(dc);font=CreateFontA(-height,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");SelectObject(dc,font);}
    ~ScopedFont(){RestoreDC(dc,saved);DeleteObject(font);}
};
enum { Light = 0xE810, Dark = 0xE811, Blue = 0xE812, Teal = 0xE813, Violet = 0xE814 };
struct State {
    bool dark; int accent; char settings[MAX_PATH]; HBRUSH lightBrush, darkBrush;
    State() : dark(true), accent(0), lightBrush(NULL), darkBrush(NULL) {
        GetModuleFileNameA(NULL, settings, MAX_PATH);
        char* slash = strrchr(settings, '\\');
        if (slash) strcpy_s(slash+1, MAX_PATH-(slash+1-settings), "ServerUI.ini");
        dark = GetPrivateProfileIntA("Appearance", "Dark", 1, settings) != 0;
        accent = GetPrivateProfileIntA("Appearance", "Accent", 0, settings) % 3;
    }
    ~State() { if(lightBrush)DeleteObject(lightBrush); if(darkBrush)DeleteObject(darkBrush); }
};
inline State& Current() { static State state; return state; }
inline COLORREF Background() { return Current().dark ? RGB(13,20,34) : RGB(245,247,251); }
inline COLORREF Panel() { return Current().dark ? RGB(22,31,50) : RGB(255,255,255); }
inline COLORREF Text() { return Current().dark ? RGB(229,235,246) : RGB(23,34,59); }
inline COLORREF Muted() { return Current().dark ? RGB(142,157,184) : RGB(122,135,159); }
inline COLORREF Border() { return Current().dark ? RGB(41,52,74) : RGB(233,237,245); }
inline COLORREF Accent() {
    const COLORREF colors[] = { RGB(59,130,246), RGB(13,148,136), RGB(139,92,246) };
    return colors[Current().accent];
}
inline int TopInset(HWND window) { return GetPropA(window,"ServerTheme.Active") ? 68 : 0; }
inline void Banner(HWND window,HDC dc) {
    RECT rect;GetClientRect(window,&rect);rect.bottom=68;
    HBRUSH brush=CreateSolidBrush(Panel());FillRect(dc,&rect,brush);DeleteObject(brush);
    RECT stripe={0,0,4,68};brush=CreateSolidBrush(Accent());FillRect(dc,&stripe,brush);DeleteObject(brush);
    int saved=SaveDC(dc);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Text());
    HFONT font=CreateFontA(21,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    SelectObject(dc,font);char title[192];GetWindowTextA(window,title,sizeof(title));
    RECT heading={20,10,rect.right-230,37};DrawTextA(dc,title,-1,&heading,DT_SINGLELINE|DT_END_ELLIPSIS);
    HFONT small=CreateFontA(12,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    SelectObject(dc,small);SetTextColor(dc,Muted());RECT detail={21,40,rect.right-230,62};
    DrawTextA(dc,"OPERATIONS  /  TOPOLOGY  /  PERFORMANCE  /  EVENT STREAM",-1,&detail,DT_SINGLELINE|DT_END_ELLIPSIS);
    RestoreDC(dc,saved);DeleteObject(font);DeleteObject(small);
}
inline bool DrawButton(LPARAM value) {
    DRAWITEMSTRUCT* draw=reinterpret_cast<DRAWITEMSTRUCT*>(value);
    if(!draw || (draw->CtlID!=Light && draw->CtlID!=Dark))return false;
    int saved=SaveDC(draw->hDC);bool active=(draw->CtlID==Dark)==Current().dark;
    HBRUSH background=CreateSolidBrush(Panel());FillRect(draw->hDC,&draw->rcItem,background);DeleteObject(background);
    HBRUSH brush=CreateSolidBrush(active?Accent():Panel());HPEN pen=CreatePen(PS_SOLID,1,active?Accent():Border());
    SelectObject(draw->hDC,brush);SelectObject(draw->hDC,pen);
    RECT rect=draw->rcItem;RoundRect(draw->hDC,rect.left,rect.top,rect.right,rect.bottom,10,10);
    SetBkMode(draw->hDC,TRANSPARENT);SetTextColor(draw->hDC,active?RGB(255,255,255):Text());
    DrawTextA(draw->hDC,draw->CtlID==Light?"Light":"Dark",-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    if(draw->itemState&ODS_FOCUS){InflateRect(&rect,-4,-4);DrawFocusRect(draw->hDC,&rect);}
    RestoreDC(draw->hDC,saved);DeleteObject(brush);DeleteObject(pen);return true;
}
inline void LayoutButtons(HWND window,int width) {
    MoveWindow(GetDlgItem(window,Light),width-218,19,96,32,TRUE);
    MoveWindow(GetDlgItem(window,Dark),width-112,19,96,32,TRUE);
}
inline LRESULT CALLBACK HeaderProc(HWND window,UINT message,WPARAM wParam,LPARAM lParam) {
    WNDPROC old=reinterpret_cast<WNDPROC>(GetPropA(window,"ServerTheme.HeaderProc"));
    if(message==WM_PAINT) {
        PAINTSTRUCT paint; HDC dc=BeginPaint(window,&paint); RECT client;GetClientRect(window,&client);
        HBRUSH brush=CreateSolidBrush(Panel());FillRect(dc,&client,brush);DeleteObject(brush);
        int saved=SaveDC(dc); SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Muted());
        HFONT font=reinterpret_cast<HFONT>(SendMessageA(window,WM_GETFONT,0,0));if(font)SelectObject(dc,font);
        int count=Header_GetItemCount(window);
        for(int i=0;i<count;++i) {
            RECT rect;Header_GetItemRect(window,i,&rect);char text[256]={0};HDITEMA item={0};
            item.mask=HDI_TEXT;item.pszText=text;item.cchTextMax=sizeof(text);SendMessageA(window,HDM_GETITEMA,i,reinterpret_cast<LPARAM>(&item));
            rect.left+=10;DrawTextA(dc,text,-1,&rect,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
        HPEN pen=CreatePen(PS_SOLID,2,Accent());SelectObject(dc,pen);MoveToEx(dc,0,client.bottom-1,NULL);LineTo(dc,client.right,client.bottom-1);
        RestoreDC(dc,saved);DeleteObject(pen);EndPaint(window,&paint);return 0;
    }
    if(message==WM_ERASEBKGND)return 1;
    if(message==WM_NCDESTROY)RemovePropA(window,"ServerTheme.HeaderProc");
    return old?CallWindowProcA(old,window,message,wParam,lParam):DefWindowProcA(window,message,wParam,lParam);
}
inline HBRUSH Brush() {
    HBRUSH& value = Current().dark ? Current().darkBrush : Current().lightBrush;
    if (!value) value = CreateSolidBrush(Background());
    return value;
}
inline void Save() {
    WritePrivateProfileStringA("Appearance", "Dark", Current().dark ? "1" : "0", Current().settings);
    char value[12]; sprintf_s(value, "%d", Current().accent);
    WritePrivateProfileStringA("Appearance", "Accent", value, Current().settings);
}
inline BOOL CALLBACK ApplyChild(HWND window, LPARAM) {
    char type[64]; GetClassNameA(window,type,sizeof(type));
    if (strcmp(type, "SysListView32") == 0) {
        ListView_SetBkColor(window, Panel()); ListView_SetTextBkColor(window,Panel());
        ListView_SetTextColor(window,Text());
    }
    if (strcmp(type,"SysTreeView32")==0) {
        TreeView_SetBkColor(window,Panel()); TreeView_SetTextColor(window,Text());
    }
    if(strcmp(type,"SysHeader32")==0 && !GetPropA(window,"ServerTheme.HeaderProc")) {
        WNDPROC previous=reinterpret_cast<WNDPROC>(SetWindowLongPtrA(window,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(HeaderProc)));
        SetPropA(window,"ServerTheme.HeaderProc",reinterpret_cast<HANDLE>(previous));
    }
    SendMessageA(window,WM_THEMECHANGED,0,0);
    InvalidateRect(window,NULL,TRUE);
    return TRUE;
}
inline void Apply(HWND window) {
    HMODULE dwm = LoadLibraryA("dwmapi.dll");
    if (dwm) {
        typedef HRESULT (WINAPI *SetAttribute)(HWND,DWORD,LPCVOID,DWORD);
        SetAttribute set = reinterpret_cast<SetAttribute>(GetProcAddress(dwm,"DwmSetWindowAttribute"));
        BOOL dark = Current().dark;
        if(set) {
            if(FAILED(set(window,20,&dark,sizeof(dark))))set(window,19,&dark,sizeof(dark));
            COLORREF caption=Background(), text=Text();set(window,35,&caption,sizeof(caption));set(window,36,&text,sizeof(text));
        }
        FreeLibrary(dwm);
    }
    EnumChildWindows(window,ApplyChild,0);
    RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
inline void AddMenu(HWND window) {
    SetPropA(window,"ServerTheme.Active",reinterpret_cast<HANDLE>(static_cast<INT_PTR>(1)));
    HMENU menu=CreatePopupMenu();
    AppendMenuA(menu,MF_STRING,Light,"Light"); AppendMenuA(menu,MF_STRING,Dark,"Dark");
    AppendMenuA(menu,MF_SEPARATOR,0,NULL);
    AppendMenuA(menu,MF_STRING,Blue,"Blue accent"); AppendMenuA(menu,MF_STRING,Teal,"Teal accent");
    AppendMenuA(menu,MF_STRING,Violet,"Violet accent");
    CheckMenuRadioItem(menu,Light,Dark,Current().dark?Dark:Light,MF_BYCOMMAND);
    CheckMenuRadioItem(menu,Blue,Violet,Blue+Current().accent,MF_BYCOMMAND);
    AppendMenuA(GetMenu(window),MF_POPUP,reinterpret_cast<UINT_PTR>(menu),"Appearance");
    CreateWindowExA(0,"BUTTON","Light",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,0,96,32,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(Light)),GetModuleHandleA(NULL),NULL);
    CreateWindowExA(0,"BUTTON","Dark",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,0,96,32,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(Dark)),GetModuleHandleA(NULL),NULL);
    RECT client;GetClientRect(window,&client);SendMessageA(window,WM_SIZE,0,MAKELPARAM(client.right,client.bottom));
    DrawMenuBar(window); Apply(window);
}
inline void Select(HWND window, UINT command) {
    if(command==Light||command==Dark)Current().dark=command==Dark;
    if(command>=Blue&&command<=Violet)Current().accent=command-Blue;
    Save();
    HMENU root=reinterpret_cast<HMENU>(GetPropA(window,"ServerWorkspace.Menu"));if(!root)root=GetMenu(window);
    HMENU menu=GetSubMenu(root,GetMenuItemCount(root)-1);
    CheckMenuRadioItem(menu,Light,Dark,Current().dark?Dark:Light,MF_BYCOMMAND);
    CheckMenuRadioItem(menu,Blue,Violet,Blue+Current().accent,MF_BYCOMMAND);
    Apply(window);
}
}

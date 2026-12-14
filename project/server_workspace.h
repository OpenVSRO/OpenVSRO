#pragma once
#include "project/server_theme.h"
#include "project/server_health.h"
#include <objidl.h>
#include <gdiplus.h>
#include <psapi.h>
#include <shellapi.h>
#include <vector>
#include <algorithm>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"psapi.lib")
#pragma comment(lib,"shell32.lib")

// In-process UI of each original server executable. No managed host or companion process.
namespace ServerWorkspace {
enum { Overview=0xE830, Topology, Events, Performance, Reports, Appearance,
       Folder=0xE840, RefreshReports, SaveLog, Options, LayoutMessage=WM_APP+0x371,
       Timer=0x7352, ReportList=0xE850 };
struct ReportEntry { char name[MAX_PATH]; FILETIME time; ULONGLONG size; };
struct Runtime {
    WNDPROC previous; HMENU menu; HWND monitor, main, logs, reportList;
    UINT page; int width,height; DWORD port,pid,tick; LONG events;
    DWORD bodyCount,cordCount; int bodyState; ULONGLONG cpuTime; double cpu;
    SIZE_T memory; HFONT font; HICON icon;
    char module[128],directory[MAX_PATH]; std::vector<ReportEntry> reports;std::vector<double> samples;
    Runtime():previous(NULL),menu(NULL),monitor(NULL),main(NULL),logs(NULL),reportList(NULL),
        page(Overview),width(1),height(1),port(0),pid(GetCurrentProcessId()),tick(GetTickCount()),
        events(0),bodyCount(0),cordCount(0),bodyState(0),cpuTime(0),cpu(0),memory(0),font(NULL),icon(NULL)
    { module[0]=directory[0]=0; }
};
inline Runtime* Get(HWND window) { return reinterpret_cast<Runtime*>(GetPropA(window,"ServerWorkspace.Runtime")); }
inline Gdiplus::Color Color(COLORREF c) { return Gdiplus::Color(255,GetRValue(c),GetGValue(c),GetBValue(c)); }
inline void Rounded(Gdiplus::Graphics& g,float x,float y,float w,float h,COLORREF fill,COLORREF edge,int radius=12)
{
    if(w<=1||h<=1)return;float d=(float)radius*2;Gdiplus::GraphicsPath path;
    path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);
    path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);path.CloseFigure();
    Gdiplus::SolidBrush brush(Color(fill));Gdiplus::Pen pen(Color(edge),1);g.FillPath(&brush,&path);g.DrawPath(&pen,&path);
}
inline void Text(Gdiplus::Graphics& g,const char* text,float x,float y,float w,float h,float size,COLORREF color,bool bold=false)
{
    wchar_t wide[1024];MultiByteToWideChar(CP_ACP,0,text,-1,wide,1024);wide[1023]=0;
    Gdiplus::FontFamily family(L"Segoe UI");Gdiplus::Font font(&family,size,bold?Gdiplus::FontStyleBold:Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    Gdiplus::SolidBrush brush(Color(color));Gdiplus::StringFormat format;
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);format.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    g.DrawString(wide,-1,&font,Gdiplus::RectF(x,y,w,h),&format,&brush);
}
inline void Glyph(Gdiplus::Graphics& g,int kind,float x,float y,COLORREF color)
{
    Gdiplus::Pen p(Color(color),1.6f);p.SetLineJoin(Gdiplus::LineJoinRound);
    if(kind==0){for(int i=0;i<4;i++)g.DrawRectangle(&p,x+(i%2)*10,y+(i/2)*10,6.5f,6.5f);}
    else if(kind==1){g.DrawRectangle(&p,x+6,y,6.0f,6.0f);g.DrawRectangle(&p,x,y+12,6.0f,6.0f);g.DrawRectangle(&p,x+12,y+12,6.0f,6.0f);g.DrawLine(&p,x+9,y+6,x+9,y+9);g.DrawLine(&p,x+3,y+9,x+15,y+9);g.DrawLine(&p,x+3,y+9,x+3,y+12);g.DrawLine(&p,x+15,y+9,x+15,y+12);}
    else if(kind==2){for(int i=0;i<3;i++){g.DrawLine(&p,x,y+i*7,x+2,y+i*7);g.DrawLine(&p,x+6,y+i*7,x+18,y+i*7);}}
    else if(kind==3){g.DrawLine(&p,x,y+17,x,y);g.DrawLine(&p,x,y+17,x+19,y+17);Gdiplus::PointF pts[]={Gdiplus::PointF(x+3,y+13),Gdiplus::PointF(x+8,y+6),Gdiplus::PointF(x+12,y+10),Gdiplus::PointF(x+18,y+2)};g.DrawLines(&p,pts,4);}
    else if(kind==4){g.DrawRectangle(&p,x+2,y,13.0f,18.0f);g.DrawLine(&p,x+6,y+6,x+12,y+6);g.DrawLine(&p,x+6,y+10,x+12,y+10);}
    else {g.DrawEllipse(&p,x,y,18.0f,18.0f);g.DrawLine(&p,x+9,y,x+9,y+18);}
}
inline bool ReportNewer(const ReportEntry& a,const ReportEntry& b) { return CompareFileTime(&a.time,&b.time)>0; }
inline void ReadReports(HWND window)
{
    Runtime* s=Get(window);if(!s)return;s->reports.clear();
    char mask[MAX_PATH];sprintf_s(mask,"%s\\Report\\*",s->directory);WIN32_FIND_DATAA data;
    HANDLE search=FindFirstFileA(mask,&data);
    if(search!=INVALID_HANDLE_VALUE){do{
        if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
        const char* extension=strrchr(data.cFileName,'.');if(!extension||(_stricmp(extension,".txt")&&_stricmp(extension,".dmp")))continue;
        ReportEntry entry;strcpy_s(entry.name,data.cFileName);entry.time=data.ftLastWriteTime;
        entry.size=(static_cast<ULONGLONG>(data.nFileSizeHigh)<<32)|data.nFileSizeLow;s->reports.push_back(entry);
    }while(FindNextFileA(search,&data));FindClose(search);}
    std::sort(s->reports.begin(),s->reports.end(),ReportNewer);if(s->reports.size()>200)s->reports.resize(200);
    SendMessageA(s->reportList,WM_SETREDRAW,FALSE,0);ListView_DeleteAllItems(s->reportList);
    for(size_t i=0;i<s->reports.size();++i){
        LVITEMA item={0};item.mask=LVIF_TEXT;item.iItem=(int)i;item.pszText=s->reports[i].name;
        int index=ListView_InsertItem(s->reportList,&item);char size[40],time[64];
        sprintf_s(size,"%.1f KB",s->reports[i].size/1024.0);ListView_SetItemText(s->reportList,index,1,size);
        FILETIME local;SYSTEMTIME st;FileTimeToLocalFileTime(&s->reports[i].time,&local);FileTimeToSystemTime(&local,&st);
        sprintf_s(time,"%04u-%02u-%02u %02u:%02u:%02u",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond);ListView_SetItemText(s->reportList,index,2,time);
    }
    SendMessageA(s->reportList,WM_SETREDRAW,TRUE,0);InvalidateRect(s->reportList,NULL,TRUE);
}
inline void Place(HWND child,int x,int y,int w,int h,bool show)
{ if(!child)return;ShowWindow(child,show?SW_SHOW:SW_HIDE);if(show)MoveWindow(child,x,y,w>1?w:1,h>1?h:1,TRUE); }
inline void Layout(HWND window)
{
    Runtime* s=Get(window);if(!s)return;RECT rc;GetClientRect(window,&rc);s->width=rc.right;s->height=rc.bottom;
    int left=24,w=rc.right-left-24,bottom=rc.bottom-28;
    const int tabWidths[]={124,140,142,141,164,144};int tabX=24;
    for(int i=0;i<6;i++){MoveWindow(GetDlgItem(window,Overview+i),tabX,88,tabWidths[i],40,TRUE);tabX+=tabWidths[i]+6;}
    MoveWindow(GetDlgItem(window,ServerTheme::Light),rc.right-220,29,88,34,TRUE);
    MoveWindow(GetDlgItem(window,ServerTheme::Dark),rc.right-122,29,88,34,TRUE);
    MoveWindow(GetDlgItem(window,Options),rc.right-325,29,95,34,TRUE);
    for(int i=0;i<3;i++)Place(GetDlgItem(window,ServerTheme::Blue+i),left+24+i*145,289,130,36,s->page==Appearance);
    bool overview=s->page==Overview;
    Place(s->monitor,left+15,195,w-30,bottom-210,s->page==Performance);
    Place(s->logs,left+12,overview?503:195,w-24,overview?bottom-515:bottom-208,overview||s->page==Events);
    Place(s->main,left+12,195,w-24,bottom-208,s->page==Topology);
    Place(s->reportList,left+12,195,w-24,bottom-265,s->page==Reports);
    Place(GetDlgItem(window,Folder),left+18,bottom-52,162,34,s->page==Reports);
    Place(GetDlgItem(window,RefreshReports),left+190,bottom-52,110,34,s->page==Reports);
    Place(GetDlgItem(window,SaveLog),left+310,bottom-52,154,34,s->page==Reports);
    InvalidateRect(window,NULL,FALSE);
}
inline void Metrics(HWND window)
{
    Runtime* s=Get(window);if(!s)return;
    FILETIME create,exit,kernel,user;if(GetProcessTimes(GetCurrentProcess(),&create,&exit,&kernel,&user)){
        ULONGLONG total=(static_cast<ULONGLONG>(kernel.dwHighDateTime)<<32)|kernel.dwLowDateTime;
        total+=(static_cast<ULONGLONG>(user.dwHighDateTime)<<32)|user.dwLowDateTime;
        DWORD now=GetTickCount(),elapsed=now-s->tick;SYSTEM_INFO info;GetSystemInfo(&info);
        if(s->cpuTime&&elapsed&&info.dwNumberOfProcessors)s->cpu=(total-s->cpuTime)/(elapsed*100.0*info.dwNumberOfProcessors);
        s->cpuTime=total;s->tick=now;
    }
    PROCESS_MEMORY_COUNTERS memory={0};memory.cb=sizeof(memory);if(GetProcessMemoryInfo(GetCurrentProcess(),&memory,sizeof(memory)))s->memory=memory.WorkingSetSize;
    s->samples.push_back(s->cpu);if(s->samples.size()>60)s->samples.erase(s->samples.begin());
    RECT top={0,0,s->width,264};InvalidateRect(window,&top,FALSE);
    RECT footer={0,s->height-28,s->width,s->height};InvalidateRect(window,&footer,FALSE);
    if(s->page==Overview){RECT chart={24,272,s->width-24,457};InvalidateRect(window,&chart,FALSE);}
}
inline void Card(Gdiplus::Graphics& g,float x,float y,float w,const char* caption,const char* value,const char* detail)
{ Rounded(g,x,y,w,103,ServerTheme::Panel(),ServerTheme::Border());Text(g,caption,x+18,y+15,w-30,20,10,ServerTheme::Muted());Text(g,value,x+18,y+35,w-30,36,26,ServerTheme::Text(),true);Text(g,detail,x+18,y+78,w-30,18,10,ServerTheme::Muted()); }
inline void Paint(HWND window,HDC dc)
{
    using namespace Gdiplus;Runtime* s=Get(window);if(!s)return;
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    SolidBrush background(Color(ServerTheme::Background()));g.FillRectangle(&background,0,0,s->width,s->height);
    SolidBrush header(Color(ServerTheme::Panel()));g.FillRectangle(&header,0,0,s->width,76);
    ServerHealth::Snapshot health;ServerHealth::Read(&health);
    COLORREF healthColor=health.status==ServerHealth::Ready?RGB(29,187,138):health.status==ServerHealth::Error?RGB(244,83,105):health.status==ServerHealth::Offline?ServerTheme::Muted():RGB(229,170,57);
    Text(g,s->module,24,14,(float)s->width-600,35,25,ServerTheme::Text(),true);
    char subtitle[640];
    sprintf_s(subtitle,"%s / %s",health.phase,health.detail);
    Text(g,subtitle,25,48,(float)s->width-580,22,11,health.status==ServerHealth::Error?healthColor:ServerTheme::Muted());
    Rounded(g,(float)s->width-548,16,190,32,ServerTheme::Background(),healthColor,9);
    SolidBrush statusDot(Color(healthColor));g.FillEllipse(&statusDot,(float)s->width-535,28.0f,7.0f,7.0f);
    Text(g,ServerHealth::Name(health.status),(float)s->width-519,21,150,25,14,healthColor,true);
    char database[80];sprintf_s(database,"Database: %s",ServerHealth::DatabaseName(health.database));
    Text(g,database,(float)s->width-545,52,190,20,10,ServerTheme::Muted());
    Pen divider(Color(ServerTheme::Border()),1);g.DrawLine(&divider,0.0f,75.0f,(float)s->width,75.0f);
    // Content uses the same page geometry with a compact full-width header above it.
    g.TranslateTransform(-208.0f,40.0f);
    float w=(float)s->width-48,bottom=(float)s->height-68;
    if(s->page==Overview){
        float cw=(w-42)/4;char value[64];
        sprintf_s(value,"%.1f%%",s->cpu);Card(g,232,111,cw,"PROCESS CPU",value,"Normalized to host CPU capacity");
        sprintf_s(value,"%.0f MB",s->memory/1048576.0);Card(g,232+cw+14,111,cw,"WORKING SET",value,"Current resident memory");
        sprintf_s(value,"%lu",s->bodyCount);Card(g,232+2*(cw+14),111,cw,"CERTIFIED BODIES",value,"Live architecture records");
        sprintf_s(value,"%lu",s->cordCount);Card(g,232+3*(cw+14),111,cw,"SERVER CORDS",value,"Live route records");
        Rounded(g,232,232,w,184,ServerTheme::Panel(),ServerTheme::Border());Text(g,"Process activity",249,244,w-35,22,13,ServerTheme::Text(),true);
        Pen grid(Color(ServerTheme::Border()),1);for(int i=0;i<3;i++)g.DrawLine(&grid,249.0f,282.0f+i*43,232+w-18,282.0f+i*43);
        if(s->samples.size()>1){double maximum=5;for(size_t i=0;i<s->samples.size();++i)if(s->samples[i]*1.25>maximum)maximum=s->samples[i]*1.25;
            std::vector<PointF> points;for(size_t i=0;i<s->samples.size();++i)points.push_back(PointF(249+(w-36)*(float)i/59,389-100*(float)(s->samples[i]/maximum)));
            Pen line(Color(ServerTheme::Accent()),2.3f);line.SetLineJoin(LineJoinRound);g.DrawLines(&line,&points[0],(int)points.size());}
        Text(g,"CPU utilization / 1-second samples",249,394,w-35,17,10,ServerTheme::Muted());
        Rounded(g,232,432,w,bottom-432,ServerTheme::Panel(),ServerTheme::Border());Text(g,"Live event stream",249,439,w-35,22,13,ServerTheme::Text(),true);
    } else if(s->page==Appearance){
        Rounded(g,232,111,w,273,ServerTheme::Panel(),ServerTheme::Border());
        Text(g,"Workspace appearance",256,133,w-48,35,20,ServerTheme::Text(),true);
        Text(g,"Light and Dark apply directly to this server window, its diagrams and event list.",256,181,w-48,25,13,ServerTheme::Muted());
        Text(g,"Use the Light / Dark controls above to change the theme.",256,219,w-48,25,13,ServerTheme::Muted());
        Text(g,"Native runtime",256,304,w-48,24,13,ServerTheme::Text(),true);
        Text(g,"The interface runs inside the original executable. No external console is required.",256,339,w-48,25,13,ServerTheme::Muted());
    } else {
        Rounded(g,232,111,w,bottom-111,ServerTheme::Panel(),ServerTheme::Border());
        const char* heading=s->page==Topology?"Server architecture":s->page==Events?"Live event stream":s->page==Performance?"Engine counters":"Recent reports and crash dumps";
        Text(g,heading,249,126,w-35,24,14,ServerTheme::Text(),true);
    }
    char footer[640];sprintf_s(footer,"%s / Port %lu / PID %lu / %s / %s: %s",s->module,s->port,s->pid,ServerHealth::Name(health.status),health.phase,health.detail);
    Text(g,footer,234,(float)s->height-61,w-10,18,10,health.status==ServerHealth::Error?healthColor:ServerTheme::Muted());
}
inline bool DrawButton(HWND window,LPARAM value)
{
    DRAWITEMSTRUCT* item=reinterpret_cast<DRAWITEMSTRUCT*>(value);if(!item||item->CtlType!=ODT_BUTTON)return false;
    Runtime* s=Get(window);if(!s)return false;UINT id=item->CtlID;
    bool nav=id>=Overview&&id<=Appearance,theme=id==ServerTheme::Light||id==ServerTheme::Dark;
    bool accent=id>=ServerTheme::Blue&&id<=ServerTheme::Violet;
    if(!nav&&!theme&&!accent&&id!=Folder&&id!=RefreshReports&&id!=SaveLog&&id!=Options)return false;
    using namespace Gdiplus;Graphics g(item->hDC);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    bool active=nav?s->page==id:theme?((id==ServerTheme::Dark)==ServerTheme::Current().dark):accent?((int)(id-ServerTheme::Blue)==ServerTheme::Current().accent):false;
    COLORREF outside=nav?ServerTheme::Background():ServerTheme::Panel();SolidBrush brush(Color(outside));g.FillRectangle(&brush,0,0,item->rcItem.right,item->rcItem.bottom);
    COLORREF bg=nav?(active?ServerTheme::Panel():ServerTheme::Background()):(active?ServerTheme::Accent():ServerTheme::Panel());
    COLORREF text=nav?(active?ServerTheme::Accent():ServerTheme::Muted()):(active?RGB(255,255,255):ServerTheme::Text());
    Rounded(g,0.5f,0.5f,(float)item->rcItem.right-1,(float)item->rcItem.bottom-1,bg,nav?(active?ServerTheme::Border():bg):ServerTheme::Border(),9);
    char caption[128];GetWindowTextA(item->hwndItem,caption,sizeof(caption));
    if(nav){Glyph(g,id-Overview,12,11,text);Text(g,caption,39,10,(float)item->rcItem.right-43,24,12,text,active);if(active){Pen line(Color(ServerTheme::Accent()),2);g.DrawLine(&line,12.0f,(float)item->rcItem.bottom-2,(float)item->rcItem.right-12,(float)item->rcItem.bottom-2);}}
    else Text(g,caption,13,8,(float)item->rcItem.right-20,24,12,text,true);
    if(item->itemState&ODS_FOCUS){Pen pen(Color(ServerTheme::Accent()),1);g.DrawRectangle(&pen,3,3,item->rcItem.right-7,item->rcItem.bottom-7);}
    return true;
}
inline LRESULT CALLBACK ButtonProc(HWND button,UINT message,WPARAM wParam,LPARAM lParam)
{
    WNDPROC previous=reinterpret_cast<WNDPROC>(GetPropA(button,"ServerWorkspace.ButtonProc"));
    if(message==WM_PAINT){PAINTSTRUCT paint;HDC dc=BeginPaint(button,&paint);DRAWITEMSTRUCT item={0};item.CtlType=ODT_BUTTON;item.CtlID=GetDlgCtrlID(button);item.hwndItem=button;item.hDC=dc;GetClientRect(button,&item.rcItem);if(GetFocus()==button)item.itemState|=ODS_FOCUS;DrawButton(GetParent(button),reinterpret_cast<LPARAM>(&item));EndPaint(button,&paint);return 0;}
    if(message==WM_ERASEBKGND||message==WM_NCPAINT)return 1;
    if(message==WM_NCDESTROY)RemovePropA(button,"ServerWorkspace.ButtonProc");
    return previous?CallWindowProcA(previous,button,message,wParam,lParam):DefWindowProcA(button,message,wParam,lParam);
}
inline BOOL CALLBACK StyleButton(HWND button,LPARAM)
{
    char name[32];GetClassNameA(button,name,sizeof(name));if(strcmp(name,"Button")&&strcmp(name,"BUTTON"))return TRUE;
    WNDPROC previous=reinterpret_cast<WNDPROC>(SetWindowLongPtrA(button,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(ButtonProc)));
    SetPropA(button,"ServerWorkspace.ButtonProc",reinterpret_cast<HANDLE>(previous));return TRUE;
}
inline HMENU ViewMenu(HWND window)
{
    HMENU menu=reinterpret_cast<HMENU>(GetPropA(window,"ServerWorkspace.Menu"));if(!menu)menu=GetMenu(window);
    HMENU view=GetSubMenu(GetSubMenu(menu,0),2);return GetSubMenu(view,GetMenuItemCount(view)-1);
}
inline LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    Runtime* s=Get(window);if(!s)return DefWindowProcA(window,message,wParam,lParam);
    if(message==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(window,&ps);HDC buffer=CreateCompatibleDC(dc);HBITMAP bitmap=CreateCompatibleBitmap(dc,s->width>0?s->width:1,s->height>0?s->height:1);HGDIOBJ old=SelectObject(buffer,bitmap);Paint(window,buffer);BitBlt(dc,0,0,s->width,s->height,buffer,0,0,SRCCOPY);SelectObject(buffer,old);DeleteObject(bitmap);DeleteDC(buffer);EndPaint(window,&ps);return 0;}
    if(message==WM_ERASEBKGND)return 1;
    if(message==WM_SIZE||message==LayoutMessage){Layout(window);return 0;}
    if(message==WM_GETMINMAXINFO){MINMAXINFO* info=reinterpret_cast<MINMAXINFO*>(lParam);info->ptMinTrackSize.x=1050;info->ptMinTrackSize.y=740;return 0;}
    if(message==WM_DRAWITEM&&DrawButton(window,lParam))return TRUE;
    if(message==WM_TIMER&&wParam==Timer){Metrics(window);return 0;}
    if(message==WM_COMMAND){UINT id=LOWORD(wParam);
        if(id>=Overview&&id<=Appearance){s->page=id;if(id==Reports)ReadReports(window);Layout(window);RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);return 0;}
        if(id==Folder){char path[MAX_PATH];sprintf_s(path,"%s\\Report",s->directory);CreateDirectoryA(path,NULL);ShellExecuteA(window,"open",path,NULL,NULL,SW_SHOWNORMAL);return 0;}
        if(id==RefreshReports){ReadReports(window);return 0;}
        if(id==Options){RECT rect;GetWindowRect(GetDlgItem(window,Options),&rect);TrackPopupMenu(GetSubMenu(s->menu,0),TPM_LEFTALIGN|TPM_TOPALIGN,rect.left,rect.bottom,0,window,NULL);return 0;}
    }
    if(message==WM_NOTIFY){NMHDR* header=reinterpret_cast<NMHDR*>(lParam);if(header&&header->idFrom==ReportList&&header->code==NM_DBLCLK){
        int index=ListView_GetNextItem(s->reportList,-1,LVNI_SELECTED);if(index>=0&&(size_t)index<s->reports.size()){char path[MAX_PATH*2];sprintf_s(path,"%s\\Report\\%s",s->directory,s->reports[index].name);ShellExecuteA(window,"open",path,NULL,NULL,SW_SHOWNORMAL);}return 0;}}
    if(message==WM_NCDESTROY){WNDPROC previous=s->previous;KillTimer(window,Timer);RemovePropA(window,"ServerWorkspace.Runtime");RemovePropA(window,"ServerWorkspace.Menu");if(s->font)DeleteObject(s->font);if(s->icon)DestroyIcon(s->icon);if(s->menu)DestroyMenu(s->menu);delete s;return CallWindowProcA(previous,window,message,wParam,lParam);}
    return CallWindowProcA(s->previous,window,message,wParam,lParam);
}
inline void Attach(HWND window,HWND monitor,HWND main,HWND logs,DWORD port,HINSTANCE resources)
{
    struct GraphicsLifetime { ULONG_PTR token;GraphicsLifetime(){Gdiplus::GdiplusStartupInput input;Gdiplus::GdiplusStartup(&token,&input,NULL);}~GraphicsLifetime(){Gdiplus::GdiplusShutdown(token);} };
    static GraphicsLifetime graphics;
    Runtime* s=new Runtime;s->monitor=monitor;s->main=main;s->logs=logs;s->port=port;
    GetClassNameA(window,s->module,sizeof(s->module));GetModuleFileNameA(NULL,s->directory,MAX_PATH);char* slash=strrchr(s->directory,'\\');if(slash)*slash=0;
    s->font=CreateFontA(15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    s->menu=GetMenu(window);SetPropA(window,"ServerWorkspace.Menu",s->menu);SetMenu(window,NULL);
    SetPropA(window,"ServerWorkspace.Runtime",s);s->previous=reinterpret_cast<WNDPROC>(SetWindowLongPtrA(window,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(WindowProc)));
    SetWindowLongPtrA(window,GWL_STYLE,GetWindowLongPtrA(window,GWL_STYLE)|WS_CLIPCHILDREN);
    const char* labels[]={"Overview","Connections","Event stream","Performance","Reports & dumps","Appearance"};
    for(int i=0;i<6;i++)CreateWindowExA(0,"BUTTON",labels[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,0,1,1,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(Overview+i)),GetModuleHandleA(NULL),NULL);
    const char* actions[]={"Open report folder","Refresh","Save visible events"};const int ids[]={Folder,RefreshReports,SaveLog};
    for(int i=0;i<3;i++)CreateWindowExA(0,"BUTTON",actions[i],WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,1,1,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ids[i])),GetModuleHandleA(NULL),NULL);
    CreateWindowExA(0,"BUTTON","Tools",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,0,1,1,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(Options)),GetModuleHandleA(NULL),NULL);
    const char* accents[]={"Blue accent","Teal accent","Violet accent"};for(int i=0;i<3;i++)CreateWindowExA(0,"BUTTON",accents[i],WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,1,1,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ServerTheme::Blue+i)),GetModuleHandleA(NULL),NULL);
    s->reportList=CreateWindowExA(0,"SysListView32","",WS_CHILD|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,0,0,1,1,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ReportList)),GetModuleHandleA(NULL),NULL);
    ListView_SetExtendedListViewStyle(s->reportList,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
    const char* names[]={"FILE","SIZE","MODIFIED"};int widths[]={580,110,200};for(int i=0;i<3;i++){LVCOLUMNA col={0};col.mask=LVCF_TEXT|LVCF_WIDTH;col.pszText=const_cast<char*>(names[i]);col.cx=widths[i];ListView_InsertColumn(s->reportList,i,&col);}
    HWND children[]={monitor,main,logs,s->reportList};for(int i=0;i<4;i++){SetWindowLongPtrA(children[i],GWL_EXSTYLE,GetWindowLongPtrA(children[i],GWL_EXSTYLE)&~(WS_EX_CLIENTEDGE|WS_EX_STATICEDGE));SetWindowPos(children[i],NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}
    SendMessageA(logs,WM_SETFONT,reinterpret_cast<WPARAM>(s->font),TRUE);SendMessageA(s->reportList,WM_SETFONT,reinterpret_cast<WPARAM>(s->font),TRUE);
    s->icon=static_cast<HICON>(LoadImageA(resources,MAKEINTRESOURCEA(114),IMAGE_ICON,32,32,LR_DEFAULTCOLOR));if(s->icon){SendMessageA(window,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(s->icon));SendMessageA(window,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(s->icon));}
    EnumChildWindows(window,StyleButton,0);ServerTheme::Apply(window);Metrics(window);SetTimer(window,Timer,1000,NULL);Layout(window);
}
inline void SetMain(HWND window,HWND main){Runtime* s=Get(window);if(s){ShowWindow(s->main,SW_HIDE);s->main=main;Layout(window);}}
inline void SetStatus(HWND window,DWORD bodies,DWORD cords,int state){Runtime* s=Get(window);if(s){s->bodyCount=bodies;s->cordCount=cords;s->bodyState=state;}}
inline HMENU Menu(HWND window){HMENU menu=reinterpret_cast<HMENU>(GetPropA(window,"ServerWorkspace.Menu"));return menu?menu:GetMenu(window);}
}

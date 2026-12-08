#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include <vector>

#include "BSLib/thread/SynchObject.h"
#include "ServerFramework/UI/ServerChildWindowBase.h"
#include "ServerFramework/UI/Win32Control.h"
#include "SR_GameServer/Object/GObj.h"                    // GOBJ_PLACE
#include "BSLib/SingletonT.h"

struct sDisplayEffect;

// DisplayWindow.cpp: CDisplayWindow, the game server's view of the server window
// ("GameServerDisplay"): a map of the regions of game world 1 that this server runs, drawn by a
// list of drawers (terrain, characters, items, the status line, the AI) into a memory bitmap
// while the server window is in the foreground; the rising texts of the game objects
// (sDisplayEffect, DisplayEffect.h); a command line under the map. CGame::Update calls
// DisplayWindowGame_Update while the ini value DisplayWindowUpdate is 1.

// Two bases (the window and CSingletonT): the member pointers are 8 bytes (function, this
// adjustment), as in the binary.
class __multiple_inheritance CDisplayWindow;

// A drawer of the display window (operator new, 0x50 bytes). The ini values
// DrawOption_<name> (1: on) and DrawOption_<name>_DetailLevel set bEnable / byLevel.
struct DISPLAY_DRAWER
{
    typedef void (CDisplayWindow::*PFN_DRAW)(DISPLAY_DRAWER* pDrawer);

    char        szName[64];         // +00
    BYTE        bEnable;            // +40
    BYTE        byLevel;            // +41 the detail level (0 .. byLevelCount - 1)
    BYTE        byLevelCount;       // +42
    BYTE        ab43[5];            // +43
    PFN_DRAW    pfnDraw;            // +48 function, +4C this adjustment (0)
};

C_ASSERT(sizeof(DISPLAY_DRAWER::PFN_DRAW) == 8);

C_ASSERT(FIELD_OFFSET(DISPLAY_DRAWER, pfnDraw) == 0x48);

C_ASSERT(sizeof(DISPLAY_DRAWER) == 0x50);

// A command of the command line (the value of the map +19C; nothing in the server adds one).
struct DISPLAY_COMMAND
{
    typedef void (CDisplayWindow::*PFN_COMMAND)(std::vector<std::string>* pArgs);

    DWORD       dw00;               // +00
    DWORD       dw04;               // +04
    PFN_COMMAND pfnCommand;         // +08 called with the words after the command (+0C adjustment)
};

C_ASSERT(sizeof(DISPLAY_COMMAND) == 0x10);

// CDisplayWindow (vftable 0xAFA5A4, 4 slots, 0x9D8 bytes; made by CGameServer::vf02).
class CDisplayWindow : public ServerFramework::CServerChildWindowBase,
                       public CSingletonT<CDisplayWindow>
{
public:
    typedef std::map<std::string, DISPLAY_COMMAND> CommandMap;
    typedef std::map<std::string, DISPLAY_DRAWER*> DrawerMap;

    // CDisplayWindow::ctor (0x5641A0, in esi): the five drawers (Terrain, Character, Item,
    // MainStatus, DrawAI) and their ini values, DrawInterval and the CharDrawOption_* values.
    CDisplayWindow();
    // sub_565110 (deleting CDisplayWindow::vf00 0x564D30): the members; the drawers are not
    // deleted (Destroy does it).
    virtual ~CDisplayWindow();                                                  // 0
    // CDisplayWindow::vf02 (0x565410): the DCs and the bitmap, the drawers deleted, the lists
    // and maps emptied (the effects do not go back to their pool). Returns false.
    virtual bool Destroy();                                                     // 2

    // sub_565220 (in eax; hInstance in ebx, parent pushed): the child window
    // "GameServerDisplayWindow" (100 x 100), its handlers, the memory DCs and the screen-sized
    // bitmap, the command line with a 9 point "arial". FALSE when the window fails.
    BYTE Create(HINSTANCE hInstance, HWND hParent);

    // sub_565C10 (__stdcall; DisplayWindowGame_Update): while the server window is in the
    // foreground and DrawInterval ms passed since the last frame: the commands of the command
    // list, the map cleared, every drawer that is on, the rising texts, the window redrawn.
    void DrawFrame();

    // sub_568090 (window in edx, place in ecx; __cdecl; DisplayWindowGame_AddEffect): a rising
    // text at the place (259 characters at most, asserted beyond).
    void AddEffect(GOBJ_PLACE* pPlace, const char* pszFormat, va_list args);

protected:
    // The message handlers.
    LRESULT OnPaint(WPARAM wParam, LPARAM lParam);              // sub_565670
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);               // sub_565780
    LRESULT OnMouseWheel(WPARAM wParam, LPARAM lParam);         // sub_5657E0
    LRESULT OnLButtonDown(WPARAM wParam, LPARAM lParam);        // sub_565A00
    LRESULT OnLButtonUp(WPARAM wParam, LPARAM lParam);          // ReleaseCapture_wrap 0x565B70
    LRESULT OnMouseMove(WPARAM wParam, LPARAM lParam);          // sub_565B80
    LRESULT OnRButtonDown(WPARAM wParam, LPARAM lParam);        // sub_5660C0
    // ReturnConst_1_5 (WM_ERASEBKGND) and ReturnConst_0_5 (WM_KEYDOWN, WM_RBUTTONUP).
    LRESULT OnReturn1(WPARAM wParam, LPARAM lParam)
    {
        return 1;
    }
    LRESULT OnReturn0(WPARAM wParam, LPARAM lParam)
    {
        return 0;
    }

    // sub_565DE0 (__stdcall): the zoom of the zoom step, the rectangle of the regions (once),
    // the pixels per region (200 at zoom 1) and per world unit.
    void UpdateScale();
    // sub_566050 (window in eax, point in esi): the world position (relative to the scroll
    // origin) on the map, y upwards; returns y.
    int WorldToScreen(POINT* pPoint, float fX, float fZ);
    // sub_5666A0 (in ecx, index in edi): the drawer of the index in the drawer list, NULL past
    // its end.
    DISPLAY_DRAWER* GetDrawer(int nIndex);
    // sub_5666F0 (__thiscall): every command of the command list of 64 characters at most is
    // run, then the list is emptied.
    void ExecuteCommands();
    // sub_566830 (text in ecx, window pushed): the first token is the command, the words after
    // it (split at blanks) its arguments; an unknown one is logged.
    void ExecuteCommand(char* pszText);

    // The drawers (called with their DISPLAY_DRAWER).
    void DrawMainStatus(DISPLAY_DRAWER* pDrawer);               // sub_566AA0 "MainStatus"
    void DrawTerrain(DISPLAY_DRAWER* pDrawer);                  // sub_566B10 "Terrain"
    void DrawCharacters(DISPLAY_DRAWER* pDrawer);               // sub_567190 "Character"
    void DrawAI(DISPLAY_DRAWER* pDrawer);                       // sub_567A20 "DrawAI"
    // nullsub_4 (0x9BF500, a shared empty function with one argument): "Item".
    void DrawItem(DISPLAY_DRAWER* pDrawer)
    {
    }

    // sub_568190 (time in eax, window pushed): the rising texts: one second of rise (3 s) and
    // they go back to their pool, else drawn 30 pixels per second of rise above their place.
    void DrawEffects(DWORD dwElapsed);

    // Calls a drawer.
    void CallDrawer(DISPLAY_DRAWER* pDrawer)
    {
        (this->*pDrawer->pfnDraw)(pDrawer);
    }

public:
    HDC                             m_hMemDC;           // +08C the frame
    HBITMAP                         m_hBitmap;          // +090
    HDC                             m_hDC94;            // +094 created, never used
    int                             m_nWidth;           // +098 the map (the client area
    int                             m_nHeight;          // +09C without the command line)
    CCriticalSectionBS              m_cs;               // +0A0
    DWORD                           m_dwDrawInterval;   // +0DC ini DrawInterval, 100 ms
    DWORD                           m_dwLastUpdate;     // +0E0 the tick of the last Update
    DWORD                           m_dwUpdateElapsed;  // +0E4 the ticks between the last two
    DWORD                           m_dwLastDraw;       // +0E8 the tick of the last frame
    int                             m_nMouseX;          // +0EC
    int                             m_nMouseY;          // +0F0
    ServerFramework::CWin32Control_EditBox m_CommandLine; // +0F4
    int                             m_nZoomStep;        // +164 -10 .. 30
    float                           m_fZoom;            // +168 1 + step, or 1 / (1 - step)
    RECT                            m_rcWorld;          // +16C the regions of world 1
    BYTE                            m_bWorldRectBuilt;  // +17C
    BYTE                            m_ab17D[3];         // +17D
    float                           m_fRegionPixels;    // +180 200 * zoom
    float                           m_fScale;           // +184 pixels per world unit
    float                           m_fScrollX;         // +188
    float                           m_fScrollY;         // +18C
    std::list<std::string>          m_listCommand;      // +190 nothing in the server adds one
    CommandMap                      m_mapCommand;       // +19C
    std::list<sDisplayEffect*>      m_listEffect;       // +1A8
    std::list<DISPLAY_DRAWER*>      m_listDrawer;       // +1B4 the menu order
    DrawerMap                       m_mapDrawer;        // +1C0
    // +1CC CharDrawOption_*: Player, Monster, NPC, COS, DrawCharName, DrawGID, DrawNavigation,
    // DrawState (menu IDs 10000 .. 10007).
    BYTE                            m_abCharDrawOption[8];
    BYTE                            m_ab1D4[3];         // +1D4 0
    char                            m_szText[1024];     // +1D7 the lines of the characters
    char                            m_szText2[1024];    // +5D7
};

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_hMemDC) == 0x8C);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_cs) == 0xA0);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_dwDrawInterval) == 0xDC);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_CommandLine) == 0xF4);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_nZoomStep) == 0x164);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_rcWorld) == 0x16C);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_fScrollX) == 0x188);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_listCommand) == 0x190);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_mapCommand) == 0x19C);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_listEffect) == 0x1A8);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_listDrawer) == 0x1B4);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_mapDrawer) == 0x1C0);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_abCharDrawOption) == 0x1CC);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_szText) == 0x1D7);

C_ASSERT(FIELD_OFFSET(CDisplayWindow, m_szText2) == 0x5D7);

C_ASSERT(sizeof(CDisplayWindow) == 0x9D8);

// DisplayEffect.cpp: sDisplayEffect, a text that rises from a place of the game world on the
// display window (CDisplayWindow, DisplayWindow.h) until it is one second of rise old.

// sDisplayEffect (vftable 0xAFA59C, 1 slot, 0x40 bytes), pooled in s_Pool.
struct sDisplayEffect
{
    // sub_569D20 (the constructor of the pool's blocks): the place without w0A, the text empty;
    // m_bInUse and m_fRise are not set.
    sDisplayEffect()
    {
        m_Place.dw00 = 0;
        m_Place.dw04 = 0;
        m_Place.wRegionID = 0;
        m_Place.x = 0.0f;
        m_Place.y = 0.0f;
        m_Place.z = 0.0f;
    }

    // sDisplayEffect::vf00 (0x564170): back to the pool; logged and asserted when it is there
    // already.
    virtual void Release();                                                 // 0

    // Nothing is reset when an effect goes back to the pool.
    void ResetForPool()
    {
    }

    BYTE            m_bInUse;       // +04
    BYTE            m_ab05[3];      // +05
    std::string     m_strText;      // +08
    GOBJ_PLACE      m_Place;        // +24
    float           m_fRise;        // +3C 0 .. 1, a rise of 30 pixels per 1.0 (3 s)

    // 0xCE2208 "sDisplayEffect" (dynamic initializer 0x568640, atexit 0x568700).
    static CChunkAllocatorST<sDisplayEffect> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sDisplayEffect, m_strText) == 0x08);

C_ASSERT(FIELD_OFFSET(sDisplayEffect, m_Place) == 0x24);

C_ASSERT(FIELD_OFFSET(sDisplayEffect, m_fRise) == 0x3C);

C_ASSERT(sizeof(sDisplayEffect) == 0x40);

C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<sDisplayEffect>, m_strName) == 0x40);

// sub_564140: an effect of the pool, marked in use.
sDisplayEffect* DisplayEffect_New();

// sub_564150 (the pointer in esi): an effect in use goes back to the pool; *ppEffect = NULL.
void DisplayEffect_Delete(sDisplayEffect** ppEffect);

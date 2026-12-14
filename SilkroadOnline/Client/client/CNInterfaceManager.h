#pragma once

#include <windows.h>          // RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList / LVector

class CGWnd;
class CNIFWnd;
struct SNInterfaceRecord;
struct SNInterfaceFileRecord;

// CNInterfaceManager (sriflib; no vftable, no RTTI, no source string - the name is ours, after
// CNInterfaceResource / CNIRMManager): the registry of the windows built from sriflib interface layout
// files, with the interface-editor state. One function-local static instance at 0x115E9C8, reached
// through GetInstance (0x489B10; ctor 0x489910, atexit dtor 0x489A10). sizeof 0x44.
//
// Every window CreateInterfaceWindow builds gets a SNInterfaceRecord in m_listRecords; the records are
// found by (control id, parent control id). In editor mode (m_bEditMode, CNInterfaceResource::
// Initialize) the new windows get the eight resize handles and the editor selection (m_listSelected)
// can be moved under another window (ReparentSelectionInto). m_listTopmost holds the root windows a
// layout load asked to keep on top: every CNIFWnd / CIFWnd z-order or visibility change re-requests
// their tail position (RefreshContainedWindows).
//
// Not ported (dead in the original: zero references, or reached only from such code): SelectWindow
// 0x48C0C0, the window-pointer RemoveWindowRecursive 0x48B760 + CollectChildWindows 0x48C4C0,
// FindWindowRecord 0x48BCF0 + GetSelectedWindowRecord 0x48CD70, and the index-dead editor helpers
// 0x48BA40..0x48CED0.
class CNInterfaceManager
{
public:
    // Window types of a layout entry (SNInterfaceFileRecord::nType); the class each one creates.
    enum EWndType
    {
        WND_MAINFRAME      = 0,    // CNIFMainFrame (or the entry's registered class)
        WND_FRAME          = 1,    // CNIFFrame (or the entry's class)
        WND_NORMALTILE     = 2,    // CNIFNormalTile
        WND_STRETCH        = 3,    // CNIFStretch
        WND_BUTTON         = 4,    // CNIFButton (or the entry's class)
        WND_STATIC         = 5,    // CNIFStatic
        WND_EDIT           = 6,    // CNIFEdit
        WND_TEXTBOX        = 7,    // CNIFTextBox
        WND_SLOT           = 8,    // CNIFSlot (or the entry's class)
        WND_LATTICE        = 9,    // CNIFLattice
        WND_GAUGE          = 10,   // CNIFGauge
        WND_CHECKBOX       = 11,   // CNIFCheckBox
        WND_COMBOBOX       = 12,   // CNIFComboBox
        WND_VERTICALSCROLL = 13,   // CNIFVirticalScroll (sic)
        WND_PAGEMANAGER    = 14,   // CNIFPageManager
        WND_BARWND         = 15,   // CNIFBarWnd (or the entry's class)
        WND_TABBUTTON      = 16,   // CNIFTabButton
        WND_BOTHSIDESGAUGE = 17,   // CNIFBothSidesGauge
        WND_WND            = 18,   // CNIFWnd (or the entry's class)
        WND_SLIDECTRL      = 19,   // CNIFSlideCtrl
        WND_SPINBUTTONCTRL = 20    // CNIFSpinButtonCtrl
    };

    // 0x489910
    CNInterfaceManager();
    // 0x489A10 (atexit): destroy every record and its window, then the members.
    ~CNInterfaceManager();

    // 0x489B10: the function-local static instance (constructed on the first call).
    static CNInterfaceManager* GetInstance();

    // 0x489B80: create the window of one layout entry under pParent: allocate a free control id
    // (nControlId when non-zero), create the window of type nType (the entry's registered class
    // pszClassName first for the frame / button / slot / bar / plain window types), apply the entry's
    // textures, text style, colours and text (pFile may be NULL: defaults only), add the editor
    // handles in editor mode, and register the new record. rc is {x, y, cx, cy}. `ret 20h`, this in
    // ECX, pParent in EDX.
    SNInterfaceRecord* CreateInterfaceWindow(CGWnd* pParent, int nType, int nControlId,
                                             const char* pszClassName, const SNInterfaceFileRecord* pFile,
                                             RECT rc);

    // 0x48B3F0: remove the window (nControlId, nParentId) of the layout rooted at pRoot: its child
    // windows first (recursively), then the window itself (deferred delete) and its record.
    void RemoveWindowRecursive(int nControlId, int nParentId, CNIFWnd* pRoot);
    // 0x48B970 (this in ESI): delete every record and its window; empty the selection.
    void ClearAllRecords();
    // 0x48BC70 (this in EBX): the window nControlId under the parent nParentId (the current window
    // first, by id only); NULL when none.
    CNIFWnd* FindWindowByIdAndParent(int nControlId, int nParentId);
    // 0x48BE70 (this in EBX): the record of window nControlId under the parent nParentId; NULL when none.
    SNInterfaceRecord* FindRecordByIdAndParent(int nControlId, int nParentId);
    // 0x48C640 (out vector in EDI, record list on the stack): replace *pOut with the control ids of the
    // recorded windows whose parent is nParentId and whose grandparent is nGrandParentId.
    void CollectChildWindowIds(LVector<DWORD>::Type* pOut, int nParentId, int nGrandParentId);
    // 0x48C930 (this in EAX): hide the handles of every selected window and empty the selection.
    void ClearSelection();
    // 0x48CB00 (this in EAX): move pWnd (or, when NULL, the whole selection) under the window
    // (nParentId, nGrandParentId). nParentId == m_nCurrentId targets the current window instead. pWnd
    // is only moved within its own layout (same root) and never onto a window that already has a
    // child with its id. 1 on success, 0 when no target matched or the id is taken.
    int  ReparentSelectionInto(int nParentId, int nGrandParentId, CNIFWnd* pWnd);
    // 0x48CF10: re-request the topmost position of every m_listTopmost window.
    void RefreshContainedWindows();
    // 0x48CF60 (this in EAX, window in EDI): drop the first m_listTopmost entry equal to pWnd.
    void RemoveTopmostWindow(CNIFWnd* pWnd);

public:
    LList<SNInterfaceRecord*>::Type m_listRecords;   // +0x00 every created window's record (owned)
    LVector<DWORD>::Type            m_vec0C;         // +0x0C (only the editor code, dead, uses it)
    LList<CNIFWnd*>::Type           m_listSelected;  // +0x1C editor selection
    LList<CNIFWnd*>::Type           m_listTopmost;   // +0x28 layout roots kept on top
    int                             m_nIdCounter;    // +0x34 last allocated control id
    CNIFWnd*                        m_pCurrentWnd;   // +0x38 editor current window (ctor NULL)
    int                             m_nCurrentId;    // +0x3C its control id (ctor 0)
    BYTE                            m_bEditMode;     // +0x40 editor mode (ctor 1; Initialize)
    BYTE                            m_pad41[3];      // +0x41

private:
    CNInterfaceManager(const CNInterfaceManager&);            // not defined
    CNInterfaceManager& operator=(const CNInterfaceManager&); // not defined
};

C_ASSERT(sizeof(CNInterfaceManager) == (sizeof(void*) == 8 ? 96 : 0x44));
C_ASSERT(offsetof(CNInterfaceManager, m_vec0C) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CNInterfaceManager, m_listSelected) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(CNInterfaceManager, m_listTopmost) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CNInterfaceManager, m_nIdCounter) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(offsetof(CNInterfaceManager, m_pCurrentWnd) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(offsetof(CNInterfaceManager, m_bEditMode) == (sizeof(void*) == 8 ? 92 : 0x40));

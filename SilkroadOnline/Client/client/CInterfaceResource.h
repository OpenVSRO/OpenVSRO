#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap / LString
#include "IRMManager.h"      // CIRMGroup

class CIFWnd;
class CGWnd;

// CInterfaceResource (InterfaceResource.cpp; no vftable, so no RTTI): the layout record a CIFWnd embeds
// at +0x1BC. It maps control ids to the child interface windows created from a layout
// (m_interfacemap, the name in the original's asserts), and carries the layout's resource group (the
// parsed .ift file from the interface resource manager), the layout name and the base id the layout's
// control ids are offset by. sizeof 0x30: the map (12-byte control block), the group pointer, a pooled
// narrow string (0x1C) and a DWORD fill +0x00..+0x2F, where CIFWnd's next field starts.
class CInterfaceResource
{
public:
    // 0x8B5BA0: empty map (the head node allocation is the inlined map constructor), no group, id
    // base 0, empty name.
    CInterfaceResource();
    // 0x8B5AE0: the map is cleared and its head freed, the name string freed (the inlined member
    // destructors).
    ~CInterfaceResource();

    // 0x8B50A0: look the resource file pszFile up in the interface resource manager (parsed and
    // cached on first use) and remember it and its name. Every CIF* window that builds itself from a
    // layout calls this first, then CreateControlsFromLayout.
    void SetResourceNameAndHash(const char* pszFile);

    // 0x8B51F0: the child window registered under nId (plus the id base when bAddIdBase); NULL when
    // there is none.
    CIFWnd* FindValueByKey(int nId, bool bAddIdBase);

    // 0x8B5250 (this in ECX, the id and window on the stack): put pNew in place of the window
    // registered under nId (asserted to exist and to differ from pNew); the old window is destroyed.
    CIFWnd* ReplaceInterface(int nId, CIFWnd* pNew);

    // 0x8B5580 (`ret 20h`: the section name by value, then the parent): create one child window under
    // pParent for every control of the section strSection of the resource group, register each under
    // its control id + the parent's create parameter (the id base), and set it up from the control's
    // description: client margins, font, alignment, style, font colour, text, hidden / animation
    // styles, texture (frame tiles, stretch pieces or the primary texture, sizing the window from the
    // texture when it has no size), help target / tooltip, texture coordinates. Returns 1.
    char CreateControlsFromLayout(LString strSection, CGWnd* pParent);

    // 0x8B59F0 (`ret 1Ch`): for every control of the section strSection that has a window, unregister
    // it and schedule the window for deletion. Returns 1.
    char DestroyControlsFromLayout(LString strSection);

public:
    LMap<int, CIFWnd*>::Type m_interfacemap;   // +0x00 control id -> child interface window
    CIRMGroup*               m_pGroup;         // +0x0C the layout's resource group (SetResourceNameAndHash)
    LString                  m_strName;        // +0x10 layout file name
    int                      m_nIdBase;        // +0x2C added to the layout's control ids (the parent's
                                               //       create parameter, CreateControlsFromLayout)

private:
    CInterfaceResource(const CInterfaceResource&);            // not defined
    CInterfaceResource& operator=(const CInterfaceResource&); // not defined
};

C_ASSERT(sizeof(CInterfaceResource) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(offsetof(CInterfaceResource, m_pGroup) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CInterfaceResource, m_strName) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CInterfaceResource, m_nIdBase) == (sizeof(void*) == 8 ? 56 : 0x2C));

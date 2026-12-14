#pragma once

// IRMManager.h: CIRMManager, the interface resource manager of the old (CIF*) client interface
// (obj 0x827C50..0x82CCA0; file name from the class, no path string). The new interface (sriflib)
// has the same manager as CNIRMManager (sriflib/sriflib/NIRMManager.h).

#include <windows.h>

#include "BSLib/PoolStl.h"          // the client's containers use the pooled allocator
#include "client/IRMResource.h"

// The entries of one resource name.
typedef LList<SIRMResource*>::Type CIRMResourceList;
// A group: resource name -> its entries.
typedef LHashMap<LString, CIRMResourceList*>::Type CIRMGroup;

// CIRMManager (vftable 0xDD268C, 1 slot), size 0x2C. One global instance (g_IRMManager 0xEEDE08,
// dynamic initializer 0xD75BC0, atexit 0xD7CB70); the controls look their resource up through it
// (0x8B50A0 -> 0x82C1D0, a later batch).
class CIRMManager
{
public:
    // 0x82BE30
    CIRMManager();
    // 0x82C140 (scalar deleting dtor 0x82CC80): Clear, then the member dtor.
    virtual ~CIRMManager();                                                     // 0

    // 0x82BE60: deletes every entry (and its animation), every list and every group, then
    // empties the group map. Returns 1.
    BOOL Clear();

    // 0x82C1D0: return the cached group for a resource file, or parse the .ift document and build it.
    // One section -> one CIRMResourceList (keyed by section name); each control in the section -> one
    // SIRMResource. The group is cached under the exact path string. Sole caller 0x8B50A0
    // (CGWnd::SetResourceNameAndHash).
    CIRMGroup* LoadOrFindInterfaceFile(const char* pszFile);

public:
    // +04: resource file -> group (list node 0x28 = pair<const string, CIRMGroup*>).
    LHashMap<LString, CIRMGroup*>::Type m_hashGroup;
};

C_ASSERT(sizeof(CIRMManager) == (sizeof(void*) == 8 ? 72 : 0x2C));

// 0xEEDE08
extern CIRMManager g_IRMManager;

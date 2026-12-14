#pragma once

#include <windows.h>
#include <stddef.h>              // offsetof
#include "BSLib/PoolStl.h"       // LMap, LList, LString
#include "client/CIFTSection.h"  // CIFTSection: the map's value type, owned by the document

class IFileManager;              // GFXFileManager interface (ported); used only through its vtable

// CIFTDocument (RTTI .?AVCIFTDocument@@, vftable 0xDFA024, 7 slots). sizeof 0x10, NO base.
//
// An interface-text (.ift) document: a name-keyed, name-ordered table of CIFTSection objects. The
// document OWNS every section in the map and deletes it through the section's virtual deleting dtor
// (RemoveSection / ClearSections / the document destructor). A STACK local in CIRMManager's loader
// (0x82C1D0): `doc.LoadFromFile(GetFileManager(), path)`. Obj in CIFTDocument.cpp (ctor 0xB39D30,
// dtor body 0xB39CA0, scalar deleting dtor 0xB39D70). The seven map-internal template bodies and the
// section serialisers are the inlined std::map operations / CIFTSection methods, not members here.
class CIFTDocument
{
public:
    // 0xB39D30: install the vftable; the map constructs itself empty (sentinel head, size 0).
    CIFTDocument();

    // body 0xB39CA0 (scalar deleting dtor 0xB39D70, slot 0): ClearSections(), then the map tears
    // itself down (erase all nodes, free the sentinel head).
    virtual ~CIFTDocument();

    // slot 1 (0xB399B0): if a section of this name exists, RemoveSection it first; then create a new
    // CIFTSection, set its name, store it in the map, and return it.
    virtual CIFTSection* CreateSection(const char* pszName);
    // slot 2 (0xB39500): map lookup by key; NULL when absent.
    virtual CIFTSection* FindSection(const LString& strName);
    // slot 3 (0xB39AC0): re-key a section under a new name. (void; the original leaves eax garbage.)
    virtual void         RenameSection(const char* pszOldName, const char* pszNewName);
    // slot 4 (0xB393E0): delete the named section and erase its map entry; no-op when absent.
    virtual void         RemoveSection(const char* pszName);
    // slot 5 (0xB390F0): delete every section and clear the map (the sentinel head is kept).
    virtual void         ClearSections();
    // slot 6 (0xB39790): fill pOut with the section names in key order (clears pOut first).
    virtual void         GetSectionNames(LList<LString>::Type* pOut);

    // 0xB392D0 (non-virtual): C-string twin of FindSection; NULL on a NULL name or a miss. Called by
    // CreateSection and by CIRMManager's loader.
    CIFTSection* FindSectionByName(const char* pszName);

    // 0xB39180 (non-virtual): serialise the whole document to a file (via the file manager when non-NULL,
    // else the Win32 file API). Writes the "Interface Text" header then each section in key order.
    // Returns 1, or 0 when the file cannot be opened. No callers in the retail exe (tooling path).
    char SaveToFile(IFileManager* pFileManager, const char* pszFileName);

    // 0xB37E80 (non-virtual; index-missed): clear the document, then parse the .ift text file into
    // sections. Returns 1, or 0 when the file cannot be opened. Called by CIRMManager (0x82C1D0).
    char LoadFromFile(IFileManager* pFileManager, const char* pszFileName);

public:
    LMap<LString, CIFTSection*>::Type m_mapSections;   // +0x04  name -> owned section
};

C_ASSERT(sizeof(LMap<LString, CIFTSection*>::Type) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CIFTDocument, m_mapSections) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CIFTDocument) == (sizeof(void*) == 8 ? 24 : 0x10));

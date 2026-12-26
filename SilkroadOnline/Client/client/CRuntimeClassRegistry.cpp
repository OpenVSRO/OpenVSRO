#include "CRuntimeClassRegistry.h"
#include "BSLib/BSDebug.h"        // BSAssertDialog
#include <intrin.h>               // __debugbreak

// The registry has to exist before the first record registers. The records' initialisers run in the
// user segment, so the registry is built in the library segment, which the CRT runs first (in the
// original its initialiser 0xD78DE0 sits after every record's, so it is not in the user segment either).
#pragma warning(disable: 4073)    // initializers put in library initialization area
#pragma init_seg(lib)

CRuntimeClassRegistry g_RuntimeClassRegistry;   // 0x0110F890

namespace
{
    const char kCRuntimeClassRegistrySourceFile[] = ".\\rtti.cpp";
}

// 0xB9C8F0
int CRuntimeClassRegistry::RegisterTypeId(SGWndRuntimeClass* pClass, int nTypeId, bool bCheckDuplicate)
{
    // The original first resets 0x00ED7D50 to -1: the one-entry cache of the type-id lookup
    // FindObjectByIdCached (0xB9B6F0), which is dead in this client, so the cache is not kept here.
    if ( nTypeId < 0 && !BSAssertDialog(79, kCRuntimeClassRegistrySourceFile, "tr.m_lnType >= 0") )
        __debugbreak();
    if ( nTypeId == 0 )
        return -1;

    if ( bCheckDuplicate )
    {
        LHashMap<int, STypeEntry>::Type::iterator it = m_typeIds.find(nTypeId);
        if ( it != m_typeIds.end()
             && !BSAssertDialog(88, kCRuntimeClassRegistrySourceFile, "(%s) (%s) 2", it->second.pClass->pszName, pClass->pszName) )
            __debugbreak();
    }

    STypeEntry& entry = m_typeIds[nTypeId];
    entry.pClass  = pClass;
    entry.nTypeId = nTypeId;
    return nTypeId;
}

// 0xB9B6A0
SGWndRuntimeClass* CRuntimeClassRegistry::FindClass(const LString& strName)
{
    LHashMap<LString, SGWndRuntimeClass*>::Type::iterator it = m_classNames.find(strName);
    if ( it == m_classNames.end() )
        return NULL;
    return it->second;
}

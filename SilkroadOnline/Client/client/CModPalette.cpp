#include "CModPalette.h"

#include "EngineCommon/MemPool.h"                 // CMemPool
#include "GFXFileManager/JArchiveFm.h"            // CJArchiveFm

// The descriptors are pooled: global CMemPool<"S00037", CModDataSet, 1000, 1> at 0x1113F38. New() =
// Alloc + CModDataSet ctor; Delete(p) = CheckFree + dtor + push on the free list.
CMemPool<0x5330303033370000ui64, CModDataSet, 1000, 1> g_modDataSetPool;   // 0x1113F38 (static initialiser 0xD79BD0)

// 0xC0AD50
CModPalette::CModPalette()
    : m_pContext(0)   // the original leaves it uninitialised; the caller sets it before use
{
    // m_named and m_geometrySets default-construct empty.
}

// 0xC0A2D0 (slot 0)
CModPalette::~CModPalette()
{
    Clear();
    // m_named (tree nodes) and m_geometrySets (array) then tear themselves down.
}

// 0xC08780 (thunk 0xC08F80)
void CModPalette::Clear()
{
    for ( NamedMap::iterator it = m_named.begin(); it != m_named.end(); ++it )
        g_modDataSetPool.Delete(it->second);
    m_named.clear();

    for ( GeometryVec::iterator it = m_geometrySets.begin(); it != m_geometrySets.end(); ++it )
        g_modDataSetPool.Delete(*it);
    m_geometrySets.clear();
}

// 0xC08710
void CModPalette::RemoveDataSet(const LString& name)
{
    NamedMap::iterator it = m_named.find(name);
    if ( it != m_named.end() )
    {
        g_modDataSetPool.Delete(it->second);
        m_named.erase(it);
    }
}

// 0xC06B30
BOOL CModPalette::WriteToArchive(CJArchiveFm* ar)
{
    ar->WriteValue((int)m_named.size());
    for ( NamedMap::iterator it = m_named.begin(); it != m_named.end(); ++it )
        it->second->WriteToArchive(ar);

    ar->WriteValue((int)m_geometrySets.size());
    for ( GeometryVec::iterator it = m_geometrySets.begin(); it != m_geometrySets.end(); ++it )
        (*it)->WriteToArchive(ar);

    return TRUE;
}

// 0xC0B060
CModDataSet* CModPalette::GetOrCreateSet(const LString& name, DWORD dwPendingFlag)
{
    NamedMap::iterator it = m_named.find(name);
    if ( it != m_named.end() )
        return it->second;

    CModDataSet* pSet = g_modDataSetPool.New();
    pSet->SetContext(m_pContext, dwPendingFlag);
    pSet->m_flags = ( name.compare(0, name.size(), "ambient", 7) != 0 ) ? 0 : 2;
    pSet->m_name = name;
    m_named[name] = pSet;
    return pSet;
}

// 0xC0B740
BOOL CModPalette::ReadFromArchive(CJArchiveFm* ar)
{
    int count;

    // Named sets.
    ar->ReadValue(count);
    for ( int i = 0; i < count; ++i )
    {
        CModDataSet* pSet = g_modDataSetPool.New();
        pSet->SetContext(m_pContext, 0);
        if ( !pSet->ReadFromArchive(ar) || pSet->m_name.empty() )
        {
            g_modDataSetPool.Delete(pSet);
            return FALSE;
        }
        // Not in the original (fix): the original overwrote the slot of a duplicate name without freeing
        // the old descriptor (leak); the map held its only reference, so it is returned to the pool.
        CModDataSet*& pSlot = m_named[pSet->m_name];
        if ( pSlot && pSlot != pSet )
            g_modDataSetPool.Delete(pSlot);
        pSlot = pSet;
    }

    // Geometry sets.
    ar->ReadValue(count);
    if ( count > 0 )
    {
        m_geometrySets.resize(count, (CModDataSet*)0);
        for ( int i = 0; i < count; ++i )
        {
            CModDataSet* pSet = g_modDataSetPool.New();
            pSet->SetContext(m_pContext, 0);
            if ( !pSet->ReadFromArchive(ar) )   // no empty-name check on the geometry path
            {
                g_modDataSetPool.Delete(pSet);
                return FALSE;
            }
            m_geometrySets[i] = pSet;
        }
    }

    return TRUE;
}

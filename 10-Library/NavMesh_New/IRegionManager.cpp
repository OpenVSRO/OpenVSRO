#include "NavMesh_New/RegionManagerBody.h"

// IRegionManager.cpp: the interface of the region manager (the class is declared in
// RegionManagerBody.h; this file holds the bodies of its .obj range, 0x989E50 .. 0x98A170).

// sub_98A110 (inline in the static constructor sub_98A1A0 of the global object)
IRegionManager::IRegionManager()
{
    g_pRegionManager = this;
    m_pCurObj = NULL;
}

// sub_98A150 (also the end of CRegionManagerBody's destructor)
IRegionManager::~IRegionManager()
{
    g_pRegionManager = NULL;
}

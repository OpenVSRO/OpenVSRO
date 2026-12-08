#include "ModDataProgEquipPow.h"
#include "Client/Object/CGlobalObj.h"     // g_GlobalObj (0x01112FB0)
#include "Client/Resource/ResourceMgr.h"    // CResourceMgr::ReleasePrimitiveRef (0xBEBB20)
#include "Client/Resource/Prim/CPrim.h"

// 0xC5B8F0 (also called by 0xC5D550): release the +0x2C pooled primitive through the resource manager
// and clear the handle.
void ModDataProgEquipPow::ReleaseResource()
{
    if (m_pResource)
    {
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_pResource);
        m_pResource = 0;
    }
}

// 0xC5D550
BOOL ModDataProgEquipPow::LoadTexture(const LString* pPath)
{
    ReleaseResource();
    BYTE byLoadContext;   // the original's empty constructor (0xBC49B0) leaves it unset
    return g_GlobalObj.GetResourceManager()->AcquirePrimitive(4, *pPath, &byLoadContext, &m_pResource)
        && m_pResource;
}

// 0xC03C40 (destructor body; the scalar-deleting thunk is 0xC03CA0): release the owned resource. The
// own-vptr set at entry, the exception frame and the final base vptr reset are compiler-emitted.
ModDataProgEquipPow::~ModDataProgEquipPow()
{
    ReleaseResource();
}

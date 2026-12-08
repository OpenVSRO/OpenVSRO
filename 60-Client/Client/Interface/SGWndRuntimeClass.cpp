#include "SGWndRuntimeClass.h"
#include "Client/CRuntimeClassRegistry.h"

// 0xB9C9C0
void SGWndRuntimeClass::Register(const char* pszClassName, PFN_CREATE_OBJECT pfnCreate,
                                 PFN_DESTROY_OBJECT pfnDestroy, SGWndRuntimeClass* pBaseClass,
                                 int nSize, int nType)
{
    pfnDestroyObject = pfnDestroy;
    pfnCreateObject  = pfnCreate;
    pszName          = pszClassName;
    pParent          = pBaseClass;
    nObjectSize      = nSize;

    g_RuntimeClassRegistry.m_classes.push_back(CRuntimeClassRegistry::STypeEntry(this, nType));
    nTypeId = g_RuntimeClassRegistry.RegisterTypeId(this, nType, true);
    g_RuntimeClassRegistry.m_classNames[LString(pszClassName)] = this;
}

// 0xB94B40
bool SGWndRuntimeClass::IsDerivedFrom(const SGWndRuntimeClass* pClass, const SGWndRuntimeClass* pBase)
{
    for (const SGWndRuntimeClass* pWalk = pClass; pWalk != NULL; pWalk = pWalk->pParent)
    {
        if (pWalk == pBase)
            return true;
    }
    return false;
}

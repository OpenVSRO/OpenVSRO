#include "CNIRMManager.h"

#include <stdlib.h>   // free (0xB42C7C) - the new manager frees the animation with free(), not delete

// 0x48E8B0: free every owned resource across the three nested container levels (manager hash ->
// group hash -> entry list -> resource record) and empty each level. Same shape as CIRMManager::Clear
// (0x82BE60); the one preserved difference is that this manager releases the animation with free()
// rather than delete. The original returns this.
void* CNIRMManager::ClearOwnedResources()
{
    for (LHashMap<LString, CNIRMGroup*>::Type::iterator itGroup = m_hashGroup.begin();
         itGroup != m_hashGroup.end(); ++itGroup)
    {
        CNIRMGroup* pGroup = itGroup->second;
        for (CNIRMGroup::iterator itList = pGroup->begin(); itList != pGroup->end(); ++itList)
        {
            CNIRMResourceList* pList = itList->second;
            for (CNIRMResourceList::iterator it = pList->begin(); it != pList->end(); ++it)
            {
                SIRMResource* pRes = *it;
                // The new manager frees the animation with free(), not delete (preserved); deleting
                // the record runs its five-string destructor (0x48ECD0) and frees the 0xF8 block.
                free(pRes->m_pAnimation);
                delete pRes;
            }
            pList->clear();
            delete pList;
        }
        pGroup->clear();
        delete pGroup;
    }
    m_hashGroup.clear();
    return this;
}

// 0x48E850
CNIRMManager::~CNIRMManager()
{
    // The compiler installs the CNIRMManager vftable (0xE19148). After clearing the owned resources,
    // the m_hashGroup member dtor destroys the outer hash storage (the original's 0x490060 tail call).
    ClearOwnedResources();
}

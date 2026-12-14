#pragma once

// CDataManagerCore.h: CharacterVisualChange::CDataManagerCore, the table of character visual-change
// objects loaded from textdata\charactervisualchange.txt. Keyed, owning map of CObject records plus a
// flat list of the item ref-ids that carry a visual change. RTTI
// .?AVCDataManagerCore@CharacterVisualChange@@, vftable 0x00D81E44 (2 slots: slot 0 scalar deleting
// destructor 0x4EDB70, slot 1 ApplyVisualChanges 0x4EC1F0). Object extent 0x20. No base class; it is
// the polymorphic root that the derived CharacterVisualChange::CDataManager (vftable 0x00D81E50)
// extends. Nested forward-declared in CharacterVisualChange.h; defined out-of-line here.

#include "CharacterVisualChange.h"   // the enclosing scope + the ported CObject / Condition
#include "BSLib/PoolStl.h"           // LMap / LVector over the client pool allocator

// The visual-object table. m_mapObjects owns its CObject values (released through the virtual scalar
// deleting destructor); m_vecItemIds is a plain list of item ref-ids.
class CharacterVisualChange::CDataManagerCore
{
public:
    // Key = CObject::m_dwID, value = an owned CObject* (created by the factory 0x4E9E50). The map key
    // is compared unsigned, matching the binary's std::map<unsigned, CObject*>.
    typedef LMap<DWORD, CObject*>::Type ObjectMap;       // +0x04 (control block 0x0C bytes)
    typedef LVector<DWORD>::Type        ItemIdVector;    // +0x10 (0x10 bytes)

    // 0x4EDB00: install the vptr; both containers default-construct.
    CDataManagerCore();

    // 0x4ED9D0 (vftable slot 0; scalar deleting thunk 0x4EDB70): delete every owned object, then the
    // containers tear themselves down (vector before map, reverse member order).
    virtual ~CDataManagerCore();

    // 0x4EC1F0 (vftable slot 1): forward the current game-time condition to every object's own
    // reject-request slot (CObject slot 1); the per-object result is discarded and the method always
    // returns 1. The argument is a Condition* (originates from CDataManager::m_condGameTime); only
    // CObjTime acts on it, the other subclasses ignore it.
    virtual int ApplyVisualChanges(const Condition* pGameTime);

    // 0x4EC120: delete every owned object and empty the map.
    void ClearVisualObjects();

    // 0x4EC170: the id of the first object (in key order) whose condition matches the query, else 0.
    DWORD FindMatchingVisual(const Condition* pCondition);

    // 0x4EC9D0: every registered item id resolves to an object that matches the item's type (avatar
    // items also match on the visual slot). TRUE when they all do (and for an empty list).
    BOOL CheckEquipItemVisualSlot();

    // 0x4ECC50: register an item ref-id, but only when the paired visual-change object id is a real
    // id (not 0 and not -1). Called from CItemData::Parse (0x975A10).
    void AddValidObjectId(DWORD dwItemId, int nObjectId);

    // 0x4ECC70: collect the ids of ALL objects whose condition matches the query into pOut (cleared
    // first). FindMatchingVisual returns only the first; this returns every match.
    void CollectMatchingObjectIds(const Condition* pCondition, ItemIdVector* pOut);

    // 0x4ED530: load the whole charactervisualchange.txt table. Returns CheckEquipItemVisualSlot()
    // on success (1), or the file-open assert dialog's result when the file is missing.
    int LoadData();

    // 0x4EC9B0 (CCObjCharacter's visual code): the visual record of the object dwID; NULL when there
    // is no such object.
    VisualData* GetVisualData(DWORD dwID) const;

    // 0x4EC960: map find helper; the object with this id, or NULL (also CCObjCharacter).
    CObject* GetObject(DWORD dwID) const;

    ObjectMap    m_mapObjects;   // +0x04  owned visual objects, keyed by CObject::m_dwID
    ItemIdVector m_vecItemIds;   // +0x10  item ref-ids that carry a visual change
};

C_ASSERT(offsetof(CharacterVisualChange::CDataManagerCore, m_mapObjects) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CharacterVisualChange::CDataManagerCore, m_vecItemIds) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CharacterVisualChange::CDataManagerCore) == (sizeof(void*) == 8 ? 48 : 0x20));

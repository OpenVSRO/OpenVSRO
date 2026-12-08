#include "CharacterVisualChange.h"

#include <new>   // ::operator new (each `new CObjX` = operator new(0x10) + the subclass ctor)

#include "Client/Object/CObjItem.h"
#include "CObjAvartar.h"
#include "Client/Object/CObjSkill.h"
#include "CObjAddAttach.h"
#include "CObjOptimizeCloth.h"
#include "CObjDefalutCloth.h"
#include "Client/Object/CObjTime.h"

// 0x4E9E50 (free __cdecl factory): map the charactervisualchange.txt class column (type id) to the
// matching CObject subclass. Any other value yields NULL (LoadData still inserts the dead id).
CharacterVisualChange::CObject* CreateVisualChangeObject(int nType)
{
    switch (nType)
    {
    case 1: return new CharacterVisualChange::CObjItem;
    case 2: return new CharacterVisualChange::CObjAvartar;
    case 3: return new CharacterVisualChange::CObjSkill;
    case 4: return new CharacterVisualChange::CObjAddAttach;
    case 5: return new CharacterVisualChange::CObjOptimizeCloth;
    case 6: return new CharacterVisualChange::CObjDefalutCloth;
    case 7: return new CharacterVisualChange::CObjTime;
    default: return 0;
    }
}

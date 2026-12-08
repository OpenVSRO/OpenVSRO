#include "SHealthUpdate.h"
#include "Client/Object/Character/CICharactor.h"
#include "Client/Object/CIGIDObject.h"                        // GetGidObject (0x9C3220)

// 0x0110A8D8
HealthUpdatePool g_poolHealthUpdate;

// 0xA56130
void SHealthUpdate::Release()
{
    if (nPendingHits-- != 1)
        return;
    CICharactor* pOwner = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwOwnerGID));
    if (pOwner)
        pOwner->ProcessHealthUpdates(this);
    else
        ReturnToPool(NULL);
}

// 0xA560B0
void SHealthUpdate::ReturnToPool(CICharactor* pOwner)
{
    if (pOwner)
        pOwner->SetHealth(dwHealth);
    g_poolHealthUpdate.FreeRaw(this);
}

#include "WorldContextController.h"

#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameReferenceData
#include "SR_GameServer/Object/GObj.h"                    // GameReferenceData_FindWorldRef

// DataDrivenWorldContextController.cpp: CDataDrivenWorldContextController (0x6049F0 .. 0x604B00
// of SR_GameServer). Slot 2 (0x604AC0): chunk 94.

// CDataDrivenWorldContextController::ctor (0x6049F0): only the base and the vftable; the
// binary does not initialise m_pWorldRef (+4), it is undefined until Init (slot 2) sets it.
CDataDrivenWorldContextController::CDataDrivenWorldContextController()
{
}

// sub_604A70
CDataDrivenWorldContextController::~CDataDrivenWorldContextController()
{
}

// CDataDrivenWorldContextController::vf02 (chunk 94): the reference data is asserted.
BOOL CDataDrivenWorldContextController::Init(WORD wWorldID)
{
    m_pWorldRef = (const RefGameWorld*)GameReferenceData_FindWorldRef(
        GetSingleton_CGameReferenceData(), wWorldID);
    return m_pWorldRef != NULL;
}

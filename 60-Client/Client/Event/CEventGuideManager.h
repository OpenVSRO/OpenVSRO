#pragma once

#include <windows.h>

#include "CEventGuideManagerCore.h"

// CEventGuideManager (RTTI .?AVCEventGuideManager@@, vftable 0xDE1108; source GameGuideData.cpp): the
// event guide manager of CGlobalDataManager (+0xB6C, created by its Construct 0x959410). Adds no data
// (sizeof 0x28 as the core) and overrides only slot 3: a shown guide is reported to the server.
// Construct 0x97AA50, Destroy 0x97A9E0, scalar deleting dtor 0x97AA70 (slot 0).
class CEventGuideManager : public CEventGuideManagerCore
{
public:
    CEventGuideManager()
    {
    }
    virtual ~CEventGuideManager()
    {
    }

    // slot 3 (0x977140, index SendGuideMask): the bit (nGuideId - 50001) of the shown-guide mask.
    virtual void OnGuideSelected(int nGuideId, int nRepeatable);
};

C_ASSERT(sizeof(CEventGuideManager) == 0x28);

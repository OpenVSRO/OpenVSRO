#pragma once

#include "CEFController.h"

// CEFCLinkMode (RTTI .?AVCEFCLinkMode@@, base CEFController, vftable 0xE0FA18, 7 slots; sizeof 0x24;
// registry "LinkMode", category "Position", order 256). How many levels up the stored-object tree the
// node takes its position anchor, position, matrix and displacement from: the links pass marks the
// ancestors and stores the reached depths in the owner.
class CEFCLinkMode : public CEFController
{
public:
    // 0xCBA590 (inline in the factory)
    CEFCLinkMode();

    // 0xCBB0D0: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB9360 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCBA5E0 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCBB0F0 (vslot 3)
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCB9370 (vslot 5)
    virtual void ApplyLinks();

public:
    int m_nPositionAnchorLevels;        // +14 -> owner m_nPositionAnchorDepth, marks m_bSavePosition
    int m_nPositionLevels;              // +18 -> owner m_nPositionTransformDepth, marks m_bResolveMatrix
    int m_nMatrixLevels;                // +1C -1: none; -> owner m_nMatrixTransformDepth
    int m_nDisplacementLevels;          // +20 -> owner m_nDisplacementTransformDepth

    // 0xE0F8EC
    static const SEERuntimeClass classCEFCLinkMode;
};

C_ASSERT(offsetof(CEFCLinkMode, m_nPositionAnchorLevels) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(sizeof(CEFCLinkMode) == (sizeof(void*) == 8 ? 56 : 0x24));

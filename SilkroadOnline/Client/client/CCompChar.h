#pragma once

#include "CCompoundObj.h"

// CCompChar (RTTI .?AVCCompChar@@, vftable 0x00E0CD3C): the character compound (packed kind 0;
// CreateCompoundByType). Resource key 1 is the body; an attachable resource that sets dwFlags 1 hides
// the body meshes whose attachment slots it covers. No own members (sizeof 0x270); pooled
// (g_poolCompChar, "S00073"). Constructor 0xC1F080, destructor 0xC1F170.
class CCompChar : public CCompoundObj
{
public:
    enum
    {
        RESKEY_BODY        = 1,    // the body resource / geometry key
        RESKIND_ATTACHABLE = 5,    // the low word of an attachable resource's packed type
        ATTACHKIND_FIRST   = 7,    // the attachment kinds bound to the afterimage channels
        ATTACHKIND_SECOND  = 6
    };

    // 0xC1F080
    CCompChar();
    // 0xC1F170 (slot 0 scalar deleting destructor 0xC1F2E0): the compound's Clear, then the base.
    virtual ~CCompChar();

    // slot 15 (0xC1F1D0): forward to AddResource (slot 67).
    virtual int  DispatchResourceOperation(void* resource, int lod, int flags);
    // slot 59 (0xC1F560): the key of the resource with attachment kind nAttachKind (-1: none).
    virtual int  FindResourceKeyByKind(int nAttachKind);
    // slot 60 (0xC1F600): remove the geometry whose resource has attachment kind nAttachKind (slot 61;
    // 0: none).
    virtual int  RemoveResourceByKind(int nAttachKind);
    // slot 61 (0xC1FA00): remove the resource of key dwKey; an attachable one that hid body meshes
    // shows them again. 0 when there is no such geometry.
    virtual int  RemoveResourceByKey(DWORD dwKey);
    // slot 64 (0xC1FA80): the base refresh, then the body meshes' visibility.
    virtual void RefreshResourceAnimations();
    // slot 67 (0xC1FA90): only the body kinds 0 and 5 are accepted (-1 otherwise); an attachable
    // resource hides the body meshes it covers; a first-channel attachment of the primary character
    // invalidates the skeleton's "ai_end" socket chain.
    virtual int  AddResource(CResObject* resource, int lod, int flags);

    // 0xC1F790: hide the body meshes whose attachment slots pResource's entries cover (dwFlags 1).
    void HideOverlappingMeshes(CResObject* pResource);
    // 0xC1F890: show every body mesh, then hide those covered by the other attachable resources.
    void UpdateMeshVisibility();
};
C_ASSERT(sizeof(CCompChar) == (sizeof(void*) == 8 ? 768 : 0x270));

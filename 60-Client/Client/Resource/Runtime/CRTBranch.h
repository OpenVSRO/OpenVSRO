#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LList / LVector / LHashMap : the client's pooled (allocator_nonthread) containers
#include "Client/Resource/Prim/CPrimBranch.h"     // m_primitive is a real (ported) CPrimBranch: its m_elements (+0x28) and m_meshName (+0x58) are the socket source

// CRTBranch (RTTI .?AVCRTBranch@@; vftable 0xE0DC30, slot 0 = scalar-deleting dtor 0xC51C10).
// One branch of the skeleton render tree (built by CRTSkeleton::CreateBranch 0xC52080 / CreateSockets
// 0xC51EF0). Root polymorphic class: no base subobject, a single virtual slot (the destructor).
//
// Reconstructed from the G910 seed bodies (ctor 0xC513C0, dtor 0xC514A0, scalar-deleting thunk 0xC51C10,
// ReleaseSocketState 0xC50AA0, CreateSockets 0xC51EF0, ResolveAttachment 0xC4FC70,
// ResetResolvedAttachment 0xC4C1E0). sizeof 0xA8.

class CRTSkeleton;   // owner / branch-registry root (0xC50710 ctor); not yet ported
class CRTSocket;     // runtime bone/dummy socket (CRTSocket.h; CRTBone / CRTDummy derive from it)

// ---- record vectors (+0x58/+0x68/+0x78/+0x88). The seed bodies only clear/destroy these; no insertion
//      body in this dump names their fields, so they are sized trivially-copied record models. --------
struct SCRTBranchRecord58Elem { DWORD field00; DWORD field04; };            // 8-byte record
struct SCRTBranchRecord68Elem { DWORD field00; DWORD field04; DWORD field08; }; // 12-byte record
struct SCRTBranchRecord78Elem { DWORD field00; };                           // 4-byte value
struct SCRTBranchRecord88Elem { DWORD field00; };                           // 4-byte value
C_ASSERT(sizeof(SCRTBranchRecord58Elem) == 8);
C_ASSERT(sizeof(SCRTBranchRecord68Elem) == 12);
C_ASSERT(sizeof(SCRTBranchRecord78Elem) == 4);
C_ASSERT(sizeof(SCRTBranchRecord88Elem) == 4);

class CRTBranch
{
public:
    // 0xC513C0: construct every container member (the compiler emits their inlined construction), null
    // owner/primitive/attachments, m_enabled=1, m_slotId=-1, m_fieldA0=0, m_scale=1.0f.
    CRTBranch();

    // vtable slot 0 (dtor 0xC514A0; scalar-deleting thunk 0xC51C10, compiler re-emitted): release owned
    // sockets (ReleaseSocketState), then ordinary reverse member destruction. No base destructor.
    virtual ~CRTBranch();

    // 0xC4C1E0: null both attachment fields, clear the child-branch list, and if the first socket is a
    // bone clear its parent/hasAttachment. Does NOT release sockets or clear the name map.
    void ResetResolvedAttachment();

    // 0xC4FC70: resolve this branch's attachment by its primitive's mesh name. Returns 0 if the name is
    // empty or no containing branch is found; otherwise links this branch under the containing branch and
    // updates the first bone's attachment, returning 1.
    int ResolveAttachment();

    // 0xC51EF0: release old socket state, store owner/primitive/slot, then allocate+initialise one runtime
    // socket (bone/dummy) per primitive child socket, populate the name map, and resolve the hierarchy.
    // Returns 1 on success, 0 on a socket initialise failure.
    int CreateSockets(CRTSkeleton* owner, CPrimBranch* primitive, int slotId);

    // 0xC4BFF0: when enabled and the branch has sockets whose first socket is a bone (dirty, or any when
    // !bOnlyDirty): scale-update that root bone (CRTBone::UpdateTransformScaled), then its children --
    // a bracket-named root ('[...]') scale-updates its bone children, any other root runs each child's
    // UpdateTransformRecursive (slot 3) -- and finally recurse into every child branch.
    void EvaluateHierarchy(int bOnlyDirty);
    // 0xC4C120: every socket's FlushBlend (slot 5) with bOnlyDirty.
    void FlushSocketBlends(int bOnlyDirty);
    // 0xC4C180: every socket's ResetBlend (slot 4) with bOnlyDirty.
    void ResetSocketBlends(int bOnlyDirty);

    // 0xBCE230: the socket whose primitive's name equals name (case-insensitive); *pnIndex (when given)
    // receives its index in m_sockets. NULL when no socket matches (*pnIndex untouched).
    CRTSocket* FindSocketByName(const LString* name, int* pnIndex);

public:
    // 0xC2C820: the socket named name through the name map m_socketByName; NULL when absent.
    CRTSocket* FindSocket(const LString& name);

private:
    // 0xC50AA0: release every socket to its pool, clear the socket/name/record containers, and null
    // primitive/owner/attachmentSocket. Called by the destructor and by CreateSockets.
    void ReleaseSocketState();

public:
    CRTSkeleton* m_owner;             // +0x04  owning skeleton (CreateSockets arg 1)
    CRTBranch*   m_attachmentBranch;  // +0x08  resolved containing branch
    CRTSocket*   m_attachmentSocket;  // +0x0C  resolved attachment socket
    LList<CRTBranch*>::Type m_childBranches;              // +0x10  non-owning child-branch links
    CPrimBranch* m_primitive;         // +0x1C  source primitive (CreateSockets arg 2)
    LVector<CRTSocket*>::Type m_sockets;                  // +0x20  owned runtime sockets (pool-released)
    LHashMap<LString, CRTSocket*>::Type m_socketByName;   // +0x30  socket name -> socket (non-owning)
    LVector<SCRTBranchRecord58Elem>::Type m_records58;    // +0x58
    LVector<SCRTBranchRecord68Elem>::Type m_records68;    // +0x68
    LVector<SCRTBranchRecord78Elem>::Type m_records78;    // +0x78
    LVector<SCRTBranchRecord88Elem>::Type m_records88;    // +0x88
    DWORD m_enabled;   // +0x98  ctor sets 1
    int   m_slotId;    // +0x9C  ctor sets -1 (CreateSockets arg 3)
    DWORD m_fieldA0;   // +0xA0  ctor sets 0 (semantic purpose not established)
    float m_scale;     // +0xA4  ctor sets 1.0f
};

C_ASSERT(sizeof(void*) == 4);
C_ASSERT(sizeof(LString) == 0x1C);
C_ASSERT(offsetof(CRTBranch, m_owner)            == 0x04);
C_ASSERT(offsetof(CRTBranch, m_attachmentBranch) == 0x08);
C_ASSERT(offsetof(CRTBranch, m_attachmentSocket) == 0x0C);
C_ASSERT(offsetof(CRTBranch, m_childBranches)    == 0x10);
C_ASSERT(offsetof(CRTBranch, m_primitive)        == 0x1C);
C_ASSERT(offsetof(CRTBranch, m_sockets)          == 0x20);
C_ASSERT(offsetof(CRTBranch, m_socketByName)     == 0x30);
C_ASSERT(offsetof(CRTBranch, m_records58)        == 0x58);
C_ASSERT(offsetof(CRTBranch, m_records68)        == 0x68);
C_ASSERT(offsetof(CRTBranch, m_records78)        == 0x78);
C_ASSERT(offsetof(CRTBranch, m_records88)        == 0x88);
C_ASSERT(offsetof(CRTBranch, m_enabled)          == 0x98);
C_ASSERT(offsetof(CRTBranch, m_slotId)           == 0x9C);
C_ASSERT(offsetof(CRTBranch, m_fieldA0)          == 0xA0);
C_ASSERT(offsetof(CRTBranch, m_scale)            == 0xA4);
C_ASSERT(sizeof(CRTBranch)                       == 0xA8);
C_ASSERT(sizeof(LList<CRTBranch*>::Type)              == 0x0C);
C_ASSERT(sizeof(LVector<CRTSocket*>::Type)            == 0x10);
C_ASSERT(sizeof(LHashMap<LString, CRTSocket*>::Type)  == 0x28);

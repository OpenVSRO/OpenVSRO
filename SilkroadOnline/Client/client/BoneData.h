#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LSet

// BoneData (sizeof 0x9C): one bone/dummy record of a skeleton primitive (CPrimBranch), pooled through
// CMemPool<BoneData> (g_boneDataPool_1113AC0, "S00043"). Created by CPrimBranch::AllocBoneRecord, filled
// by CPrimBranch::ReadBoneRecord, and pointed to by each CPrimNode (m_pBoneData), which returns it to
// the pool. Only touched fields are named.
struct BoneData
{
    // 0xBFB350 (run by the pool's New 0xBFB430): empty names, three identity rotations (quaternion
    // (0,0,0,1); the translations stay unset until ReadBoneRecord), an empty child-name set.
    BoneData()
        : flag(0)
    {
        float* apTransforms[3] = { transform0, transform1, transform2 };
        for (int i = 0; i < 3; ++i)
        {
            apTransforms[i][0] = 0.0f;
            apTransforms[i][1] = 0.0f;
            apTransforms[i][2] = 0.0f;
            apTransforms[i][3] = 1.0f;
        }
    }

    BYTE    flag;            // +0x00  0 -> child format 1 (bone), 1 -> child format 2 (dummy)
    BYTE    _pad01[3];
    LString name1;           // +0x04  bone name (returned by CPrimNode::GetName)
    LString name2;           // +0x20  parent name (hierarchy link)
    float   transform0[7];   // +0x3C  quaternion(4) + translation(3)
    float   transform1[7];   // +0x58
    float   transform2[7];   // +0x74
    LSet<LString>::Type childNames;   // +0x90  the names of the child bones (CPrimBranch::LinkHierarchy)
};

C_ASSERT(offsetof(BoneData, name1) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(BoneData, name2) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(BoneData, transform0) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(BoneData, childNames) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(sizeof(BoneData) == (sizeof(void*) == 8 ? 176 : 0x9C));

#pragma once

#include <windows.h>   // BYTE / WORD / C_ASSERT
#include <stddef.h>    // offsetof

class CMsgStreamBuffer;

// SICharInfo (RTTI .?AUSICharInfo@@): a pure DATA struct, sizeof 0x20, no methods and no vftable.
// It is NOT embedded as a member anywhere. It is a non-virtual BASE of CICharactor at subobject
// offset 0x254 (RTTI PMD bases: CIGIDObject@0, SICharInfo@0x254). CICharactor's 12 descendants
// (CICNonuser, CICUser, CICNPC, CICPlayer, CICRide, CICScriptObj, CICATStruct, CICCos, CICGuard,
// CICMonster, CIParticleObj, CICMonsterNPC) inherit it through CICharactor, so the base lands at
// 0x254 in all of them. There is no standalone allocation of SICharInfo.
// The eventual CICharactor port does:  class CICharactor : public CIGIDObject, public SICharInfo.
//
// sizeof == 0x20 proven three ways: qmemcpy(dst+0x254, src+0x254, 0x20) in sub_9D3850 (clone/spawn
// copy of the whole base); the first CICharactor own member CClassLink<CICharactor> sits at 0x274
// (= 0x254 + 0x20); last accessed byte is 0x273. Accessors live in CICharactor-family code
// (0x9D1300 state deserialize, 0x9D17E0, 0x9CA320, 0x9CA430, 0x9CA510, 0x9D2AD0 ctor, 0x9D6700,
// 0x9E2590, 0x8A5640 move-record reader).

// The move-destination record read by sub_8A5640 (it takes a pointer to +0x25C and treats these
// fields as one aggregate). It occupies rel 0x08..0x1D of SICharInfo = 0x15 bytes. Packed to 1 so
// the record is exactly 0x15 and the following state bytes land at their proven offsets; the int
// members are naturally aligned within the enclosing SICharInfo anyway (abs 0x260/0x264/0x268/0x26C),
// so this matches the flat layout of the original binary.
//
// Whether the original source named this sub-struct is not recorded in RTTI (uncertain), but 8A5640
// and the base ctor (which zeroes only x/y/z) both treat 0x25C.. as a position-sync record, so the
// cleaner typed grouping the analysis describes is used here.
#pragma pack(push, 1)
struct SMoveDestination
{
    // 0x8A5640 (thiscall on the record, retn 8; SMoveDestination.cpp): read the record from pMsg --
    // the mode, the run flag when bWithRunFlag, then the destination (region and three coordinates:
    // WORDs for a region >= 0, DWORDs below) or the direction (flag and a WORD angle, 0..65535 =
    // 0..360 degrees).
    void Read(CMsgStreamBuffer* pMsg, BOOL bWithRunFlag);

    BYTE  moveDestMode; // 0x00 (abs 0x25C)  1 = destination point present, 0 = direction angle
    BYTE  runFlag;      // 0x01 (abs 0x25D)  0 walk, 1 run        // inferred from branch behaviour
    WORD  destRegion;   // 0x02 (abs 0x25E)  read signed: region < 0 selects DWORD coords on the wire
    int   destX;        // 0x04 (abs 0x260)  int in memory (written via (int) casts, read via fild)
    int   destY;        // 0x08 (abs 0x264)
    int   destZ;        // 0x0C (abs 0x268)
    float destAngle;    // 0x10 (abs 0x26C)  radians; used only when moveDestMode == 0
    BYTE  angleFlag;    // 0x14 (abs 0x270)  read before the angle WORD in angle mode // inferred
};
#pragma pack(pop)

C_ASSERT(sizeof(SMoveDestination) == 0x15);
C_ASSERT(offsetof(SMoveDestination, destRegion) == 0x02);
C_ASSERT(offsetof(SMoveDestination, destX) == 0x04);
C_ASSERT(offsetof(SMoveDestination, destAngle) == 0x10);
C_ASSERT(offsetof(SMoveDestination, angleFlag) == 0x14);

struct SICharInfo             // sizeof 0x20
{
    // Inlined into CICharactor's ctor (0x9D2AD0, right after the CIGIDObject base): only the
    // destination coordinates are zeroed; the other fields are set by CICharactor itself.
    SICharInfo()
    {
        moveDest.destX = 0;
        moveDest.destY = 0;
        moveDest.destZ = 0;
    }

    float            walkSpeed;    // 0x00 (abs 0x254)  init 20.0 (9D6700)
    float            runSpeed;     // 0x04 (abs 0x258)  init 60.0 (9D6700)
    SMoveDestination moveDest;     // 0x08 (abs 0x25C)  0x15-byte move-destination record
    BYTE             lifeState;    // 0x1D (abs 0x271)  1 alive, 2 dead; ctor = 1   // inferred
    BYTE             motionState;  // 0x1E (abs 0x272)  0 stand, 2 walk, 3 run, 4 sit // inferred
    BYTE             field_273;    // 0x1F (abs 0x273)  reserved/unknown; only read by 9D1300, no consumer (low confidence)
};

C_ASSERT(sizeof(SICharInfo) == 0x20);
C_ASSERT(offsetof(SICharInfo, walkSpeed) == 0x00);
C_ASSERT(offsetof(SICharInfo, runSpeed) == 0x04);
C_ASSERT(offsetof(SICharInfo, moveDest) == 0x08);
C_ASSERT(offsetof(SICharInfo, lifeState) == 0x1D);
C_ASSERT(offsetof(SICharInfo, motionState) == 0x1E);
C_ASSERT(offsetof(SICharInfo, field_273) == 0x1F);

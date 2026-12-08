#pragma once
#include <winsock2.h>
#include <windows.h>
#include "GObjMoverByCmd.h"

// ---------------------------------------------------------------------------------------------
// CGObjMoverByDest (vftable 0xAE8794, 0x20 bytes): move type 1, a destination in a region.

class CGObjMoverByDest : public CGObjMover
{
public:
    // CGObjMoverByDest::ctor (0x48B1A0, __stdcall): the start is not initialised.
    CGObjMoverByDest() {}
    // sub_48B200 (deleting vf00 0x48B250)
    virtual ~CGObjMoverByDest() {}                                          // 0

    // vf02 (0x48C2B0): Refresh, then the owner faces the destination.
    virtual void Refresh();                                                 // 2
    // vf03 (0x48C4E0): the step, cut at the destination; at the destination the owner stops.
    virtual BOOL GetStep(float fElapsed, Vector3* pStep);                     // 3
    // vf04 (0x48C330): a destination in a region next to the owner; refused when it is at
    // most 5 from the current destination while the owner moves.
    virtual BOOL Start(const GOBJ_MOVE_INFO* pInfo);                        // 4
    virtual void StopTurn(float fAngle) {}                                  // 5 (nullsub 0x9BF500)
    // vf06 (0x48C460): the destination becomes the position of the owner, which faces the
    // angle; not moving.
    virtual void Stop(float fAngle);                                        // 6
    // vf07 (0x48C760): the angle of the direction of the owner.
    virtual float GetAngle();                                               // 7
    // vf08 (0x48C6C0): moving and the owner faces more than 5 degrees off the destination.
    virtual BOOL IsTurning();                                               // 8
    // vf09 (0x48C790): within 0.5 of the destination, or past it seen from the start.
    virtual BOOL HasArrived();                                              // 9
    // vf10 (0x48C660): the owner faces the destination (the argument is not used).
    virtual void Turn(float fElapsed);                                      // 10

protected:
    // sub_48C2D0 (__thiscall, edx unused): the region is the region of the owner or one next to
    // it (the X and Z index bytes differ by less than 2).
    BOOL IsRegionNear(WORD wRegionID);

public:
    WORD                m_wStartRegionID;   // +10 the region of the owner at Start
    WORD                m_w12;              // +12
    Vector3             m_vStart;           // +14 the position of the owner at Start
};

C_ASSERT(FIELD_OFFSET(CGObjMoverByDest, m_wStartRegionID) == 0x10);

C_ASSERT(FIELD_OFFSET(CGObjMoverByDest, m_vStart) == 0x14);

C_ASSERT(sizeof(CGObjMoverByDest) == 0x20);

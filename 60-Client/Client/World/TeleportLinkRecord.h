#pragma once

// TeleportLinkRecord.h: STeleportLinkRecord, the data part of CTeleportLink (TeleportLink.h). No
// RTTI; name ours, member names after the server's _RefTeleLink columns (the client file has no
// CheckResult column: 21 columns, Service first). No constructor or destructor of its own.

#include <windows.h>

enum
{
    TELEPORT_LINK_RESTRICTIONS = 5,
};

// STeleportLinkRecord (0x50)
struct STeleportLinkRecord
{
    int         nOwnerTeleportID;           // +00 the teleport the link leaves from
    int         nTargetTeleportID;          // +04
    int         nFee;                       // +08 5000
    int         nRestrictBindMethod;        // +0C
    int         nRunTimeTeleportMethod;     // +10
    int         anRestrict[TELEPORT_LINK_RESTRICTIONS];  // +14 Restrict<n>
    int         anData1[TELEPORT_LINK_RESTRICTIONS];     // +28 Data<n>_1
    int         anData2[TELEPORT_LINK_RESTRICTIONS];     // +3C Data<n>_2
};

C_ASSERT(FIELD_OFFSET(STeleportLinkRecord, anData1) == 0x28);
C_ASSERT(sizeof(STeleportLinkRecord) == 0x50);

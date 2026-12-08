#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"                       // LVector / LString
#include "Client/Data/SPackagePaymentData.h"     // the price block at +0x88
#include "SItemSlotCount.h"

class CMsgStreamBuffer;

// SItemOperation: the item operation message the interface builds on the stack and serialises into
// request 0x7034 (index: SItemMoveMsg / Construct272 / Destruct272; no RTTI, name ours). 0x110 bytes.
// byOperation picks which fields Serialize writes; the "+0x10" variants of operations 0 / 6 / 7 / 8 / 9
// (0x10 .. 0x14) put the COS id (+0x30) in front. Only the fields a ported writer or Serialize gives a
// meaning are named; the rest keep their offsets.
struct SItemOperation
{
    // The slot areas of GetContainerKinds (the original's window ids).
    enum
    {
        AREA_GROUND        = 0,
        AREA_3             = 3,      // operations 0x0E / 0x0F / 0x15 / 0x16
        AREA_NPC_SHOP      = 15,
        AREA_STORAGE       = 19,
        AREA_EXCHANGE      = 26,
        AREA_SOLD_ITEMS    = 69,     // the store's buy-back slots
        AREA_INVENTORY     = 70,
        AREA_EQUIPMENT     = 71,
        AREA_AVATAR        = 78,
        AREA_NPC_STORAGE   = 82,     // a storage window found by wStorageServerId
        AREA_COS           = 122,
        AREA_GUILD_STORAGE = 145,
        AREA_ITEM_MALL     = 167,
    };

    // 0x795020: empty containers, a price block without devices, then Reset.
    SItemOperation();
    // 0x790400: clears the sub-operations first, then the member destructors run.
    ~SItemOperation();
    // 0x794F70: every slot 0xFF, the counts 0, no devices, no sub-operations (+0x01 is set to 6).
    void Reset();
    // 0x7923A0 (index SerializeItemOperation): clamp the first price, then write the fields of
    // byOperation into pMsg. nMode 1 is the long form (slot lists, sub-operations, the extra bytes).
    void Serialize(CMsgStreamBuffer* pMsg, int nMode);
    // 0x87EB50 (index ReadItemMoveInfo): the server's item move answer (0xB034) or a queued move:
    // the fields of byOperation from pMsg. nMode 1 reads the short form (Serialize's nMode 0), 0 the
    // long form (slot lists, sub-moves, the extra bytes); the gold amount is clamped as Serialize does.
    void Read(CMsgStreamBuffer* pMsg, int nMode);
    // 0x871940 (index ItemMoveTypeToContainerKinds, stdcall): the slot areas (the original's window
    // ids: 70 inventory, 71 equipment, 19 storage, ...) the item leaves and enters. Kinds the operation
    // does not name are left as they are.
    void GetContainerKinds(BYTE* pbyFrom, BYTE* pbyTo) const;

    BYTE   byOperation;                // +0x000 the operation code (0xFF after Reset; 42 a summon scroll)
    BYTE   by001;                      // +0x001 6 after Reset; never serialised
    BYTE   by002;                      // +0x002 the first byte of operations 8 / 0x13 / 0x18 / 0x2B
    BYTE   bySlotFrom;                 // +0x003 the first slot (the source of a move)
    BYTE   bySlotTo;                   // +0x004 the second slot (the destination of a move; the item
                                       //        slot of operation 42)
    BYTE   abyPad005[1];
    WORD   wQuantity;                  // +0x006 the item count of the operation
    BYTE   by008;                      // +0x008 0xFF after Reset; the long form of operations 0xE / 0xF
    BYTE   abyPad009[3];
    DWORD  dwObjectId;                 // +0x00C the object the operation goes to (written last by most
                                       //        short forms)
    BYTE   by010;                      // +0x010 0xFF after Reset; operations 9 / 0x14 / 0x22 (long form)
    BYTE   abyPad011[1];
    WORD   w012;                       // +0x012 operation 0x18
    BYTE   by014;                      // +0x014 operation 0x18
    BYTE   abyPad015[3];
    LVector<SItemOperation>::Type vecSubOperations;   // +0x018 the moves the long form of operations
                                                      //        0 / 0x23 / 0x24 / 0x2B carries
    DWORD  dw028;                      // +0x028
    DWORD  dw02C;                      // +0x02C
    DWORD  dwCosId;                    // +0x030 the COS of operations 0x10 .. 0x14
    DWORD  dw034;                      // +0x034 operation 0x1C
    DWORD  dw038;                      // +0x038
    WORD   wStorageServerId;           // +0x03C the NPC storage window of area 82 (CIF_NPCWindow::
                                       //        FindStorageWindow)
    WORD   w03E;                       // +0x03E
    BYTE   by040;                      // +0x040 operation 0x29 (long form)
    BYTE   abyPad041[3];
    DWORD  dw044;                      // +0x044 operations 0x28 / 0x29
    DWORD  adw048[6];                  // +0x048 .. +0x05F zeroed by Reset
    DWORD  dw060;                      // +0x060
    LVector<BYTE>::Type  vecSlots;     // +0x064 the slot list of operations 8 / 0x13 / 0x18 / 0x2B
    LVector<SItemSlotCount>::Type vecSlotCounts;   // +0x074 the extra (slot, count) pairs of operation
                                                   //        0x2B (long form of Read)
    DWORD  dw084;                      // +0x084
    SPackagePaymentData payment;       // +0x088 the prices (allPrice[0]: the gold amount, clamped by
                                       //        Serialize; allPrice[4]: operation 0x18)
    DWORD  dw0E8;                      // +0x0E8
    DWORD  dw0EC;                      // +0x0EC
    DWORD  dw0F0;                      // +0x0F0 operation 0x17
    LString strName;                   // +0x0F4 operation 0x18 (short form)

private:
    // The inlined loops of Read: the sub-moves (operations 0 / 0x23 / 0x24) and the slot list
    // (operations 8 / 0x13 / 0x18 / 0x2B).
    void ReadSubMoves(CMsgStreamBuffer& msg);
    void ReadSlots(CMsgStreamBuffer& msg);
};

C_ASSERT(sizeof(SItemOperation) == 0x110);
C_ASSERT(offsetof(SItemOperation, bySlotFrom)       == 0x003);
C_ASSERT(offsetof(SItemOperation, bySlotTo)         == 0x004);
C_ASSERT(offsetof(SItemOperation, wQuantity)        == 0x006);
C_ASSERT(offsetof(SItemOperation, by008)            == 0x008);
C_ASSERT(offsetof(SItemOperation, dwObjectId)       == 0x00C);
C_ASSERT(offsetof(SItemOperation, by010)            == 0x010);
C_ASSERT(offsetof(SItemOperation, w012)             == 0x012);
C_ASSERT(offsetof(SItemOperation, by014)            == 0x014);
C_ASSERT(offsetof(SItemOperation, vecSubOperations) == 0x018);
C_ASSERT(offsetof(SItemOperation, dwCosId)          == 0x030);
C_ASSERT(offsetof(SItemOperation, wStorageServerId) == 0x03C);
C_ASSERT(offsetof(SItemOperation, by040)            == 0x040);
C_ASSERT(offsetof(SItemOperation, dw044)            == 0x044);
C_ASSERT(offsetof(SItemOperation, vecSlots)         == 0x064);
C_ASSERT(offsetof(SItemOperation, vecSlotCounts)    == 0x074);
C_ASSERT(offsetof(SItemOperation, payment)          == 0x088);
C_ASSERT(offsetof(SItemOperation, dw0F0)            == 0x0F0);
C_ASSERT(offsetof(SItemOperation, strName)          == 0x0F4);

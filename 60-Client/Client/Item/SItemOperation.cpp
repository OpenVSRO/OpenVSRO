#include "SItemOperation.h"
#include "Client/Net/MsgStreamBuffer.h"                    // CMsgStreamBuffer

namespace
{
    const __int64 kMaxGoldShop    = 100000000;   // 1e8: operations 0x0A and 0x18
    const __int64 kMaxGoldDefault = 1000000000;  // 1e9: every other operation

    // The payment device whose price carries the gold amount; the one of operation 0x18's price.
    const int kGoldDevice = 0;
    const int kMallPointDevice = 4;
    const DWORD kDeviceKindMall = 3;              // GetPaymentDeviceKinds: kind 3

    // The inventory slots follow the 13 equipment slots; 0xFE: any free slot (operations 6 / 0x1C).
    const BYTE INVENTORY_FIRST_SLOT = 13;
    const BYTE INVENTORY_END_SLOT   = 112;
    const BYTE SLOT_ANY             = 0xFE;

    // The inventory window's slot bySlot is an inventory slot (70) or an equipment slot (71).
    BYTE InventoryArea(BYTE bySlot)
    {
        return (bySlot >= INVENTORY_FIRST_SLOT && bySlot < INVENTORY_END_SLOT) ? SItemOperation::AREA_INVENTORY : SItemOperation::AREA_EQUIPMENT;
    }

    // The long form of the inventory moves: the operation byte of the owner, then each sub-move's
    // slots and count (0x7923A0, operations 0 / 0x23 / 0x24).
    void WriteSubMoves(CMsgStreamBuffer& msg, const SItemOperation& op)
    {
        BYTE byCount = (BYTE)op.vecSubOperations.size();
        msg << byCount;
        for ( unsigned int i = 0; i < op.vecSubOperations.size(); ++i )
        {
            const SItemOperation& sub = op.vecSubOperations[i];
            msg << op.byOperation << sub.bySlotFrom << sub.bySlotTo << sub.wQuantity;
        }
    }
}

// 0x795020
SItemOperation::SItemOperation()
{
    payment.Reset();
    Reset();
}

// 0x790400
SItemOperation::~SItemOperation()
{
    vecSubOperations.clear();
}

// 0x794F70
void SItemOperation::Reset()
{
    byOperation = 0xFF;
    by001       = 6;
    by002       = 0xFF;
    bySlotTo    = 0xFF;
    bySlotFrom  = 0xFF;
    wQuantity   = 0;
    payment.Reset();
    dw0EC       = 0;
    dw0F0       = 0;
    by008       = 0xFF;
    dwObjectId  = 0;
    w012        = 0;
    by014       = 0;
    dw0E8       = 0;
    dw028       = 0;
    dw02C       = 0;
    vecSubOperations.clear();
    dw038 = 0;
    wStorageServerId = 0;
    w03E = 0;
    by040 = 0;
    abyPad041[0] = abyPad041[1] = abyPad041[2] = 0;    // the original zeroes +0x40 as a DWORD
    dw044 = 0;
    for ( int i = 0; i < 6; ++i )
        adw048[i] = 0;
    dwCosId = 0;
    dw034   = 0;
    by010   = 0xFF;
}

// 0x7923A0
void SItemOperation::Serialize(CMsgStreamBuffer* pMsg, int nMode)
{
    CMsgStreamBuffer& msg = *pMsg;
    msg << byOperation;

    // The gold amount (price of device 0) is clamped to [0, 1e8] for operations 0x0A / 0x18 and to
    // [0, 1e9] otherwise; it is stored back (with the device bit) unless device 0 is a mall device
    // that already has a price.
    const __int64 nMax = (byOperation == 0x0A || byOperation == 0x18) ? kMaxGoldShop : kMaxGoldDefault;
    __int64 nGold = payment.allPrice[kGoldDevice];
    if ( nGold < 0 )
        nGold = 0;
    else if ( nGold >= nMax )
        nGold = nMax;
    if ( GetPaymentDeviceKinds()[kGoldDevice] != kDeviceKindMall || !payment.GetKind3Price() )
    {
        payment.dwDeviceMask |= 1u << kGoldDevice;
        payment.allPrice[kGoldDevice] = nGold;
    }

    const BOOL bLong = (nMode == 1);
    switch ( byOperation )
    {
    case 0x00:
    case 0x10:
        if ( byOperation == 0x10 )
            msg << dwCosId;
        msg << bySlotFrom << bySlotTo << wQuantity;
        if ( bLong && byOperation == 0x00 )
            WriteSubMoves(msg, *this);
        break;

    case 0x01:
    case 0x1D:
        msg << bySlotFrom << bySlotTo << wQuantity;
        if ( !bLong )
            msg << dwObjectId;
        break;

    case 0x02:
    case 0x03:
    case 0x1E:
    case 0x1F:
        msg << bySlotFrom << bySlotTo;
        if ( !bLong )
            msg << dwObjectId;
        break;

    case 0x04:
        msg << bySlotFrom;
        if ( bLong )
            msg << bySlotTo;
        break;

    case 0x05:
        msg << bySlotFrom;
        break;

    case 0x06:
    case 0x11:
    case 0x1C:
        if ( byOperation == 0x11 )
            msg << dwCosId;
        else if ( byOperation == 0x1C )
            msg << dw034;
        if ( bLong )
            msg << bySlotTo;
        else
            msg << dwObjectId;
        break;

    case 0x07:
    case 0x12:
    case 0x17:
        if ( byOperation == 0x12 )
            msg << dwCosId;
        if ( byOperation == 0x17 )
            msg << dw0F0;
        msg << bySlotFrom;
        break;

    case 0x08:
    case 0x13:
    case 0x2B:
        if ( byOperation == 0x13 )
            msg << dwCosId;
        if ( !bLong )
        {
            msg << by002 << bySlotFrom << wQuantity << dwObjectId;
            break;
        }
        {
            const BYTE byCount = (BYTE)vecSlots.size();
            msg << by002 << bySlotFrom << byCount;
            for ( int i = 0; i < byCount; ++i )
                msg << vecSlots[i];
            msg << wQuantity;
            if ( byOperation == 0x2B )
            {
                const BYTE bySubCount = (BYTE)vecSubOperations.size();
                msg << bySubCount;
                for ( BYTE j = 0; j < bySubCount; ++j )
                {
                    const SItemOperation& sub = vecSubOperations[j];
                    msg << sub.bySlotFrom << sub.wQuantity;
                }
            }
        }
        break;

    case 0x09:
    case 0x14:
        if ( byOperation == 0x14 )
            msg << dwCosId;
        msg << bySlotFrom << wQuantity << dwObjectId;
        if ( bLong )
            msg << by010;
        break;

    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x0D:
    case 0x20:
    case 0x21:
        msg << payment.allPrice[kGoldDevice];
        break;

    case 0x0E:
    case 0x15:
        msg << bySlotTo;
        if ( bLong )
            msg << by008;
        break;

    case 0x0F:
    case 0x16:
        msg << bySlotFrom;
        if ( bLong )
            msg << by008;
        break;

    case 0x18:
        if ( bLong )
        {
            const BYTE byCount = (BYTE)vecSlots.size();
            msg << w012 << by014 << by002 << bySlotFrom << byCount;
            for ( LVector<BYTE>::Type::const_iterator it = vecSlots.begin(); it != vecSlots.end(); ++it )
                msg << *it;
            msg << wQuantity;
        }
        else
        {
            msg << w012 << by014 << by002 << bySlotFrom << strName << wQuantity
                << payment.allPrice[4] << dwObjectId;
        }
        break;

    case 0x1A:
    case 0x1B:
        msg << dwObjectId << bySlotFrom << bySlotTo;
        break;

    case 0x22:
        if ( bLong )
            msg << bySlotTo << by010 << wQuantity;
        break;

    case 0x23:
    case 0x24:
        msg << bySlotFrom << bySlotTo;
        if ( bLong )
        {
            msg << wQuantity;
            WriteSubMoves(msg, *this);
        }
        break;

    case 0x28:
        msg << dw044;
        // fall through
    case 0x27:
        msg << bySlotFrom << bySlotTo << wQuantity;
        break;

    case 0x29:
        if ( bLong )
            msg << by040 << dw044 << wQuantity;
        break;

    case 0x2A:
        msg << bySlotTo;
        break;

    default:
        break;
    }
}

// 0x87EB50 (index ReadItemMoveInfo)
void SItemOperation::Read(CMsgStreamBuffer* pMsg, int nMode)
{
    CMsgStreamBuffer& msg = *pMsg;
    const BOOL bShort = (nMode == 1);
    msg >> byOperation;
    switch ( byOperation )
    {
    case 0x00:
    case 0x10:
        if ( byOperation == 0x10 )
            msg >> dwCosId;
        msg >> bySlotFrom >> bySlotTo >> wQuantity;
        if ( !nMode && !byOperation )
            ReadSubMoves(msg);
        break;

    case 0x01:
    case 0x1D:
        msg >> bySlotFrom >> bySlotTo >> wQuantity;
        if ( bShort )
            msg >> dwObjectId;
        break;

    case 0x02:
    case 0x03:
    case 0x1E:
    case 0x1F:
        msg >> bySlotFrom >> bySlotTo;
        if ( bShort )
            msg >> dwObjectId;
        break;

    case 0x04:
        msg >> bySlotFrom;
        if ( !bShort )
            msg >> bySlotTo;
        break;

    case 0x05:
        msg >> bySlotFrom;
        break;

    case 0x06:
    case 0x11:
    case 0x1C:
        if ( byOperation == 0x11 )
            msg >> dwCosId;
        else if ( byOperation == 0x1C )
            msg >> dw034;
        if ( bShort )
            msg >> dwObjectId;
        else
            msg >> bySlotTo;
        break;

    case 0x07:
    case 0x12:
    case 0x17:
        if ( byOperation == 0x12 )
            msg >> dwCosId;
        if ( byOperation == 0x17 )
            msg >> dw0F0;
        msg >> bySlotFrom;
        break;

    case 0x08:
    case 0x13:
    case 0x2B:
        if ( byOperation == 0x13 )
            msg >> dwCosId;
        if ( bShort )
        {
            msg >> by002 >> bySlotFrom >> wQuantity >> dwObjectId;
            break;
        }
        msg >> by002 >> bySlotFrom;
        ReadSlots(msg);
        msg >> wQuantity;
        if ( byOperation == 0x2B )
        {
            BYTE byCount = 0;
            msg >> byCount;
            for ( BYTE i = 0; i < byCount; ++i )
            {
                SItemSlotCount entry;
                entry.bySlot = 0xFF;
                entry.wCount = 0;
                msg >> entry.bySlot >> entry.wCount;
                vecSlotCounts.push_back(entry);
            }
        }
        break;

    case 0x09:
    case 0x14:
        if ( byOperation == 0x14 )
            msg >> dwCosId;
        msg >> bySlotFrom >> wQuantity >> dwObjectId;
        if ( !nMode )
            msg >> by010;
        break;

    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x0D:
    case 0x20:
    case 0x21:
    {
        __int64 nGold = 0;
        msg >> nGold;
        payment.SetPrice(kGoldDevice, nGold);
        break;
    }

    case 0x0E:
    case 0x15:
        msg >> bySlotTo;
        if ( !nMode )
            msg >> by008;
        break;

    case 0x0F:
    case 0x16:
        msg >> bySlotFrom;
        if ( !nMode )
            msg >> by008;
        break;

    case 0x18:
        msg >> w012 >> by014 >> by002 >> bySlotFrom;
        if ( bShort )
        {
            __int64 nPrice = 0;
            msg >> strName >> wQuantity >> nPrice;
            msg >> dwObjectId;
            payment.SetPrice(kMallPointDevice, nPrice);
        }
        else
        {
            ReadSlots(msg);
            msg >> wQuantity;
        }
        break;

    case 0x1A:
    case 0x1B:
        msg >> dwObjectId >> bySlotFrom >> bySlotTo;
        break;

    case 0x22:
        if ( !nMode )
            msg >> bySlotTo >> by010 >> wQuantity;
        break;

    case 0x23:
    case 0x24:
        msg >> bySlotFrom >> bySlotTo;
        if ( !bShort )
        {
            msg >> wQuantity;
            ReadSubMoves(msg);
        }
        break;

    case 0x28:
        msg >> dw044;
        // fall through
    case 0x27:
        msg >> bySlotFrom >> bySlotTo >> wQuantity;
        break;

    case 0x29:
        if ( !nMode )
            msg >> bySlotFrom >> dw044 >> wQuantity;
        break;

    case 0x2A:
        msg >> bySlotTo;
        break;

    default:
        break;
    }

    // The gold amount (price of device 0) is clamped as Serialize does it.
    const __int64 nMax = (byOperation == 0x0A || byOperation == 0x18) ? kMaxGoldShop : kMaxGoldDefault;
    __int64 nGold = payment.allPrice[kGoldDevice];
    if ( nGold < 0 )
        nGold = 0;
    else if ( nGold >= nMax )
        nGold = nMax;
    payment.SetPrice(kGoldDevice, nGold);
}

// The long form's sub-moves (0x87EB50, operations 0 / 0x23 / 0x24): a count, then each move's
// operation, slots and count.
void SItemOperation::ReadSubMoves(CMsgStreamBuffer& msg)
{
    BYTE byCount = 0;
    msg >> byCount;
    for ( BYTE i = 0; i < byCount; ++i )
    {
        SItemOperation sub;
        msg >> sub.byOperation >> sub.bySlotFrom >> sub.bySlotTo >> sub.wQuantity;
        vecSubOperations.push_back(sub);   // 0x87EAA0
    }
}

// The long form's slot list (0x87EB50, operations 8 / 0x13 / 0x18 / 0x2B): a count, then the slots.
void SItemOperation::ReadSlots(CMsgStreamBuffer& msg)
{
    BYTE byCount = 0;
    msg >> byCount;
    for ( BYTE i = 0; i < byCount; ++i )
    {
        BYTE bySlot = 0;
        msg >> bySlot;
        vecSlots.push_back(bySlot);        // 0x878A40
    }
}

// 0x871940 (index ItemMoveTypeToContainerKinds, stdcall)
void SItemOperation::GetContainerKinds(BYTE* pbyFrom, BYTE* pbyTo) const
{
    switch ( byOperation )
    {
    case 0x00: *pbyFrom = InventoryArea(bySlotFrom); *pbyTo = InventoryArea(bySlotTo); break;
    case 0x01: *pbyFrom = AREA_STORAGE;             *pbyTo = AREA_STORAGE;             break;
    case 0x02: *pbyFrom = InventoryArea(bySlotFrom); *pbyTo = AREA_STORAGE;             break;
    case 0x03: *pbyFrom = AREA_STORAGE;             *pbyTo = InventoryArea(bySlotTo);   break;
    case 0x04: *pbyFrom = InventoryArea(bySlotFrom); *pbyTo = AREA_EXCHANGE;            break;
    case 0x05: *pbyFrom = AREA_EXCHANGE;            *pbyTo = AREA_INVENTORY;           break;
    case 0x06:
    case 0x1C:
        *pbyFrom = AREA_GROUND;
        *pbyTo   = (bySlotTo == SLOT_ANY) ? AREA_INVENTORY : InventoryArea(bySlotTo);
        break;
    case 0x07: *pbyFrom = InventoryArea(bySlotFrom); *pbyTo = AREA_GROUND;              break;
    case 0x08:
    case 0x2B: *pbyFrom = AREA_NPC_SHOP;            *pbyTo = InventoryArea(bySlotTo);   break;
    case 0x09: *pbyFrom = InventoryArea(bySlotFrom); *pbyTo = AREA_NPC_SHOP;            break;
    case 0x0A: *pbyFrom = AREA_GROUND;              *pbyTo = AREA_GROUND;              break;
    case 0x0B: *pbyFrom = AREA_STORAGE;             *pbyTo = AREA_INVENTORY;           break;
    case 0x0C: *pbyFrom = AREA_INVENTORY;           *pbyTo = AREA_STORAGE;             break;
    case 0x0D: *pbyFrom = AREA_INVENTORY;           *pbyTo = AREA_EXCHANGE;            break;
    case 0x0E: *pbyFrom = AREA_3;                   *pbyTo = AREA_INVENTORY;           break;
    case 0x0F: *pbyFrom = InventoryArea(bySlotFrom); *pbyTo = AREA_3;                   break;
    case 0x10: *pbyFrom = AREA_COS;                 *pbyTo = AREA_COS;                 break;
    case 0x11: *pbyFrom = AREA_GROUND;              *pbyTo = AREA_COS;                 break;
    case 0x12: *pbyFrom = AREA_COS;                 *pbyTo = AREA_GROUND;              break;
    case 0x13: *pbyFrom = AREA_NPC_SHOP;            *pbyTo = AREA_COS;                 break;
    case 0x14: *pbyFrom = AREA_COS;                 *pbyTo = AREA_NPC_SHOP;            break;
    case 0x15: *pbyFrom = AREA_3;                   *pbyTo = AREA_COS;                 break;
    case 0x16: *pbyFrom = AREA_COS;                 *pbyTo = AREA_3;                   break;
    case 0x18:
        // (Outside the inventory slots the destination is left as it is.)
        *pbyFrom = AREA_ITEM_MALL;
        if ( bySlotTo >= INVENTORY_FIRST_SLOT && bySlotTo < INVENTORY_END_SLOT )
            *pbyTo = AREA_INVENTORY;
        break;
    case 0x1A: *pbyFrom = AREA_COS;                 *pbyTo = AREA_INVENTORY;           break;
    case 0x1B: *pbyFrom = AREA_INVENTORY;           *pbyTo = AREA_COS;                 break;
    case 0x1D: *pbyFrom = AREA_GUILD_STORAGE;       *pbyTo = AREA_GUILD_STORAGE;       break;
    case 0x1E:
    case 0x20: *pbyFrom = AREA_INVENTORY;           *pbyTo = AREA_GUILD_STORAGE;       break;
    case 0x1F:
    case 0x21: *pbyFrom = AREA_GUILD_STORAGE;       *pbyTo = AREA_INVENTORY;           break;
    case 0x22: *pbyFrom = AREA_SOLD_ITEMS;          *pbyTo = AREA_INVENTORY;           break;
    case 0x23: *pbyFrom = AREA_AVATAR;              *pbyTo = AREA_INVENTORY;           break;
    case 0x24: *pbyFrom = AREA_INVENTORY;           *pbyTo = AREA_AVATAR;              break;
    case 0x27:
    case 0x28:
    case 0x29: *pbyFrom = AREA_EXCHANGE;            *pbyTo = AREA_INVENTORY;           break;
    default:
        break;
    }
}

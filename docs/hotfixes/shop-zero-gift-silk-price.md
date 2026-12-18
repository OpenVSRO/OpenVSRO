# Zero gift silk / silk point price no longer takes over silk payments

## Symptom and cause

An item mall item priced in silk could be bought while the player's own silk stayed untouched:
the purchase emptied the gift silk instead, and with no gift silk left it failed.

`_RefPricePolicyOfItem` holds one row per payment device of a package. Many shards carry rows
of `PaymentDevice` 4 (gift silk) or 16 (silk point) with `Cost` 0 next
to the real silk row (device 2). `RefPackageItem::ValidateCost` (SR_ShardManager 0x495650) registers
every row as a price, so the package also lists gift silk / silk point as accepted currencies.
`CGShop::CheckPayment` (SR_GameServer 0x617360) then takes the silk price from the gift silk /
silk points first.

## Changes

`RefPackageItem::ValidateCost` ignores a gift silk or silk point row whose `Cost` is 0, so that
row adds no currency to the package. Every other row is registered as before.

## Preserved behavior and limits

A non-zero gift silk or silk point price still works as in the original. The reference data is
not changed; deleting the zero rows from `_RefPricePolicyOfItem` has the same effect without the
code change.

## Changed source files

- `SilkroadOnline/Server/ServerCommon/RefDataShop.cpp`

## Validation

On a farm with the zero rows, buying a silk item emptied the gift silk before the change; after
it the silk was charged and the gift silk stayed.

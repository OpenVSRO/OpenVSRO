# Database scripts

Scripts for the official vSRO 1.188 databases. They fix database objects that the official
package ships broken or in the wrong database. The servers behave the same way with the original
binaries and with this rewrite. The file name says which database a script goes to (`shard` or
`account`). Each script can be run again on the same database.

Rules:

- A procedure Joymax made is copied byte for byte from the official vSRO package. Nothing is
  rewritten, with two exceptions: SQL-003 adds a view for a table that no official database has,
  and SQL-005 changes one line of an official procedure that cannot work as shipped.
- Data is added only when the official package is missing it; the starting value is written down.

| Script | Database | What it does |
|---|---|---|
| [SQL-001](SQL-001_shard_ExistsServiceOffRentItem.sql) | shard | Joymax's `_ExistsServiceOffRentItem`. The package ships it in the account database, but its body reads `_Items` and `_RefRentItem` of the shard database. The ShardManager calls it on the shard database at start-up, so the call fails and `InitGameWorld` asserts (and writes a minidump) on every start, and the rental check never runs. |
| [SQL-002](SQL-002_account_WriteOutResetPlayTime.sql) | account | The one row of `_WriteOutResetPlayTime` (`LatestResetTime = 1`, "never reset"). The table ships empty, so the GlobalManager asserts when the FarmManager links, resets every user's play time on every start instead of once a day, and its daily `update` changes no row. |
| [SQL-003](SQL-003_account_sr_member1.sql) | account | A view `sr_member1` (JID and account name over `TB_User`). `_RegisterPunishment` and `_UpdatePunishment` read the account name from it, and no vSRO database has it. Without it, an SMC punishment is recorded but never applied (no `_BlockedUser` row) and cannot be changed or lifted. |
| [SQL-005](SQL-005_shard_SMC_EDIT_TRIJOB.sql) | shard | `_SMC_EDIT_TRIJOB` with `SELECT @CharID = CharID` instead of `SELECT CharID`. As shipped, `@CharID` stays NULL, so every Trijob edit from the SMC fails (-2). |

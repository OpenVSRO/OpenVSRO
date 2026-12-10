# Bugs found in the original binaries

The rewrite began as a behavior-preserving port, and this catalog records issues discovered
during that work. Some listed issues have since been fixed in the rewrite; consult each record
and the implementation status before assuming the behavior is still present. Bug comments in
source identify relevant paths where they remain useful.

One file per bug: where it is (module, address, rewrite file), what the original does, what
that causes, and a suggested fix. Severity is a rough guess: **crash** (can take the process
down), **wrong** (wrong result or lost data), **minor** (cosmetic, leak, dead code).

| ID | Area | Severity | Summary |
|---|---|---|---|
| [BSNET-001](BSNET-001.md) | CMsg | wrong | Original string writers omitted the 2-byte length prefix when clamping; rewrite accounts for it |
| [BSNET-002](BSNET-002.md) | CMsg | crash | Original short-read process crash; rewrite's protected dispatch drops the session |
| [BSNET-003](BSNET-003.md) | CMsg | wrong | Original pop-back string reads returned without reading; rewrite now fails explicitly |
| [BSNET-004](BSNET-004.md) | CMsg | minor | Constructor copies an uninitialised pointer into the WSABUF (overwritten right after) |
| [CL-001](CL-001.md) | sro_client LogViewer | minor | Saved log lines are cut at 49 characters (EM_GETLINE size word written as the text "1") |
| [CL-002](CL-002.md) | sro_client LogViewer | crash | Original close used the deleted viewer; rewrite snapshots HWND before DestroyWindow |
| [CL-003](CL-003.md) | sro_client LogViewer | crash | Original CloseAll incremented an erased node; rewrite advances before close |
| [CL-004](CL-004.md) | sro_client text parser | minor | Wide sign test looks at the low byte only |
| [CL-005](CL-005.md) | sro_client text parser | wrong | ReadDouble exponent and validity flag handling |
| [CL-006](CL-006.md) | sro_client string conversion | crash | Original failed conversion underflowed the output size; rewrite returns empty on failure |
| [CL-007](CL-007.md) | sro_client CTga | minor | Loading into a filled image leaks the old pixels |
| [CL-008](CL-008.md) | sro_client CTga | wrong | TGA row order bit and run-length packets crossing a row |
| [CL-009](CL-009.md) | sro_client CTga | wrong | Save writes 4 * width bytes per row whatever the bit depth |
| [CL-010](CL-010.md) | sro_client CLDibMem | minor | Create leaks the window DC on its failure paths |
| [CL-011](CL-011.md) | sro_client CLDibMem | crash | Original zero-step division; rewrite now normalizes non-positive step counts |
| [CL-012](CL-012.md) | sro_client CLDibMem | minor | The destructor clears the handles before releasing them |
| [CL-013](CL-013.md) | sro_client CArrayList | crash | Original Remove lacked a range check; rewrite rejects invalid indices |
| [CL-014](CL-014.md) | sro_client CItemReuseDelayManager | minor | The delay rate divides by a zero total time |
| [CL-0930](CL-0930.md) | sro_client CLDDRAW | minor | ReleaseDirectDraw clears the DirectDraw pointer before releasing it (leak; unreachable) |
| [CL-0931](CL-0931.md) | sro_client CLDDRAW | minor | Lock passes sizeof(DDSURFACEDESC) as the DDSURFACEDESC2 size (lock fails; unreachable) |
| [CL-0960](CL-0960.md) | sro_client CMsgStreamBuffer | crash | Original negative-size `memcpy`; rewrite clamps negative constructor sizes to zero |
| [CL-0961](CL-0961.md) | sro_client CMsgStreamBuffer | minor | Data constructor leaves no trailing node on an exact 4096 multiple, unlike WriteBytes |
| [CL-0962](CL-0962.md) | sro_client CMsgStreamBuffer | minor | Destructor frees the chain but leaves `m_pHead` dangling |
| [CL-0963](CL-0963.md) | sro_client CMsgStreamBuffer | wrong | Original read bound check allowed negative/overflow sizes; rewrite uses safe bounds and validates nodes |
| [CL-0964](CL-0964.md) | sro_client CMsgStreamBuffer | minor | WriteBytes ignores a negative size silently and never bounds W |
| [CL-0965](CL-0965.md) | sro_client CMsgStreamBuffer | minor | WriteBytes allocates a spare empty node when a write fills exactly 4096 bytes |
| [CL-0966](CL-0966.md) | sro_client CMsgStreamBuffer | wrong | DumpContents restores the read offset but leaves the current node stale |
| [CL-0967](CL-0967.md) | sro_client CClientMsg | minor | ReleaseMessageStream returns an uninitialized value for a null stream |
| [CL-0968](CL-0968.md) | sro_client CClientMsg | minor | Destructor drains the receive list only; streams left in the send list leak |
| [DB-005](DB-005.md) | Database | wrong | Delete by key executes only the WHERE clause |
| [DL-002](DL-002.md) | DownloadServer | wrong | `USER_LIMIT` counts every engine session, server connections included |
| [FM-001](FM-001.md) | FarmManager (2007 framework) | wrong | A refused second cord session is still treated as established; patch data dropped and handshake replies sent to the closed session |
| [FM-002](FM-002.md) | FarmManager (2007 framework) | wrong | Without a cord, the 0x6005 query lists every body the server cannot reach |
| [FWAPP-003](FWAPP-003.md) | Server app | wrong | Private-address test compares bit subsets instead of prefixes |
| [FWAPP-011](FWAPP-011.md) | Server app | wrong | The patch-file directory is formatted but never appended |
| [FWUTIL-007](FWUTIL-007.md) | Date/time | wrong | Local smalldatetime ignores daylight saving time |
| [GFX-001](GFX-001.md) | GFXFileManager | crash | Original command-line overflow; rewrite uses the bounded host executable path |
| [GFX-002](GFX-002.md) | GFXFileManager | crash | Original full-table NULL dereference; rewrite rejects registration and fails opens safely |
| [GFX-003](GFX-003.md) | GFXFileManager | minor | Original shared counter drift; rewrite resets slots and counts OpenFindData |
| [GFX-004](GFX-004.md) | GFXFileManager | wrong | Original refused OpenFindData left an entry; rewrite validates before allocating |
| [GFX-005](GFX-005.md) | GFXFileManager | minor | `OpenFile` now reports unsupported access modes distinctly |
| [GFX-006](GFX-006.md) | GFXFileManager | crash | `GetFileName` uses per-open lock state and bounded output; unlock is refused while cached-name handles remain open |
| [GFX-007](GFX-007.md) | GFXFileManager | minor | The page cache now recycles at its configured limit |
| [GFX-008](GFX-008.md) | GFXFileManager | wrong | Plain file-system enumeration skips names too long for `FM_FIND_DATA::szName` without overwriting metadata |
| [GFX-009](GFX-009.md) | GFXFileManager | minor | `ImportFile` closes the source handle when overwrite is off and the target exists |
| [GFX-010](GFX-010.md) | GFXFileManager | wrong | Import/ExportDirectory now return to the parent after an existing-target probe |
| [GFX-011](GFX-011.md) | GFXFileManager | minor | The file dialog rounds non-empty sub-1-KB files up to at least 1 KB |
| [GFX-012](GFX-012.md) | GFXFileManager | minor | Read-only and locked-state error texts now describe the actual conditions |
| [GFX-013](GFX-013.md) | GFXFileManager | minor | `MakeDirectoryPath` now displays the complete error text |
| [GW-002](GW-002.md) | Gateway | wrong | Shards without an AgentServer are skipped without truncating the map build |
| [GW-006](GW-006.md) | Gateway | minor | 0xA104 article count is capped consistently at 255 |
| [GWCERT-004](GWCERT-004.md) | Gateway cert | minor | Startup prepares the configured captcha image reserve before enabling the worker |
| [GWCERT-008](GWCERT-008.md) | Gateway cert | wrong | Yahoo age check reads the last value from its own field |
| [GWCERT-009](GWCERT-009.md) | Gateway cert | wrong | Joymax login-fail notice is sent only after its JID and URL are valid |
| [GWCERT-011](GWCERT-011.md) | Gateway cert | wrong | Captcha failure counts per address never reset |
| [GWCERT-012](GWCERT-012.md) | Gateway cert | minor | Certification handlers reject no-row query results before reading data |
| [MM-003](MM-003.md) | MachineManager | wrong | WM_CLOSE to a windowless module goes to MachineManager's own queue; the module is always killed after the timeout |
| [NET-003](NET-003.md) | NetEngine | wrong | `Connect` and `AddKeepAliveTarget` resolve the bind address but never use it |
| [NET-007](NET-007.md) | NetEngine | wrong | Failed socket attachment now rolls back the session slot and ID before notifying the caller |
| [NET-008](NET-008.md) | NetEngine | wrong | Resumed transfers now set and validate the per-context file position |
| [NET-011](NET-011.md) | NetEngine | wrong | Accepted peer addresses are validated and stored before session announcement |
| [NET-012](NET-012.md) | NetEngine | minor | Keep-alive reconnects run outside the keep-alive lock, then update matching entries |
| [SEC-001](SEC-001.md) | Security | wrong | Blowfish encryption now pads short and partial 8-byte blocks without out-of-range reads |
| [THREAD-005](THREAD-005.md) | Threads | crash | Task teardown now stops and joins workers before deleting jobs and thread managers |
| [SOCK-005](SOCK-005.md) | Sockets | crash | Datagrams without a message task now use single-owner receive cleanup |
| [AS-002](AS-002.md) | AgentServer | wrong | 0x220A now advances past zero session IDs and relays all remaining entries |
| [AS-005](AS-005.md) | AgentServer | minor | 0x6103 now rejects peer-address lookup failure without comparing against an unset address |
| [SM-002](SM-002.md) | SR_ShardManager DB records | minor | CHAR trimming now clears the first blank character, producing an empty string |
| [SM-003](SM-003.md) | SR_ShardManager DB records | minor | COS owner changes now mark database update group 3 |
| [SM-004](SM-004.md) | SR_ShardManager DB records | minor | Server event RewardID reset now marks update group 2 |
| [SM-009](SM-009.md) | SR_ShardManager reference data | minor | Siege guard, forge, summon, and reward rows now skip Service 0 |
| [SM-011](SM-011.md) | SR_ShardManager reference data | major | Out-of-service _RefRentItem rows are now freed and skipped |
| [SM-020](SM-020.md) | SR_ShardManager reference data | minor | Package-item currency validation now rejects kind 2 mixed with another kind |
| [SM-030](SM-030.md) | SR_ShardManager reference data | minor | Rejected _RefDropItemGroup rows are now freed instead of entering group 0 |
| [SM-031](SM-031.md) | SR_ShardManager reference data | major | Rejected _RefMonster_AssignedItemRndDrop rows are now freed and skipped |
| [SM-033](SM-033.md) | SR_ShardManager reference data | wrong | Customizing drop group 16 is now rejected before monster vector/Except overlap |
| [SM-083](SM-083.md) | SR_ShardManager shard DB | minor | SQL keyword table-name entries are now normalized to lowercase |
| [SM-101](SM-101.md) | SR_ShardManager climate | minor | Rain and snow rolls now clamp to 255 before BYTE storage |
| [SM-102](SM-102.md) | SR_ShardManager game worlds | minor | Reused game-world layers now replace or clear the create parameter list |
| [SM-111](SM-111.md) | SR_ShardManager association reputation | minor | Unknown temple codes now return -1 instead of Anubis |
| [SM-112](SM-112.md) | SR_ShardManager association reputation | minor | Haroeris equal-score draws now use ASSOC_WINNER_DRAW |
| [SM-114](SM-114.md) | SR_ShardManager guild siege authority | minor | Missing siege-authority members now return 0xFF and fail the check |
| [SM-132](SM-132.md) | SR_ShardManager schedules | minor | Schedule running copies now delete through a virtual base destructor |
| [SM-137](SM-137.md) | SR_ShardManager server events | minor | The delayed job heap is ordered by the delay, not by the due time |
| [SM-139](SM-139.md) | SR_ShardManager server events | major | A recycled CServerEvent cannot be attached again |
| [SM-145](SM-145.md) | SR_ShardManager schedules | minor | Running schedule copies are now deleted through their owning prototype |
| [SM-161](SM-161.md) | SR_ShardManager flag world | minor | Flag world level request keeps the JID of a participant who went offline |
| [SM-163](SM-163.md) | SR_ShardManager battle arena | minor | Party arena layer opened before the party members are looked up |
| [SM-164](SM-164.md) | SR_ShardManager battle arena | minor | Random arena team keeps the level of the removed member |
| [SM-165](SM-165.md) | SR_ShardManager battle arena | minor | Party and guild level lists are not cleared before the team building |
| [SM-200](SM-200.md) | SR_ShardManager guilds | minor | A guild level-up whose master is offline is answered as a failure |
| [SM-202](SM-202.md) | SR_ShardManager guilds | minor | The GP history clean-up result of a guild load is never checked |
| [SM-203](SM-203.md) | SR_ShardManager guilds | major | A guild war start that fails is answered as success or not at all |
| [SM-241](SM-241.md) | SR_ShardManager party matching | minor | The master's party matching notice names the requester |
| [SM-242](SM-242.md) | SR_ShardManager party matching | minor | A failed accepted party matching join keeps the entry locked |
| [SM-271](SM-271.md) | SR_ShardManager party matching | minor | A party matching entry that fails to write leaves bytes in the list page |
| [SM-273](SM-273.md) | SR_ShardManager training camps | minor | A failed accepted mentor application keeps the recruit entry locked |
| [SM-275](SM-275.md) | SR_ShardManager training camps | minor | Training camp honor points are cut to one byte |
| [SM-276](SM-276.md) | SR_ShardManager training camps | minor | A failed camp disband removes the members from the character map |
| [SM-277](SM-277.md) | SR_ShardManager votes | major | A reused vote keeps the tally of the previous vote |
| [SM-302](SM-302.md) | SR_ShardManager shard maintainer | minor | A failed revive statement is reported as a restored character |
| [SM-305](SM-305.md) | SR_ShardManager one-by-one processor | minor | Silk history queries leak their message in the group 3 divisions |
| [SM-316](SM-316.md) | SR_ShardManager admin queries | minor | The siege data answer counts requests it does not write |
| [SM-341](SM-341.md) | SR_ShardManager admin queries | major | Item edits put unchecked names from the item row into the statement |
| [SM-350](SM-350.md) | SR_ShardManager admin queries | minor | Some magic options replace the item description built so far |
| [SM-403](SM-403.md) | SR_ShardManager main process | minor | A failed character create is acknowledged twice |
| [SM-434](SM-434.md) | SR_ShardManager main process | minor | The temple request gets no answer when a temple has no schedule |
| [SM-435](SM-435.md) | SR_ShardManager main process | minor | The character rename answers the JID as error code |
| [SM-436](SM-436.md) | SR_ShardManager main process | minor | An unknown rename type leaks the answer |
| [GS-001](GS-001.md) | SR_GameServer main process | minor | The endless loop checker spins without sleeping until the main loop has run |
| [GS-004](GS-004.md) | SR_GameServer agent messages | wrong | CAgentMsg sends wrong client lists to agents with more than 1019 clients |
| [GS-005](GS-005.md) | SR_GameServer agent jobs | minor | The town return of AJStateChanger keeps the job alive |
| [GS-020](GS-020.md) | SR_GameServer client configuration | minor | Resetting the client configuration does not reset the option records |
| [GS-040](GS-040.md) | SR_GameServer reference data | minor | A random value of an empty parameter range is 0 instead of the minimum |
| [GS-041](GS-041.md) | SR_GameServer reference data | minor | The skill level cost uses a stale or uninitialised grade |
| [GS-060](GS-060.md) | SR_GameServer game | minor | The save progress line of the shutdown reads a missing argument |
| [GS-100](GS-100.md) | SR_GameServer buy-back | minor | A refused sale still drops the oldest buy-back item |
| [GS-161](GS-161.md) | SR_GameServer lobby | minor | A duplicated JID at the world exit deletes the other lobby entry and leaks the new one |
| [GS-180](GS-180.md) | SR_GameServer character data load | minor | The binding options of the avatar inventory are selected with the item columns |
| [GS-200](GS-200.md) | SR_GameServer database jobs | minor | The gold of a trade is logged only when it is negative |
| [GS-201](GS-201.md) | SR_GameServer database jobs | minor | A new COS record gets the maximum HP as its MP |
| [GS-202](GS-202.md) | SR_GameServer database jobs | wrong | COS operation 2 runs an uninitialized buffer as its statement |
| [GS-203](GS-203.md) | SR_GameServer database jobs | minor | AQ_GameWorld with a kind other than 0 / 1 runs an uninitialized buffer |
| [GS-204](GS-204.md) | SR_GameServer database jobs | minor | AQ_WhisperBlockingJob with an unknown kind formats an uninitialized procedure name |
| [GS-220](GS-220.md) | SR_GameServer database jobs | minor | AQ_BindOptionWithItem binds two parameters to a statement with one marker |
| [GS-230](GS-230.md) | SR_GameServer database jobs | wrong | AQ_QuestDataManager always passes operation 0 to _quest_manage |
| [GS-231](GS-231.md) | SR_GameServer database jobs | minor | DoWorkReceipt logs the source file name as the line number |
| [GS-260](GS-260.md) | SR_GameServer database jobs | wrong | The gold-only chest operation queues an unwritten statement |
| [GS-300](GS-300.md) | SR_GameServer log builder | minor | The guild text of a kill by a mercenary asserts on success |
| [GS-310](GS-310.md) | SR_GameServer transactions | minor | The counted unlock log swaps the query type and the lock count |
| [GS-311](GS-311.md) | SR_GameServer transactions | wrong | The training camp failure of a wait response loses the high byte of the error |
| [GS-312](GS-312.md) | SR_GameServer transactions | wrong | Game server transactions never time out |
| [GS-314](GS-314.md) | SR_GameServer stalls | minor | A stall sale whose job cannot be posted leaks the job |
| [GS-315](GS-315.md) | SR_GameServer stalls | minor | A failed stall sale job is logged as a failed post too |
| [GS-333](GS-333.md) | SR_GameServer open market | wrong | A partly failed receipt leaves goods marked as received |
| [GS-350](GS-350.md) | SR_GameServer open market | minor | The open market fee setters leak their copy of the value |
| [GS-353](GS-353.md) | SR_GameServer trades | minor | A trade whose exchange job cannot be posted leaks the job |
| [GS-354](GS-354.md) | SR_GameServer trades | minor | A failed exchange job is logged as a failed post too |
| [GS-370](GS-370.md) | SR_GameServer trades | minor | The pet abuse log of DealIt names the donor twice |
| [GS-371](GS-371.md) | SR_GameServer trades | wrong | DealIt stops in the middle of a trade and keeps what it moved |
| [GS-373](GS-373.md) | SR_GameServer trades | wrong | A close by an object that is no side deletes the trade but not the trade state |
| [GS-382](GS-382.md) | SR_GameServer log builder | minor | The item log serial of some operations is the BOOL of IsTeleportGate |
| [GS-383](GS-383.md) | SR_GameServer game objects | minor | The display text of a game object is formatted twice |
| [GS-390](GS-390.md) | SR_GameServer object factory | crash | The log of an unknown reference object reads the missing reference |
| [GS-391](GS-391.md) | SR_GameServer movers | minor | The destination mover passes the step pointer as the elapsed time of Turn |
| [GS-394](GS-394.md) | SR_GameServer movers | wrong | The destination mover compares angles without wrapping them |
| [GS-410](GS-410.md) | SR_GameServer skill objects | wrong | An area buff target in a far region keeps the buff |
| [GS-412](GS-412.md) | SR_GameServer items | minor | The item log text prints the 64-bit parameters with "%i64d" |
| [GS-430](GS-430.md) | SR_GameServer items | minor | The silk pet rent time of the summoner item drops the seconds |
| [GS-450](GS-450.md) | SR_GameServer expendable items | minor | The potion recovery queues an HP potion at full HP, an MP potion only below the maximum |
| [GS-452](GS-452.md) | SR_GameServer expendable items | minor | The siege summon monster failure log passes a std::string object to "%s" |
| [GS-471](GS-471.md) | SR_GameServer reference data | wrong | The value list lookup checks the wrong index (last entry never returned, index 0 throws) |
| [GS-473](GS-473.md) | SR_GameServer expendable items | wrong | The BFI1 notice reads a byte past the data stream |
| [GS-490](GS-490.md) | SR_GameServer characters | wrong | Slot 316 returns inside the bit 1 block, so the position notice of a player is never sent |
| [GS-491](GS-491.md) | SR_GameServer characters | wrong | The turn-based party share stalls on a member that is not on this game server |
| [GS-510](GS-510.md) | SR_GameServer automatic commands | minor | The second handler call of Update tests only kind > 5, so kind 0 would call the request time (latent) |
| [GS-511](GS-511.md) | SR_GameServer automatic commands | wrong | A skill range of exactly 10 is not added to the command ranges |
| [GS-514](GS-514.md) | SR_GameServer character messages | wrong | The move answer compares the direction with the destination position |
| [GS-515](GS-515.md) | SR_GameServer character messages | wrong | The alliance chat text is not cut to 128 characters |
| [GS-516](GS-516.md) | SR_GameServer character messages | wrong | "@ResetQuestData" only calls the GM check; nothing is reset |
| [GS-530](GS-530.md) | SR_GameServer storage | crash | The over-size log of CGStorage::Init reads the slot list without a NULL test |
| [GS-550](GS-550.md) | SR_GameServer storage | wrong | FindItemByDBID returns the last item of the range when nothing matches |
| [GS-553](GS-553.md) | SR_GameServer objects | minor | CanBorrow (slot 51) tests the flag bit 0x8 that the reference loader never sets |
| [GS-570](GS-570.md) | SR_GameServer event handlers | minor | The first read of every written game event argument asserts (cursor tested before the rewind) |
| [GS-590](GS-590.md) | SR_GameServer NPCs | wrong | Chat by proxy sends the BYTE arguments (kinds 4 / 5) as kind 3, a WORD |
| [GS-591](GS-591.md) | SR_GameServer NPCs | minor | Chat by proxy leaks the filled message on an unknown argument kind |
| [GS-592](GS-592.md) | SR_GameServer NPCs | minor | The gacha log names the win reward's item after a lose |
| [GS-611](GS-611.md) | SR_GameServer reference data | minor | The gacha codes "LOSE" and "WIN" are tested as prefixes |
| [GS-630](GS-630.md) | SR_GameServer COS | minor | A turn / stop command of a COS the queue refused is never released |
| [GS-631](GS-631.md) | SR_GameServer COS | wrong | A pet may give a picked item to a dead or far-away party member |
| [GS-671](GS-671.md) | SR_GameServer player | wrong | The camp buff list of the world entry counts other slots than its count |
| [GS-672](GS-672.md) | SR_GameServer player | minor | A failed inventory expansion leaks its database job |
| [GS-674](GS-674.md) | SR_GameServer player | wrong | Taking off a weapon swaps the base values of the parameters 35 and 36 |
| [GS-675](GS-675.md) | SR_GameServer player | wrong | An overflowing skill point gain sets the skill points to 0 |
| [GS-691](GS-691.md) | SR_GameServer player | minor | The level-up loop compares the row offset with 0x1B6, never reached |
| [GS-692](GS-692.md) | SR_GameServer player | minor | The type filter of the interaction NPC is half uninitialised |
| [GS-693](GS-693.md) | SR_GameServer player | wrong | The new guild ID of a player is stored without a dirty bit |
| [GS-694](GS-694.md) | SR_GameServer player | wrong | The failed package item job is read at the update offset of another job |
| [GS-695](GS-695.md) | SR_GameServer player | wrong | A changed nick name is not added to the name map |
| [GS-696](GS-696.md) | SR_GameServer player | wrong | The WORD of a package result is compared with two 32-bit codes |
| [GS-697](GS-697.md) | SR_GameServer player | wrong | The out-of-stock error of a package purchase is cut to a byte |
| [GS-698](GS-698.md) | SR_GameServer player | minor | The expand storage logs pass a 64-bit ID for a %d |
| [GS-711](GS-711.md) | SR_GameServer player | minor | AddItem_EXT logs the character name as a format string |
| [GS-712](GS-712.md) | SR_GameServer player | wrong | AddItem_EXT for a pet stacks the items in the player's inventory |
| [GS-714](GS-714.md) | SR_GameServer player | minor | Returning rented capsules takes messages it never gives back |
| [GS-715](GS-715.md) | SR_GameServer player | minor | A mutated item job that cannot be posted is lost |
| [GS-732](GS-732.md) | SR_GameServer tokens | wrong | A token search that finds nothing keeps the stacks of the last search |
| [GS-733](GS-733.md) | SR_GameServer teleport | wrong | The cart distance of a teleport can come from an unset vector |
| [GS-734](GS-734.md) | SR_GameServer teleport | wrong | A refused instance world is answered with the error code 1 |
| [GS-736](GS-736.md) | SR_GameServer teleport | wrong | A spawn teleport checks the last link when none starts an instance world |
| [GS-750](GS-750.md) | SR_GameServer COS manager | minor | The COSData entry of a cart that despawns with its dead owner is never freed |
| [GS-752](GS-752.md) | SR_GameServer COS manager | minor | A mercenary whose release fails loses its COSData entry without destroying it |
| [GS-771](GS-771.md) | SR_GameServer enchant | wrong | The magic stone assimilation always changes magic parameter 0 |
| [GS-772](GS-772.md) | SR_GameServer enchant | wrong | The magic stone assimilation can pick an attribute index past the item's attributes |
| [GS-773](GS-773.md) | SR_GameServer enchant | minor | The shield's PDStr / MDInt are logged without their fraction |
| [GS-774](GS-774.md) | SR_GameServer enchant | wrong | A magic assimilation is refused on an item whose parameters are full |
| [GS-790](GS-790.md) | SR_GameServer make-stuff | minor | The make-stuff factory frees the enchant objects without their destructors |
| [GS-792](GS-792.md) | SR_GameServer enchant | wrong | A weapon socket stone fits every item with TypeID4 3 .. 15 |
| [GS-793](GS-793.md) | SR_GameServer enchant | minor | The socket stone inserter reseeds the global random generator |
| [GS-810](GS-810.md) | SR_GameServer make-stuff | minor | The alchemy make-stuff objects leak the entry of a refused item |
| [GS-812](GS-812.md) | SR_GameServer make-stuff | minor | The material resolution object is freed without destroying its names |
| [GS-813](GS-813.md) | SR_GameServer make-stuff | wrong | The equipment resolution request lets avatar items through |
| [GS-831](GS-831.md) | SR_GameServer teleport | minor | The relayed teleport also answers 0xB05A {2, 1} after posting 0x7CE6 |
| [GS-832](GS-832.md) | SR_GameServer stall | minor | A blocked stall visit is answered with 0xB0B1 instead of 0xB0B3 |
| [GS-833](GS-833.md) | SR_GameServer party | minor | A party invite refused by the party manager is answered with 0xB060 instead of 0xB062 |
| [GS-834](GS-834.md) | SR_GameServer guild | minor | Guild disband answers its first 3 refusals with the kick answer 0xB0F4 |
| [GS-850](GS-850.md) | SR_GameServer training camp | minor | Original wrong refusal opcode; rewrite now answers with 0xB471 |
| [GS-851](GS-851.md) | SR_GameServer training camp | minor | Original wrong refusal opcode; rewrite now answers with 0xB474 |
| [GS-853](GS-853.md) | SR_GameServer GM command | minor | Original GM KillMob leak on unknown/non-monster target; rewrite fix is documented |
| [GS-854](GS-854.md) | SR_GameServer GM command | minor | Original duplicate-mode log; rewrite now records the previous mode |
| [GS-870](GS-870.md) | SR_GameServer event daemon | minor | Original ED_Job action leak; server rewrite uses type-aware deletion |
| [GS-872](GS-872.md) | SR_GameServer event daemon | minor | Original one-byte/DWORD mismatch; server rewrite now writes a DWORD |
| [GS-873](GS-873.md) | SR_GameServer storage | wrong | The cart range check of a specialty pick-up measures a zero vector and never fails |
| [GS-874](GS-874.md) | SR_GameServer storage | wrong | A dead or other-world party member can stay the receiver of a shared pick-up when last in the rotation |
| [GS-877](GS-877.md) | SR_GameServer storage | wrong | A failed 0x20 / 0x21 post rolls back the chest gold instead of the guild chest gold |
| [GS-890](GS-890.md) | SR_GameServer combat | minor | The player's slot 307 trade-state switch has no case for the open market search |
| [GS-894](GS-894.md) | SR_GameServer combat | minor | The COS refuses an out-of-sight target without writing the error code |
| [GS-910](GS-910.md) | SR_GameServer map | minor | CMap::OnTimeChanged reads the 0x3027 message's refcount after ReleaseMsg |
| [GS-930](GS-930.md) | SR_GameServer regions | wrong | CMsgBlock::SendToLayerPCs with layer 0xFFFF stops at the first layer without players |
| [GS-950](GS-950.md) | SR_GameServer regions | minor | CWorldMap::Release deletes the regions only for world 1; every other world's regions leak |
| [GS-971](GS-971.md) | SR_GameServer AI | minor | AI::CTactics::GetWanderDirection uses the Z component of the owner's direction as its angle |
| [GS-991](GS-991.md) | SR_GameServer AI | wrong | AI action 9 tests GetHPGrade() >= 0, always true, so monsters never call for help |
| [GS-1010](GS-1010.md) | SR_GameServer AI | minor | CRefClassFactory::Alloc's CLAMP re-reads the upper bound; with fewer than 4 IDs it grows by 1 and fails |
| [GS-1030](GS-1030.md) | SR_GameServer AI navigation | minor | CRefDungeon::GetBlock's out-of-range assert is inverted; a bad ID silently returns NULL |
| [GS-1031](GS-1031.md) | SR_GameServer AI navigation | wrong | CRefBlock::GetPortalPoints returns the current cell ID for an out-of-range cell instead of -1 |
| [GS-1050](GS-1050.md) | SR_GameServer AI | wrong | AI_GetDirectionSlot divides the angle by 180, so the slot is always 0 and places are handed out in a fixed order |
| [GS-1070](GS-1070.md) | SR_GameServer AI hive | minor | GetSlotValue: a random pick of 0 gives no spawn nest |
| [GS-1071](GS-1071.md) | SR_GameServer AI hive | minor | OnNestLeave clamps a pick % (n+1), so the last nest is chosen twice as often |
| [GS-1073](GS-1073.md) | SR_GameServer AI hive | wrong | UpdateSpawnRate divides by a MaxCount of 0 |
| [GS-1090](GS-1090.md) | SR_GameServer display window | minor | DrawEffects draws the effect text as a format string |
| [GS-1091](GS-1091.md) | SR_GameServer display window | minor | Create calls GetDeviceCaps on a DC it already released |
| [GS-1092](GS-1092.md) | SR_GameServer display window | minor | The ctor writes CharDrawOption_* values to the next free slot; one missing key shifts the rest |
| [GS-1093](GS-1093.md) | SR_GameServer display window | minor | DrawAI never advances the nearest-monster iterator; only the first monster gets lines |
| [GS-1095](GS-1095.md) | SR_GameServer display window | minor | Destroy drops the effects without giving them back to the pool |
| [GS-1096](GS-1096.md) | SR_GameServer display window | minor | Create registers a global WM_KEYDOWN handler that returns 0; no window gets WM_KEYDOWN |
| [GS-1151](GS-1151.md) | SR_GameServer quest server | minor | Quest::CGameServer::Log passes the formatted text as the LogPrintf format |
| [GS-1171](GS-1171.md) | SR_GameServer quest manager | crash | sub_580240 erases inside a ++ loop; erasing the last value steps past the end and throws out_of_range |
| [GS-1191](GS-1191.md) | SR_GameServer skills | minor | The "unknown get param" log shows the 'getv' code, not the bad value |
| [GS-1331](GS-1331.md) | SR_GameServer skills | wrong | The party test of the skill areas reads +0x1CB8 of characters that are not players |
| [GS-1333](GS-1333.md) | SR_GameServer skills | minor | The stun test of a shield is dead code: any shield keeps 'st' away |
| [GS-1334](GS-1334.md) | SR_GameServer skills | wrong | The attack rate of an area attack is divided by every target's parameter 57 in turn |
| [GS-1352](GS-1352.md) | SR_GameServer skills | minor | The MP drain of a 'dmgt' skill is capped by the target's HP instead of its MP |
| [GS-1354](GS-1354.md) | SR_GameServer skills | minor | A skill with 'reqn' and five used 'reqi' slots never passes the equipment check |
| [GS-1390](GS-1390.md) | SR_GameServer skills | minor | A mastery request for several levels charges all of them and raises the mastery by one |
| [GS-1391](GS-1391.md) | SR_GameServer skills | minor | A recovery status with both 'pmdg' and 'pmdp' never applies 'pmdp' (one shared flag) |
| [GS-1610](GS-1610.md) | SR_GameServer reference data | minor | The item option level lookup returns the rows of the nearest lower key (another level or item) for a key without rows |
| [GS-1730](GS-1730.md) | SR_GameServer guild | minor | The guild permission update leaks the list for the master when a pair names an unknown member |
| [GS-1734](GS-1734.md) | SR_GameServer guild war | wrong | The guild war kill notification writes an extra empty string before a name taken from the packet |
| [GS-1752](GS-1752.md) | SR_GameServer training camp | wrong | The save-up buff job gets the one-character result of _itoa_s instead of the converted RemainBuffPoint |
| [GS-1753](GS-1753.md) | SR_GameServer teleport | wrong | A refused 0x3833 teleport answer maps an entry result that holds a byte of the packet pointer to the error code |
| [GS-1770](GS-1770.md) | SR_GameServer server event | wrong | Re-registered ExpUPForPlayers rewards add uninitialised stack values as the exp / SP rates |
| [GS-1771](GS-1771.md) | SR_GameServer trade | minor | The thief / hunter monster pick never uses the level 1 band |
| [GS-1950](GS-1950.md) | SR_GameServer navigation | crash | The region manager's object value setter has its found / not found test inverted and writes through the end iterator |
| [GS-1951](GS-1951.md) | SR_GameServer navigation | minor | The "_r<degrees>" suffix parser of object names reads the byte before the string |
| [GS-1970](GS-1970.md) | SR_GameServer navigation | wrong | The navmesh builder's triangle corner match joins all nine corner tests with "and" and only matches six equal values |
| [GS-2010](GS-2010.md) | SR_GameServer quest scripts | minor | The script data constructor zero-fills its block after constructing its string, vectors and map (map head node leaked and NULL) |
| [GS-2030](GS-2030.md) | SR_GameServer events | minor | Every event constructor allocates a new event script data object and leaks the previous one |
| [GS-2050](GS-2050.md) | SR_GameServer cool times | wrong | The world entry cool time packet counts every entry but writes only the entries with a record |
| [GS-2053](GS-2053.md) | SR_GameServer collection book | minor | Registering an item uses (and saves into) a theme object released after a failed Init |
| [GS-2071](GS-2071.md) | SR_GameServer triggers | crash | Events of a trigger that failed to load stay in the layer's event map |
| [GS-2074](GS-2074.md) | SR_GameServer siege | wrong | The fortress introduction is cached before its statement is posted |
| [GS-2075](GS-2075.md) | SR_GameServer siege | wrong | The saved fortress tax moves on when the tax statement could not be posted |
| [GS-2090](GS-2090.md) | SR_GameServer siege | minor | The unknown siege reward log prints the RewardValue as the FortressID |
| [GS-2150](GS-2150.md) | SR_GameServer navmesh | wrong | A dungeon block's circles never stop a move without x extent (vertical line skipped) |
| [GS-2151](GS-2151.md) | SR_GameServer navmesh | minor | CJArchiveFm::Refill can leave fewer bytes buffered than the caller reads |
| [GS-2170](GS-2170.md) | SR_GameServer trigger | wrong | A layer's variable lookup swaps the "Layer" and "Trigger" scopes |
| [GS-2172](GS-2172.md) | SR_GameServer trigger | wrong | A game world's own variables are looked up by the scope string, not the name |
| [GS-2230](GS-2230.md) | SR_GameServer item | wrong | A set that falls below two items takes the bonus group of the set before it |
| [GS-2270](GS-2270.md) | SR_GameServer reference data | minor | The random event item lookup inserts empty lists and asserts once per key for an unknown kind |
| [GS-2332](GS-2332.md) | SR_GameServer siege | wrong | The siege quest reward goes to the killer when the top attacker is offline |
| [GS-2333](GS-2333.md) | SR_GameServer event daemon | minor | The height step of the event daemon monster spawn has no effect |
| [GS-2352](GS-2352.md) | SR_GameServer siege | minor | A stone state with 0 damage is treated as missing |
| [GS-2390](GS-2390.md) | SR_GameServer battle arena | minor | Missing NPC data log passes a std::string object to %s |
| [GS-2430](GS-2430.md) | SR_GameServer quest scripts | wrong | QNO_WC_SOLDIER_SO_1 looks the chosen reward item up by the quest ID |
| [GS-2450](GS-2450.md) | SR_GameServer NavMesh_new | minor | CMapLoader release leaves the dungeon name map with deleted entries |
| [GS-2451](GS-2451.md) | SR_GameServer NavMesh_new | minor | NavMesh builder segment test misses collinear overlaps |
| [GS-2455](GS-2455.md) | SR_GameServer quest scripts | wrong | Quest reward choice looks up the item by the quest ID (find); the chosen item is not marked |
| [GS-2458](GS-2458.md) | SR_GameServer quest scripts | minor | Potion quest pay logs format the code name with %d |
| [GS-2461](GS-2461.md) | SR_GameServer quest scripts | wrong | Quest start check uses a stale index for the "any quest done" list |
| [GS-2462](GS-2462.md) | SR_GameServer quest scripts | minor | Quest reward index list runs over its array |
| [GS-2463](GS-2463.md) | SR_GameServer quest scripts | minor | Quest talk log formats the code name with %d |
| [GS-2464](GS-2464.md) | SR_GameServer quest scripts | minor | Tutorial quest talk log formats the code name with %d |
| [GS-2470](GS-2470.md) | SR_GameServer timed jobs | minor | Premium ticket start never removes the minute parameters |
| [GS-2471](GS-2471.md) | SR_GameServer game worlds | minor | Roc top layer data starts with uninitialised high DWORDs |
| [GS-2490](GS-2490.md) | SR_GameServer billing | minor | Silk data MD5 mismatch log prints the third value as the received MD5 |
| [GS-2510](GS-2510.md) | SR_GameServer trijob | wrong | Contribution offset: decreases ignored, overflow past the cap adds twice |
| [GS-2590](GS-2590.md) | SR_GameServer guild | wrong | Hostile war list writes a bare DWORD 0 for an unknown other guild |
| [GS-2591](GS-2591.md) | SR_GameServer triggers | wrong | Hive kill condition keeps the spawn slot of the first layer for good |
| [GS-2690](GS-2690.md) | SR_GameServer rent items | minor | Rent meter time always takes the first value of the rent row |
| [GS-2730](GS-2730.md) | SR_GameServer shop | wrong | Goods list cached per _RefShop ID is shared between shop groups and emptied by any shop |
| [GS-2731](GS-2731.md) | SR_GameServer shop | wrong | Yearly stock period rebuilt with the day of the month as the hour |
| [GS-2732](GS-2732.md) | SR_GameServer shop | minor | Failed rent info frees the item record into table 0x34 and leaks the item copy |
| [GS-2733](GS-2733.md) | SR_GameServer shop | minor | Gold reason of a shop purchase has uninitialised upper bytes |
| [GS-2770](GS-2770.md) | SR_GameServer nav mesh | minor | Cell side values accepted up to a fourth entry, written into the cached triangle |
| [GS-2790](GS-2790.md) | SR_GameServer training camp | minor | Manager Clear / Reload empty the camp map without deleting the camps |
| [GS-2911](GS-2911.md) | SR_GameServer guild vote | minor | The end of a vote of an unknown guild removes the vote twice |
| [GS-2930](GS-2930.md) | SR_GameServer item drop | wrong | The magic options of an assigned monster drop all go into the same parameter slot |
| [GS-2931](GS-2931.md) | SR_GameServer schedule | minor | The running copy of an ended game schedule job deletes its own NULL instance and leaks |
| [GS-3070](GS-3070.md) | SR_GameServer instance world | wrong | The wicket deletes the instance world row with the world key DWORD as WorldID, so layered rows stay |
| [GS-3071](GS-3071.md) | SR_GameServer siege fortress | wrong | Any guild member without an alliance passes the owner check of the fortress dungeon answer |
| [GS-3072](GS-3072.md) | SR_GameServer Roc world | minor | The Tahomet Roc of the Roc front spawns with an uninitialised place WORD |
| [GS-3073](GS-3073.md) | SR_GameServer Roc world | minor | The Roc top escape notice indexes its minute table without a bound |
| [GS-3074](GS-3074.md) | SR_GameServer Roc world | minor | A non-spirit death in the Roc top writes the layer value RocTop_ |
| [GS-3670](GS-3670.md) | SR_GameServer quest script | crash | unknown quest IDs make the quest script functions use an argument as the quest pointer |
| [GS-3671](GS-3671.md) | SR_GameServer quest script | wrong | LuaGetQuestAchievementCount pushes the quest ID instead of the count |
| [GS-3672](GS-3672.md) | SR_GameServer quest script | minor | LuaSetStartCodition memsets the script block over its std::string, vectors, map and player pointer |
| [GS-3673](GS-3673.md) | SR_GameServer quest | wrong | kind-9 missions are built but never pushed into m_vecMission |
| [GS-3674](GS-3674.md) | SR_GameServer quest | minor | the block mission NPC list (LuaInsertMissionNPC) is not emptied after the copy |
| [GS-3676](GS-3676.md) | SR_GameServer quest | minor | each CBasicQuest constructor re-registers the script functions and leaks the previous quest script data |
| [GS-3094](GS-3094.md) | SR_GameServer schedule | minor | temple gate opening leaks its notice on every failure path |
| [GS-3110](GS-3110.md) | SR_GameServer trigger | minor | a trigger bound twice to a game world leaks |
| [GS-3111](GS-3111.md) | SR_GameServer reference data | minor | a duplicate gacha free parameter entry leaks |
| [GS-3691](GS-3691.md) | SR_GameServer quest | minor | the general-kill handlers reset the step with an 8-byte value whose high DWORD is unset |
| [GS-3692](GS-3692.md) | SR_GameServer quest | wrong | the QEV_ALL_BASIC dialog missions list NPC_EU_POTION twice and miss NPC_WC_POTION |
| [GS-3131](GS-3131.md) | SR_GameServer monster drops | minor | an accessory skips MATTR_NOT_REPARABLE and draws one more item |
| [GS-3132](GS-3132.md) | SR_GameServer monster drops | minor | a customizing drop item of a Rarity 8 monster leaks |
| [GS-3694](GS-3694.md) | SR_GameServer quest missions | minor | the catch-monster mission clears its done bit only for mission 0 |
| [GS-3695](GS-3695.md) | SR_GameServer quest missions | minor | the talisman mission tests bit 0 instead of its own bit |
| [GS-3310](GS-3310.md) | SR_GameServer navigation mesh | minor | saving an object mesh leaks the kept file head when the file cannot be rewritten |
| [GS-3711](GS-3711.md) | SR_GameServer quest scripts | wrong | QSP_ALL_POTION_2 takes the herbs but only dry-runs the potions |
| [GS-3712](GS-3712.md) | SR_GameServer quest scripts | minor | QSP_ALL_POTION_2 exchanges reward group 0, which is never loaded |
| [GS-3730](GS-3730.md) | SR_GameServer quest scripts | wrong | LuaSetStep reads the quest ID twice and stores it as the step |
| [GS-3731](GS-3731.md) | SR_GameServer quest scripts | minor | LuaQuestChk returns two results without pushing them |
| [GS-3311](GS-3311.md) | SR_GameServer skill | minor | The attack link tick clears the target ID of the first target block instead of the second |
| [GS-3312](GS-3312.md) | SR_GameServer skill | minor | The parasite spread reads the party (+0x1CB8) of a non-player caster |
| [GS-3750](GS-3750.md) | SR_GameServer quests | minor | QNO_RM_OLDWOMAN_2 switches the completion chat of the quest object for every player |
| [GS-3751](GS-3751.md) | SR_GameServer quests | wrong | The kind-11 time mission of QNO_RM_OLDWOMAN_2 is smaller than the mission handler reads |
| [GS-3333](GS-3333.md) | SR_GameServer party | minor | A refused party member recall leaks its transaction message |
| [GS-3752](GS-3752.md) | SR_GameServer quests | minor | QNO_EU_EASTEU_14_1 shows the "cannot pay" text of QNO_EU_IVY_1 |
| [GS-3753](GS-3753.md) | SR_GameServer quests | wrong | QNO_EU_IVY_1 closes its fetch menu at once |
| [GS-3754](GS-3754.md) | SR_GameServer quests | minor | QNO_EU_IVY_3 leaves the reward menu open without the proof item |
| [GS-3790](GS-3790.md) | SR_GameServer quests | minor | LuaGetInsDungeon stores the player object address in the quest data |
| [GS-3350](GS-3350.md) | SR_GameServer game world | minor | The object vectors of a data driven world layer are never freed |
| [GS-3353](GS-3353.md) | SR_GameServer event daemon | minor | The event daemon's equipment spawn leaks the item record |
| [GS-3811](GS-3811.md) | SR_GameServer quests | wrong | LuaNpcMethodCanAchieveEvent gives the NPC a stack buffer address as its talk menu title |
| [GS-3813](GS-3813.md) | SR_GameServer quests | wrong | CQNO_CH_BIGMAN_1 page 3 tests a stale stack value, not the AddItem_EXT result |
| [GS-3370](GS-3370.md) | SR_GameServer siege | minor | The guard spawn answer keeps its block when the place has no cell |
| [GS-3372](GS-3372.md) | SR_GameServer siege | minor | The structure update answer sends an empty packet for an unknown value |
| [GS-3830](GS-3830.md) | SR_GameServer quest | minor | CQNO_EU_EASTEU_19's spawn raise leaks the 14-byte position block when MOB_QT_01_LADON is missing |
| [GS-3394](GS-3394.md) | SR_GameServer battle arena | minor | A guild arena registration with a short packet loses its shard manager message |
| [GS-3395](GS-3395.md) | SR_GameServer battle arena | minor | The arena registration indexes the open state table with the client's kind unchecked |
| [GS-3831](GS-3831.md) | SR_GameServer quest | crash | CQNO_CA_THIEF_2's full-inventory path writes page 150 into the mission handler vector (corrupts a handler pointer) |
| [GS-3850](GS-3850.md) | SR_GameServer quest | minor | CQNO_CA_GORIA_6's hand-in swaps the step and the seconds: the timer runs on and sends the time-over text |
| [GS-3851](GS-3851.md) | SR_GameServer quest | minor | CQNO_CA_GORIA_6's talk enters the pay path with a reward key or the item instead of both |
| [GS-3832](GS-3832.md) | SR_GameServer quest | wrong | CQNO_CA_WAREHOUSE_2's full-inventory path writes page 150 into the saved quest data and reads the NPC index from the handler object |
| [GS-3852](GS-3852.md) | SR_GameServer quest | minor | CQNO_TQ_BAEKRYOUNG_16's lost-COS slot (folded with BAEKRYOUNG_14) compares BAEKRYOUNG_14's COS name |
| [GS-3410](GS-3410.md) | SR_GameServer schedule | crash | the 0x34FE handler reads a NULL packet raw through CMassiveMsg::Read (unreachable) |
| [GS-3411](GS-3411.md) | SR_GameServer schedule | minor | the Haroeris gate notice leaks on every early return of OpenGates |
| [GS-3412](GS-3412.md) | SR_GameServer trigger | minor | the layer's triggers are only cleared, never deleted (leak per layer reset) |
| [GS-3413](GS-3413.md) | SR_GameServer trigger | minor | MONSTER_RARITY_KILL / MONSTER_LEVEL_KILL run the base Init twice; the second LoadParams leaks its copies |
| [GS-3853](GS-3853.md) | SR_GameServer quest | minor | QEV_WINTER_EVENT_2009's talk shows the "not enough" page and goes on to the exchange (several menus) |
| [GS-3854](GS-3854.md) | SR_GameServer quest | minor | CQEV_PANDORA_BOX_100LV lists level 28 twice; the second monster is never used |
| [GS-3870](GS-3870.md) | SR_GameServer quest | minor | QNO_EU_HWAN_1_1 shows the "no job" text of QNO_CH_HWAN_1_1 |
| [GS-3871](GS-3871.md) | SR_GameServer quest | wrong | QNO_EU_HWAN_1_4_1 reacts to every item but the fetch item |
| [GS-3872](GS-3872.md) | SR_GameServer quest | minor | QNO_RM_SLAVE2_2 leaks the position block when the monster is missing |
| [GS-3873](GS-3873.md) | SR_GameServer quest | minor | QNO_RM_SLAVE2_2 shows the text code SN_TALK_RM_SLAVE2_2_05 |
| [GS-3890](GS-3890.md) | SR_GameServer quest | minor | QNO_WC_POTION_4 accepts with the text of QNO_WC_POTION_3 |
| [GS-3650](GS-3650.md) | SR_GameServer navmesh | wrong | The dungeon mesh loader ignores the result of the dungeon file load |
| [GS-3651](GS-3651.md) | SR_GameServer navmesh | minor | A simplified resource mesh is lost when its copy fails |
| [GS-3652](GS-3652.md) | SR_GameServer navmesh | crash | The terrain loader dereferences a missing object instance |
| [GS-3891](GS-3891.md) | SR_GameServer quest | minor | QNO_KT_SMITH_2 checks the quest data of quest ID 42 when it reopens QNO_KT_SMITH_3 |
| [GS-3892](GS-3892.md) | SR_GameServer quest | minor | The Qin-Shi tomb treasure boxes skip the key check when FindEmptySlotNum gives 0 or 1 |
| [GS-4100](GS-4100.md) | SR_GameServer temple | minor | The 0x3CDE temple gate notice leaks on the paths that do not send it |
| [GS-4120](GS-4120.md) | SR_GameServer siege | minor | The forged item insert log passes the 64-bit character ID for one %d |
| [GS-3930](GS-3930.md) | SR_GameServer quest | wrong | QTUTORIAL2_EU_5 gives the step weapon twice on the accepted page |
| [GS-3950](GS-3950.md) | SR_GameServer quest | minor | The instance quest OnEnterWorld / OnDead handlers write layer values with unwritten high DWORDs |
| [GS-3970](GS-3970.md) | SR_GameServer quest | wrong | The TQ OnDeadForGeneral4 handlers attach the teleport inside the user loop |
| [GS-3972](GS-3972.md) | SR_GameServer quest | wrong | The TQ four-general OnUpdate keeps its all-dead flag in _MobKillTime |
| [GS-3974](GS-3974.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYEOUNG_14 OnUpdate adds the elapsed time to the next sweep time |
| [GS-3975](GS-3975.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYEOUNG_14 OnUpdate time-out messages the player once per user |
| [GS-3992](GS-3992.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYOUNG_17 OnDeadForWhiteSnake counts the dungeon stage and attaches the teleport once per user |
| [GS-3993](GS-3993.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYOUNG_17 OnUpdate takes the all-dead flag for a kill and moves the party on |
| [GS-3995](GS-3995.md) | SR_GameServer quest | wrong | The Hwan soldier OnUpdate end check stops at the first user that keeps the instance |
| [GS-4010](GS-4010.md) | SR_GameServer quest rewards | minor | The quest reward destructor frees its items only when the maps are empty |
| [CL-0969](CL-0969.md) | sro_client CResourceMgr | leak | CreateCompoundFromResource leaks the compound when +0xA4 init fails |
| [CL-0970](CL-0970.md) | sro_client CResourceMgr | crash | The vertex-buffer creators use a null allocation as receiver and leak on failed init |
| [CL-0971](CL-0971.md) | sro_client CResourceMgr | crash | The index-buffer creators use a null allocation as receiver and leak on failed init |
| [CL-0972](CL-0972.md) | sro_client CClientProcess | crash | The handler table overreads for opcode 0xFFFF |
| [CL-0973](CL-0973.md) | sro_client CClientProcess | wrong | Initialize reports success even when the timer fails |
| [CL-0974](CL-0974.md) | sro_client CClientProcess | crash | OnMsg_1004 progress divide has no zero-size guard |
| [CL-0975](CL-0975.md) | sro_client CClientProcess | crash | OnMsg_1005 progress divide has no zero-count guard |
| [CL-0976](CL-0976.md) | sro_client CClientProcess | wrong | OnMsg_600D mishandles out-of-order massive parts |
| [CL-0977](CL-0977.md) | sro_client CClientProcess | wrong | OnMsg_200F notifies through a buggy peer removal |
| [CL-0978](CL-0978.md) | sro_client CClientProcess | crash | OnMsg_2013 dereferences the message with no null guard |
| [CL-0979](CL-0979.md) | sro_client CRTModSet | leak | CreateAndAttachModifier leaks the modifier when the list-node allocation throws |
| [CL-0980](CL-0980.md) | sro_client CObjChild | hang | DisableFirstMatchingEntry can spin on a malformed list |
| [CL-0981](CL-0981.md) | sro_client CGEffSoundBody | uninit-read | SetMasterVolume/StopMusic return an uninitialized value on the no-op path |
| [CL-0982](CL-0982.md) | sro_client CGWnd | hang / uninit-read | DispatchEnabledPhases recurses forever on a bare CGWnd and returns uninitialized on the disabled path |
| [CL-0983](CL-0983.md) | sro_client CPMLLayer | uninit-read | PopFontStyle/PopSpacingStyle return an uninitialized pointer when the stack is empty |
| [CL-0984](CL-0984.md) | sro_client CLinkedScroll | uninit-read | SetScrollBar returns an uninitialized value when the current and new bars are both null |
| [CL-0985](CL-0985.md) | sro_client CBufRender | robustness/leak | BeginRendering/EndRendering ignore graphics failures and never roll back |
| [CL-0987](CL-0987.md) | sro_client CPartyRegDataMgr | minor | Destructor leaks the pooled CPartyRegData registration values (only ClearRegistrations deletes them) |
| [SMC-001](SMC-001.md) | SMC smc.exe | low | a user count for an unknown shard dereferences NULL |
| [SMC-002](SMC-002.md) | SMC smc.exe | low | a massive message header drops an incomplete massive message |
| [SMC-003](SMC-003.md) | SMC smc.exe | low | a plugin whose name ends in "d" loses that letter |
| [SMC-004](SMC-004.md) | SMC smc.exe | low | the log list draws a log line as a format string |
| [SMCCAS-001](SMCCAS-001.md) | SMC CAS | crash | CAS writes the shard names to its combo boxes as format strings |
| [SMCCAS-002](SMCCAS-002.md) | SMC CAS | wrong | CAS puts the terminator of a full-length text one byte after its field |
| [SMCCAS-003](SMCCAS-003.md) | SMC CAS | crash | CAS formats the texts of a new CAS item with the texts as format strings |
| [SMCCAS-004](SMCCAS-004.md) | SMC CAS | minor | CAS leaks the massive message of "Confirm" when it gives up |
| [SMCCAS-005](SMCCAS-005.md) | SMC CAS | wrong | CAS never clears the form of the GM who dropped a CAS item |
| [SMCCAS-006](SMCCAS-006.md) | SMC CAS | wrong | CAS shows the GM name of a GM statistics row without a terminator |
| [SMCCAS-007](SMCCAS-007.md) | SMC CAS | wrong | CAS shows the texts of an earlier search for an item found again |
| [SMCCAS-008](SMCCAS-008.md) | SMC CAS | wrong | CAS opens a direct GM call on the shard selected when the answer arrives |
| [SMCCG-001](SMCCG-001.md) | SMC CommonGuiControl | - | Segundo formateo del texto de las alarmas |
| [SMCCU-001](SMCCU-001.md) | SMC ConcurrentUserLog | low | ConcurrentUserLog adds the shard names to its combo box as format strings |
| [SMCMP-001](SMCMP-001.md) | SMC ModulePatch | - | La ventana devuelve `false` tras crearse |
| [SMCNT-001](SMCNT-001.md) | SMC Notice | minor (leak) | Notice frees only the article of the selected row when it empties the list |
| [SMCSC-001](SMCSC-001.md) | SMC ServerControl | low | ServerControl draws and lists texts as format strings |
| [SMCSC-002](SMCSC-002.md) | SMC ServerControl | medium | the suspected user request reuses a released message |
| [SMCSC-003](SMCSC-003.md) | SMC ServerControl | low | a long line of ExceptedMonitoringShard.txt overruns the stack |
| [SMCSC-004](SMCSC-004.md) | SMC ServerControl | low | an unknown shard service type prints the shard record |
| [SMCSC-005](SMCSC-005.md) | SMC ServerControl | low | ServerControl trusts the IDs and error codes of the answers |
| [SMCSEC-001](SMCSEC-001.md) | SMC Security | crash | Security writes security and account texts into its lists as format strings |
| [SMCSEC-002](SMCSEC-002.md) | SMC Security | crash | Security takes the name of an unknown security group from NULL + 1 |
| [SMCSEC-003](SMCSEC-003.md) | SMC Security | crash | Security reads past the end of a failed account query answer |
| [SMCSEC-004](SMCSEC-004.md) | SMC Security | wrong | Security's password change clears the account's name and organization |
| [SMCSH-001](SMCSH-001.md) | SMC SR_Scheduler | minor | The 2010 tab window of SR_Scheduler creates a new memory DC and bitmap on every layout |
| [SMCSH-002](SMCSH-002.md) | SMC SR_Scheduler | wrong | SR_Scheduler passes one argument too many to the text of a "Somedays" schedule |
| [SMCSH-003](SMCSH-003.md) | SMC SR_Scheduler | crash | SR_Scheduler returns the weekday value itself as the name of an unknown weekday |
| [SMCSH-004](SMCSH-004.md) | SMC SR_Scheduler | low | SR_Scheduler adds the shard names to its two shard combo boxes as format strings |
| [SMCSH-005](SMCSH-005.md) | SMC SR_Scheduler | crash | SR_Scheduler writes the texts of the database rows into its lists as format strings |
| [SMCSH-006](SMCSH-006.md) | SMC SR_Scheduler | crash | SR_Scheduler copies the "Param" and "Desc" texts of a new schedule without a size limit |
| [SMCSH-007](SMCSH-007.md) | SMC SR_Scheduler | minor | SR_Scheduler clears the schedule log row, which holds std::string members, with memset |
| [SMCSH-008](SMCSH-008.md) | SMC SR_Scheduler | minor | SR_Scheduler sets the text of control 10 instead of the day box of the duration |
| [SMCSH-009](SMCSH-009.md) | SMC SR_Scheduler | minor | SR_Scheduler does not enable "Query" again when the log answer reports a failure |
| [SMCSN-001](SMCSN-001.md) | SMC SR_Notice | low | SR_Notice adds the shard names to its combo box as format strings |
| [SMCSN-002](SMCSN-002.md) | SMC SR_Notice | low (crash on an unexpected answer) | SR_Notice logs the shard of the notice answer without looking at it |
| [SMCST-001](SMCST-001.md) | SMC SR_Statistics | - | Crear el plugin informa éxito aunque falle el diálogo |
| [SMCST-002](SMCST-002.md) | SMC SR_Statistics | - | Un fallo de relay ajeno vuelve a habilitar la consulta |
| [SMCUC-001](SMCUC-001.md) | SMC UserControl | crash | UserControl adds a user row without checking its content and shard |
| [SMCUD-002](SMCUD-002.md) | SMC SR_UserData | minor | the USER page leaves "Query By NickName" disabled after a query |
| [SMCUD-003](SMCUD-003.md) | SMC SR_UserData | - | El menú de historial puede consultar al cerrarse |
| [SMCUD-004](SMCUD-004.md) | SMC SR_UserData | - | Lectura de una sola palabra de 64 bits en inventarios |
| [SMCUD-010](SMCUD-010.md) | SMC SR_UserData | crash | SR_UserData uses shard names, user IDs and character names as format strings |
| [SMCUD-011](SMCUD-011.md) | SMC SR_UserData | minor | closing the USER page's copy menu copies the user ID |
| [SMCUD-012](SMCUD-012.md) | SMC SR_UserData | crash | the Trijob Ranking query does not check the shard |
| [SMCUD-013](SMCUD-013.md) | SMC SR_UserData | minor | the USER page copies the rows of earlier queries |
| [SMCUD-014](SMCUD-014.md) | SMC SR_UserData | crash | Dispatch accepts an opcode outside the handler table |
| [SMCUD-024](SMCUD-024.md) | SMC SR_UserData | minor | ITEM and GUILD ITEM add list columns again on each response |
| [SMCUD-025](SMCUD-025.md) | SMC SR_UserData | uninit-read | Bind options copy uses an uninitialized column count |
| [SMCUD-030](SMCUD-030.md) | SMC SR_UserData | crash | SR_UserData passes a std::string object as the "%s" argument of a log line |
| [SMCUD-031](SMCUD-031.md) | SMC SR_UserData | crash | The PET page uses the character's ObjName128 as a format string |
| [SMCUD-032](SMCUD-032.md) | SMC SR_UserData | minor | The PET page shows a stale or uninitialised state text |
| [SMCUD-033](SMCUD-033.md) | SMC SR_UserData | minor | The PET page shows only the low 32 bits of the pet's experience |
| [SMCUD-040](SMCUD-040.md) | SMC SR_UserData | minor | Skill and mastery lists can reuse the previous row's text |
| [SMCUD-041](SMCUD-041.md) | SMC SR_UserData | minor | Alliance columns use indices continuing from the member list |
| [SMCUD-050](SMCUD-050.md) | SMC SR_UserData | minor | SR_UserData puts every magic option into every race's option set |
| [SMCUD-051](SMCUD-051.md) | SMC SR_UserData | minor | SR_UserData does not free its reference records |
| [SMCUD-052](SMCUD-052.md) | SMC SR_UserData | crash | SR_UserData pages crash when a reference file is missing |
| [SMCUD-053](SMCUD-053.md) | SMC SR_UserData | crash | SR_UserData reads past the end of a reference text without a final CR LF |
| [SMCUD-054](SMCUD-054.md) | SMC SR_UserData | minor | SR_UserData leaks the read buffer of an empty reference text |
| [SMCUD-055](SMCUD-055.md) | SMC SR_UserData | minor | SR_UserData leaks records and parsers when a reference file cannot be read |
| [SMCUE-001](SMCUE-001.md) | SMC SR_UserEdit | - | Cada redimensionamiento de pestañas pierde objetos GDI |
| [SMCUE-002](SMCUE-002.md) | SMC SR_UserEdit | - | Los campos PK truncan el número al ancho de destino |
| [SMCUE-003](SMCUE-003.md) | SMC SR_UserEdit | - | El apodo original queda desactualizado tras editarlo |
| [SMCUE-004](SMCUE-004.md) | SMC SR_UserEdit | - | El nombre del shard se usa como cadena de formato |
| [SMCUE-010](SMCUE-010.md) | SMC SR_UserEdit | - | Los lectores de SR_GameRefData no se detienen al final del texto |
| [SMCUE-011](SMCUE-011.md) | SMC SR_UserEdit | - | La carga de un archivo de texto vacío lee fuera del búfer o lo pierde |
| [SMCUE-012](SMCUE-012.md) | SMC SR_UserEdit | - | Las cargas de SR_GameRefData pierden memoria al fallar |
| [SMCUE-013](SMCUE-013.md) | SMC SR_UserEdit | - | Un mensaje de carga de SR_GameRefData pierde su código de color |
| [SMCUE-014](SMCUE-014.md) | SMC SR_UserEdit | - | La experiencia de nivel se lee con 32 bits |
| [SMCUE-015](SMCUE-015.md) | SMC SR_UserEdit | - | Las opciones mágicas por raza no se filtran |
| [SMCUE-016](SMCUE-016.md) | SMC SR_UserEdit | - | Los registros de referencia no se liberan nunca |
| [SMCUE-017](SMCUE-017.md) | SMC SR_UserEdit | - | Una fila de texto incompleta hereda valores de la anterior |
| [SMCUE-040](SMCUE-040.md) | SMC SR_UserEdit | - | La longitud del nombre de un punto de gmwpfort.dat desborda la pila |
| [SMCUE-041](SMCUE-041.md) | SMC SR_UserEdit | - | El tamaño de InstallPath se pasa sin inicializar |
| [SMCUE-042](SMCUE-042.md) | SMC SR_UserEdit | - | La búsqueda de la clave del cliente la borra si no puede abrirla |
| [SMCUE-043](SMCUE-043.md) | SMC SR_UserEdit | - | Sin punto elegido, el cambio de posición usa el primero de la lista |
| [SMCUE-044](SMCUE-044.md) | SMC SR_UserEdit | - | Clear de Occupation deja elegido el nivel 2 |
| [SMCUE-045](SMCUE-045.md) | SMC SR_UserEdit | - | El error de Occupation dice "Character PK Data" |
| [SMCUE-046](SMCUE-046.md) | SMC SR_UserEdit | - | Tras cambiar un gremio, el SP original queda desactualizado |
| [SMCUE-047](SMCUE-047.md) | SMC SR_UserEdit | - | gmwpfort.dat se abre para escritura |
| [SMCUE-050](SMCUE-050.md) | SMC SR_UserEdit | - | Guild Member Nick redibuja la lista con objetos std::string como "%s" |
| [SMCUE-051](SMCUE-051.md) | SMC SR_UserEdit | - | Las páginas de miembros no vacían su copia de filas al consultar |
| [SMCUE-052](SMCUE-052.md) | SMC SR_UserEdit | - | Textos equivocados en la página TrainingCamp |
| [SMCUE-053](SMCUE-053.md) | SMC SR_UserEdit | - | El diálogo de HonorPoint acepta valores inválidos |
| [SMCUE-054](SMCUE-054.md) | SMC SR_UserEdit | - | FindShard sin comprobación en Guild Member Nick y TrainingCamp |
| [SMCUE-060](SMCUE-060.md) | SMC SR_UserEdit | - | FindShard sin comprobación en Char PK y Occupation Nick |
| [SMCUE-061](SMCUE-061.md) | SMC SR_UserEdit | - | Textos de respuesta sin terminador en Char Name y Occupation Nick |
| [SMCUE-062](SMCUE-062.md) | SMC SR_UserEdit | - | La tabla de mensajes del plugin mezcla CMsg y CMassiveMsg y no cubre 0xFFFF |
| [SMCUE-063](SMCUE-063.md) | SMC SR_UserEdit | - | Mensaje de gremio en Char Stat. |
| [SMCUE-064](SMCUE-064.md) | SMC SR_UserEdit | - | Validación de Char Stat. |
| [SMCUE-065](SMCUE-065.md) | SMC SR_UserEdit | - | Descripción de reducción de durabilidad |
| [SMCUL-001](SMCUL-001.md) | SMC SR_UserLog | - | La lista vacía de divisiones interrumpe la creación |
| [SMCUL-002](SMCUL-002.md) | SMC SR_UserLog | - | Crear el plugin informa éxito aunque falle la ventana |
| [SMCUL-003](SMCUL-003.md) | SMC SR_UserLog | - | Cash Log intenta desactivar otro control al repetir una página |
| [SMCUP-001](SMCUP-001.md) | SMC SR_UserPunishment | crash | SR_UserPunishment reads the punishment type name without checking the type |
| [SMCUP-002](SMCUP-002.md) | SMC SR_UserPunishment | crash | SR_UserPunishment writes DB texts into its lists as format strings |
| [SMCUP-003](SMCUP-003.md) | SMC SR_UserPunishment | crash | SR_UserPunishment copies the selected accounts even when none is selected |
| [SMCUP-004](SMCUP-004.md) | SMC SR_UserPunishment | minor (leak) | SR_UserPunishment leaks a mail template on a parsing error |
| [SMCUP-005](SMCUP-005.md) | SMC SR_UserPunishment | wrong | SR_UserPunishment scans past the end of the mail text after a shortening replacement |
| [SMCUP-006](SMCUP-006.md) | SMC SR_UserPunishment | minor (leak, dead code) | SR_UserPunishment leaks a punishment template on an unreadable CSV line |
| [SMCUP-007](SMCUP-007.md) | SMC SR_UserPunishment | low | SR_UserPunishment adds the shard names to its combo box as format strings |
| [SMCUP-008](SMCUP-008.md) | SMC SR_UserPunishment | minor | SR_UserPunishment checks the serial number of a new punishment against 1 |
| [SMCUP-009](SMCUP-009.md) | SMC SR_UserPunishment | wrong | SR_UserPunishment puts the begin time of a punishment into the end time picker |
| [SMCUP-010](SMCUP-010.md) | SMC SR_UserPunishment | crash | SR_UserPunishment looks up the texts of a failed punishment job without checking the codes |
| [SMCUS-001](SMCUS-001.md) | SMC UserStatistics | crash | UserStatistics draws the legend texts as format strings |

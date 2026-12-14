# Bugs found in the original binaries
| [CL-008](CL-008.md) | sro_client CTga | wrong | TGA row order bit and run-length packets crossing a row |

The rewrite reproduces the original behaviour, bugs included, so it can replace the original
executables one to one. Every bug found while porting is written down here so it can be fixed
later in a separate pass. In the code each one is marked with `// BUG(<ID>)`.

One file per bug: where it is (module, address, rewrite file), what the original does, what
that causes, and a suggested fix. Severity is a rough guess: **crash** (can take the process
down), **wrong** (wrong result or lost data), **minor** (cosmetic, leak, dead code).

| ID | Area | Severity | Summary |
|---|---|---|---|
| [BSNET-004](BSNET-004.md) | CMsg | minor | Constructor copies an uninitialised pointer into the WSABUF (overwritten right after) |
| [CL-005](CL-005.md) | sro_client text parser | wrong | ReadDouble exponent and validity flag handling |
| [CL-014](CL-014.md) | sro_client CItemReuseDelayManager | minor | The delay rate divides by a zero total time |
| [CL-0965](CL-0965.md) | sro_client CMsgStreamBuffer | minor | WriteBytes allocates a spare empty node when a write fills exactly 4096 bytes |
| [DB-005](DB-005.md) | Database | wrong | Delete by key executes only the WHERE clause |
| [FWAPP-003](FWAPP-003.md) | Server app | wrong | Private-address test compares bit subsets instead of prefixes |
| [FWUTIL-007](FWUTIL-007.md) | Date/time | wrong | Local smalldatetime ignores daylight saving time |
| [GWCERT-004](GWCERT-004.md) | Gateway cert | minor | The reserve captcha images of the start-up are never made |
| [GWCERT-008](GWCERT-008.md) | Gateway cert | wrong | Yahoo age check takes its last field from the wrong string |
| [GWCERT-009](GWCERT-009.md) | Gateway cert | wrong | Joymax login-fail notice repeats the login request when parsing fails |
| [GWCERT-011](GWCERT-011.md) | Gateway cert | wrong | Captcha failure counts per address never reset |
| [MM-003](MM-003.md) | MachineManager | wrong | WM_CLOSE to a windowless module goes to MachineManager's own queue; the module is always killed after the timeout |
| [NET-003](NET-003.md) | NetEngine | wrong | `Connect` and `AddKeepAliveTarget` resolve the bind address but never use it |
| [NET-008](NET-008.md) | NetEngine | wrong | A file transfer offset only moves the byte counter, not the file position |
| [NET-011](NET-011.md) | NetEngine | wrong | Accepted sessions are announced before the peer address is stored |
| [THREAD-005](THREAD-005.md) | Threads | crash | Task destructor clears its thread manager first, so worker threads are never stopped |
| [SM-002](SM-002.md) | SR_ShardManager DB records | minor | A blank CHAR column is stored as one blank instead of an empty string |
| [SM-020](SM-020.md) | SR_ShardManager reference data | minor | The silk price check of the package items never fails |
| [SM-112](SM-112.md) | SR_ShardManager association reputation | minor | A Haroeris draw has no winner |
| [SM-137](SM-137.md) | SR_ShardManager server events | minor | The delayed job heap is ordered by the delay, not by the due time |
| [SM-164](SM-164.md) | SR_ShardManager battle arena | minor | Random arena team keeps the level of the removed member |
| [SM-200](SM-200.md) | SR_ShardManager guilds | minor | A guild level-up whose master is offline is answered as a failure |
| [SM-202](SM-202.md) | SR_ShardManager guilds | minor | The GP history clean-up result of a guild load is never checked |
| [SM-203](SM-203.md) | SR_ShardManager guilds | major | A guild war start that fails is answered as success or not at all |
| [SM-341](SM-341.md) | SR_ShardManager admin queries | major | Item edits put unchecked names from the item row into the statement |
| [SM-403](SM-403.md) | SR_ShardManager main process | minor | A failed character create is acknowledged twice |
| [GS-005](GS-005.md) | SR_GameServer agent jobs | minor | The town return of AJStateChanger keeps the job alive |
| [GS-040](GS-040.md) | SR_GameServer reference data | minor | A random value of an empty parameter range is 0 instead of the minimum |
| [GS-041](GS-041.md) | SR_GameServer reference data | minor | The skill level cost uses a stale or uninitialised grade |
| [GS-200](GS-200.md) | SR_GameServer database jobs | minor | The gold of a trade is logged only when it is negative |
| [GS-220](GS-220.md) | SR_GameServer database jobs | minor | AQ_BindOptionWithItem binds two parameters to a statement with one marker |
| [GS-230](GS-230.md) | SR_GameServer database jobs | wrong | AQ_QuestDataManager always passes operation 0 to _quest_manage |
| [GS-394](GS-394.md) | SR_GameServer movers | wrong | The destination mover compares angles without wrapping them |
| [GS-410](GS-410.md) | SR_GameServer skill objects | wrong | An area buff target in a far region keeps the buff |
| [GS-450](GS-450.md) | SR_GameServer expendable items | minor | The potion recovery queues an HP potion at full HP, an MP potion only below the maximum |
| [GS-473](GS-473.md) | SR_GameServer expendable items | wrong | The BFI1 notice reads a byte past the data stream |
| [GS-490](GS-490.md) | SR_GameServer characters | wrong | Slot 316 returns inside the bit 1 block, so the position notice of a player is never sent |
| [GS-511](GS-511.md) | SR_GameServer automatic commands | wrong | A skill range of exactly 10 is not added to the command ranges |
| [GS-516](GS-516.md) | SR_GameServer character messages | wrong | "@ResetQuestData" only calls the GM check; nothing is reset |
| [GS-553](GS-553.md) | SR_GameServer objects | minor | CanBorrow (slot 51) tests the flag bit 0x8 that the reference loader never sets |
| [GS-590](GS-590.md) | SR_GameServer NPCs | wrong | Chat by proxy sends the BYTE arguments (kinds 4 / 5) as kind 3, a WORD |
| [GS-611](GS-611.md) | SR_GameServer reference data | minor | The gacha codes "LOSE" and "WIN" are tested as prefixes |
| [GS-692](GS-692.md) | SR_GameServer player | minor | The type filter of the interaction NPC is half uninitialised |
| [GS-697](GS-697.md) | SR_GameServer player | wrong | The out-of-stock error of a package purchase is cut to a byte |
| [GS-772](GS-772.md) | SR_GameServer enchant | wrong | The magic stone assimilation can pick an attribute index past the item's attributes |
| [GS-774](GS-774.md) | SR_GameServer enchant | wrong | A magic assimilation is refused on an item whose parameters are full |
| [GS-792](GS-792.md) | SR_GameServer enchant | wrong | A weapon socket stone fits every item with TypeID4 3 .. 15 |
| [GS-793](GS-793.md) | SR_GameServer enchant | minor | The socket stone inserter reseeds the global random generator |
| [GS-832](GS-832.md) | SR_GameServer stall | minor | A blocked stall visit is answered with 0xB0B1 instead of 0xB0B3 |
| [GS-833](GS-833.md) | SR_GameServer party | minor | A party invite refused by the party manager is answered with 0xB060 instead of 0xB062 |
| [GS-834](GS-834.md) | SR_GameServer guild | minor | Guild disband answers its first 3 refusals with the kick answer 0xB0F4 |
| [GS-850](GS-850.md) | SR_GameServer training camp | minor | Camp request 0xB471 answers the refusals of its check with 0xB470 |
| [GS-851](GS-851.md) | SR_GameServer training camp | minor | The camp leave refusal 0x6821 is answered with 0xB473 |
| [GS-872](GS-872.md) | SR_GameServer event daemon | minor | EDA_SpawnGObj writes the field at +0x270 as a BYTE but reads it as a DWORD |
| [GS-877](GS-877.md) | SR_GameServer storage | wrong | A failed 0x20 / 0x21 post rolls back the chest gold instead of the guild chest gold |
| [GS-971](GS-971.md) | SR_GameServer AI | withdrawn | GetWanderDirection uses atan2(z, x) in the original executable |
| [GS-991](GS-991.md) | SR_GameServer AI | wrong | AI action 9 tests GetHPGrade() >= 0, always true, so monsters never call for help |
| [GS-1050](GS-1050.md) | SR_GameServer AI | wrong | AI_GetDirectionSlot divides the angle by 180, so the slot is always 0 and places are handed out in a fixed order |
| [GS-1070](GS-1070.md) | SR_GameServer AI hive | minor | GetSlotValue returns no initial nest for multi-nest hives |
| [GS-1071](GS-1071.md) | SR_GameServer AI hive | minor | OnNestLeave clamps a pick % (n+1), so the last nest is chosen twice as often |
| [GS-1073](GS-1073.md) | SR_GameServer AI hive | wrong | UpdateSpawnRate divides by a MaxCount of 0 |
| [GS-1333](GS-1333.md) | SR_GameServer skills | minor | The stun test of a shield is dead code: any shield keeps 'st' away |
| [GS-1334](GS-1334.md) | SR_GameServer skills | wrong | The attack rate of an area attack is divided by every target's parameter 57 in turn |
| [GS-1352](GS-1352.md) | SR_GameServer skills | minor | The MP drain of a 'dmgt' skill is capped by the target's HP instead of its MP |
| [GS-1354](GS-1354.md) | SR_GameServer skills | minor | A skill with 'reqn' and five used 'reqi' slots never passes the equipment check |
| [GS-1390](GS-1390.md) | SR_GameServer skills | minor | A mastery request for several levels charges all of them and raises the mastery by one |
| [GS-1391](GS-1391.md) | SR_GameServer skills | minor | A recovery status with both 'pmdg' and 'pmdp' never applies 'pmdp' (one shared flag) |
| [GS-1610](GS-1610.md) | SR_GameServer reference data | minor | The item option level lookup returns the rows of the nearest lower key (another level or item) for a key without rows |
| [GS-1734](GS-1734.md) | SR_GameServer guild war | wrong | The guild war kill notification writes an extra empty string before a name taken from the packet |
| [GS-1753](GS-1753.md) | SR_GameServer teleport | withdrawn | The executable zero-extends the 0x3833 teleport answer before mapping the entry error |
| [GS-1771](GS-1771.md) | SR_GameServer trade | minor | The thief / hunter monster pick never uses the level 1 band |
| [GS-1970](GS-1970.md) | SR_GameServer navigation | wrong | The navmesh builder's triangle corner match joins all nine corner tests with "and" and only matches six equal values |
| [GS-2030](GS-2030.md) | SR_GameServer events | minor | Every event constructor allocates a new event script data object and leaks the previous one |
| [GS-2150](GS-2150.md) | SR_GameServer navmesh | wrong | A dungeon block's circles never stop a move without x extent (vertical line skipped) |
| [GS-2170](GS-2170.md) | SR_GameServer trigger | wrong | A layer's variable lookup swaps the "Layer" and "Trigger" scopes |
| [GS-2172](GS-2172.md) | SR_GameServer trigger | wrong | A game world's own variables are looked up by the scope string, not the name |
| [GS-2332](GS-2332.md) | SR_GameServer siege | wrong | The siege quest reward goes to the killer when the top attacker is offline |
| [GS-2333](GS-2333.md) | SR_GameServer event daemon | minor | The height step of the event daemon monster spawn has no effect |
| [GS-2352](GS-2352.md) | SR_GameServer siege | minor | A stone state with 0 damage is treated as missing |
| [GS-2451](GS-2451.md) | SR_GameServer NavMesh_new | minor | NavMesh builder segment test misses collinear overlaps |
| [GS-2470](GS-2470.md) | SR_GameServer timed jobs | minor | Premium ticket start never removes the minute parameters |
| [GS-2471](GS-2471.md) | SR_GameServer game worlds | minor | Roc top layer data starts with uninitialised high DWORDs |
| [GS-2591](GS-2591.md) | SR_GameServer triggers | wrong | Hive kill condition keeps the spawn slot of the first layer for good |
| [GS-2690](GS-2690.md) | SR_GameServer rent items | minor | Rent meter time always takes the first value of the rent row |
| [GS-2730](GS-2730.md) | SR_GameServer shop | wrong | Goods list cached per _RefShop ID is shared between shop groups and emptied by any shop |
| [GS-2733](GS-2733.md) | SR_GameServer shop | minor | Gold reason of a shop purchase has uninitialised upper bytes |
| [GS-2790](GS-2790.md) | SR_GameServer training camp | minor | Manager Clear / Reload empty the camp map without deleting the camps |
| [GS-2930](GS-2930.md) | SR_GameServer item drop | wrong | The magic options of an assigned monster drop all go into the same parameter slot |
| [GS-3070](GS-3070.md) | SR_GameServer instance world | wrong | The wicket deletes the instance world row with the world key DWORD as WorldID, so layered rows stay |
| [GS-3072](GS-3072.md) | SR_GameServer Roc world | minor | The Tahomet Roc of the Roc front spawns with an uninitialised place WORD |
| [GS-3673](GS-3673.md) | SR_GameServer quest | wrong | kind-9 missions are built but never pushed into m_vecMission |
| [GS-3674](GS-3674.md) | SR_GameServer quest | minor | the block mission NPC list (LuaInsertMissionNPC) is not emptied after the copy |
| [GS-3676](GS-3676.md) | SR_GameServer quest | minor | each CBasicQuest constructor re-registers the script functions and leaks the previous quest script data |
| [GS-3131](GS-3131.md) | SR_GameServer monster drops | minor | an accessory skips MATTR_NOT_REPARABLE and draws one more item |
| [GS-3712](GS-3712.md) | SR_GameServer quest scripts | minor | QSP_ALL_POTION_2 exchanges reward group 0, which is never loaded |
| [GS-3311](GS-3311.md) | SR_GameServer skill | minor | The attack link tick clears the target ID of the first target block instead of the second |
| [GS-3753](GS-3753.md) | SR_GameServer quests | wrong | QNO_EU_IVY_1 closes its fetch menu at once |
| [GS-3811](GS-3811.md) | SR_GameServer quests | wrong | LuaNpcMethodCanAchieveEvent gives the NPC a stack buffer address as its talk menu title |
| [GS-3854](GS-3854.md) | SR_GameServer quest | minor | CQEV_PANDORA_BOX_100LV lists level 28 twice; the second monster is never used |
| [GS-3972](GS-3972.md) | SR_GameServer quest | wrong | The TQ four-general OnUpdate keeps its all-dead flag in _MobKillTime |
| [GS-3993](GS-3993.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYOUNG_17 OnUpdate takes the all-dead flag for a kill and moves the party on |
| [CL-0982](CL-0982.md) | sro_client CGWnd | hang / uninit-read | DispatchEnabledPhases recurses forever on a bare CGWnd and returns uninitialized on the disabled path |
| [CL-0985](CL-0985.md) | sro_client CBufRender | robustness/leak | BeginRendering/EndRendering ignore graphics failures and never roll back |
| [CL-0987](CL-0987.md) | sro_client CPartyRegDataMgr | minor | Destructor leaks the pooled CPartyRegData registration values (only ClearRegistrations deletes them) |
| [SMCCAS-008](SMCCAS-008.md) | SMC CAS | wrong | CAS opens a direct GM call on the shard selected when the answer arrives |
| [SMCUE-014](SMCUE-014.md) | SMC SR_UserEdit | - | La experiencia de nivel se lee con 32 bits |
| [SMCUE-043](SMCUE-043.md) | SMC SR_UserEdit | - | Sin punto elegido, el cambio de posición usa el primero de la lista |

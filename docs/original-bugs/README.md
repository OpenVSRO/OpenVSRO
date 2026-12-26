# Bugs found in the original binaries

The rewrite reproduces the original behaviour, bugs included, so it can replace the original
executables one to one. Every bug found while porting is written down here so it can be fixed
later in a separate pass. In the code each one is marked with `// BUG(<ID>)`.

One file per bug: where it is (module, address, rewrite file), what the original does, what
that causes, and a suggested fix. Severity is a rough guess: **crash** (can take the process
down), **wrong** (wrong result or lost data), **minor** (cosmetic, leak, dead code).

| ID | Area | Severity | Summary |
|---|---|---|---|
| [CL-014](CL-014.md) | sro_client CItemReuseDelayManager | minor | The delay rate divides by a zero total time |
| [CL-1946](CL-1946.md) | sro_client CAlchemyMgrManufacturing | low | The manufacturing check compares uninitialised element counts |
| [CL-1953](CL-1953.md) | sro_client CAutoPotion | low | Auto-potion shortcut slots above 40 come back as slot 40 after a relog |
| [CL-1974](CL-1974.md) | sro_client CIDPHawk | low | A hawk created without a model crashes in CIDPHawk::OnCreate |
| [CL-2030](CL-2030.md) | sro_client CNIFWorldMap | none visible | The world map's fortress guild marks take the region row as their world z |
| [CL-2043](CL-2043.md) | sro_client SInterfaceNetSender | minor | The letter's job-suit check tests the text instead of the addressee |
| [CL-2061](CL-2061.md) | sro_client CGScript | minor | The script log line dereferences NULL for a handler missing from the function table |
| [CL-2107](CL-2107.md) | sro_client __SQuestContents | low | ReadFromPacket drops the entries of a 255-entry objective |
| [CL-2117](CL-2117.md) | sro_client CIFSlotWithHelp | low | AppendPetHelp never shows the recall time |
| [CL-2132](CL-2132.md) | sro_client CIFInventory | low | An equipment / avatar slot without an item sends an unset source slot |
| [CL-2200](CL-2200.md) | sro_client CCountBox | low | Battery blink timer looked up by its interval |
| [CL-2203](CL-2203.md) | sro_client CGWeatherManager | cosmetic | Weather colour fade overlay gets green and blue swapped |
| [CL-2207](CL-2207.md) | sro_client CEScript | latent | ClearObjects steps an iterator past an erased node |
| [CL-2216](CL-2216.md) | sro_client CPMLLayer | low | Unchecked pool allocations and stray table alignment |
| [CL-2229](CL-2229.md) | sro_client CIFJobRank | low | RefreshPage looks up an uninitialised text key for an unknown row kind |
| [CL-2309](CL-2309.md) | sro_client CIFListCtrl | minor | List control never numbers an appended group start row |

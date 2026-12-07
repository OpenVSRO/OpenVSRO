# Client stabilization

## Scope and baseline

These changes start from commit 140bd52d on the fix/client-stabilization branch. All Windows modules were rebuilt from a clean source export before applying the client changes. This document contains no character names, hostnames, network addresses, user identities or machine-specific paths.

Reference client SHA-256: 65393EEB227EACD497396F819C9495707513324182D4D42E462E836C8EF9B73E.

Reference launcher SHA-256: 8D417DE7CE0BCF7B9E275D02818DADD09832BA37ECA5445358281072696F087D.

## Launcher version and PK2 configuration

The launcher's empty SV.T key decodes the version incorrectly and leads to version/patch rejection. Static Ghidra inspection of the reference launcher at 0x004378C0 identifies the 16-byte constant at 0x00493B9C as SILKROADVERSION followed by a zero byte. The existing algorithm uses its first eight bytes as the Blowfish key. The source now provides that reference constant as its fallback, while retaining generated-constant overrides.

The launcher PK2 fallback is 169841, matching the selected client archive and the existing client's own pack configuration. This default is limited to the launcher build; non-launcher builds retain their previous fallback. This is profile configuration, not a claim that every reference archive uses this password.

## Launcher shutdown handshake

The reconstructed client skipped CheckLauncherHandshake entirely. In the reference WinMain, 0x008329E1 still calls 0x00830C30 outside developer mode; the patched jump at 0x008329EB bypasses only the failure handling. The skipped call removed the WM_DESTROY notification that closes the launcher.

The client now calls the handshake outside developer mode and ignores its result, matching the reference's patched failure policy. Direct startup remains permitted. The launcher continues to close through the client notification rather than an arbitrary launcher-side shutdown.

## English UI text

The selected archive contains English text in column 8 and Vietnamese text in column 9 (zero-based). The reference language-column helper at 0x008C5370 maps English ID 4 to column 8. CLIENT_UI_LANGUAGE=4 adds a client-only compiler definition that selects English while CGame::Startup loads the text tables and their font.

This option affects only text selection. It does not overwrite m_settings.dwLanguage. The reference WinMain assignment of runtime language 5 at 0x00832A68 is retained. The existing runtime language-dependent packet behavior is unchanged; English UI text does not select a different network protocol. Without the option, text-table selection follows the existing startup configuration.

Changing this compiler option requires rebuilding the affected client objects; nmake does not track changed compiler definitions automatically.

## UI resources and build configuration

The client uses the 42 UI resource entries extracted from the supplied reference client; the launcher uses its 60 UI resource entries. The application manifests are generated locally. Resource hashes are checked after linking. The UI resources and archives are not added to source control.

Direct client builds now declare the existing object-directory prerequisites, as client_lib already does. This fixes compiler error C1083 when a clean build has no client object directories. It changes build ordering only, with no application behavior change.

The release configuration is x86 MSVC 2005 SP1 with /O2 /GL /MT /EHa. The existing billing signing configuration is embedded in the GameServer, and the AgentServer is built with AGENT_XTRAP_DETECTION_OFF=1. The Windows modules include the eight server EXEs, the launcher, the client and GFXFileManager.dll. The Rust certification component is outside this Windows build.

Only the launcher and client EXEs are selected for the client test update. The reference game executables are inspected statically and are not executed by the build process. Character-selection rendering and world-placement investigation resumed after the user tested this baseline.

## Completed static validation

- The clean baseline and the updated client builds completed successfully.
- All ten EXEs and GFXFileManager.dll have valid x86 PE headers and resources.
- All 42 client and 60 launcher reference UI resources match byte for byte.
- PK2 and SV.T constants are present in both client executables.
- The GameServer contains the billing signing constant and no billing-signing-key.txt dependency.
- The AgentServer was built with AGENT_XTRAP_DETECTION_OFF=1.
- The two updated client EXEs were copied with hash verification; previous copies were retained.
- Launcher shutdown and English UI text were confirmed by the user. Subsequent rendering and world-entry findings are recorded below.

## Fortress region title: missing format argument during world entry

**Symptoms:** a client access violation during world entry with an existing character; a separate report of incomplete entry with no HP/MP display for a newly created character.

The matching client PDB resolves the supplied dump's exception to `_woutput_s_l`, in the wide-string formatting implementation. A bounded stack scan identifies return addresses in `FormatWString`, `CIFRegionView::UpdateRegionTitle`, and the spawn-position/world-entry path. Because the release build omits frame pointers, this scan is supporting evidence, not a fully unwound call stack.

The reference client's `CIFRegionView::UpdateRegionTitle` starts at **0x00665D00**. Ghidra disassembly shows calls to **0x00939F70** (fortress guild name) and **0x0093A250** (additional fortress text). At **0x00666185–0x00666190**, the original pushes the second string, the guild string, the format string, and the output object before calling `FormatWString` (**0x00653A20**); `ADD ESP,0x10` removes all four arguments.

The reconstructed source fetched the second string but discarded it and supplied only the guild name to the variadic formatter. The archive's `UIIT_MSG_FORTRESS_TOWN_GUILD_NAME` template contains **two `%s` placeholders in both the English and reference-language columns**. Reading a nonexistent second argument can interpret an unrelated stack value as a string pointer, matching the formatting access violation.

**Change:** retain the second string and pass its `c_str()` after the guild string, restoring the original argument order and lifetime. No packet layout, runtime language setting, or text template is changed. The region-title update can run while spawn-position handling is still in progress, so a formatting failure there can interrupt world-entry completion. The reported missing HP/MP remains subject to a fresh runtime test; this change does not establish that every incomplete-entry symptom has the same cause.

## Character textures: sampler calls reconstructed as texture-stage calls

**Symptoms:** a flat blue character body or intermittently missing character textures in character selection and the race-selection scene, while scenery and effects can remain textured.

A read-only numeric inspection found 477 texture primitives in the ready state, all with device-texture pointers and dimensions; the sampled source UV coordinates were finite and generally nonzero. A bounded Frida observer then recorded skinned draws with a non-null material texture, shader key 1000, and stage-0 `COLORARG1 = CURRENT`, `COLORARG2 = CURRENT`. The texture was bound but the colour operation did not sample it. The last setter was traced to `UiRenderStateCallback`; no character names, packet contents, or environment identities were recorded.

Ghidra analysis of the reference callback at **0x0084C700** proves that its four state calls use device vtable offset **0x114**, or slot **69**, which is `IDirect3DDevice9::SetSamplerState`. They update sampler 0, states 1 and 2 (`ADDRESSU` and `ADDRESSV`), first to 3 (`CLAMP`) and then to 1 (`WRAP`). The original cache locations **0x01112C54** and **0x01112C58** are in the sampler-state cache. In contrast, `SetTextureStageState` uses offset **0x10C**, slot **67**.

The source incorrectly called `SetTextureStageState` four times with the same numeric arguments interpreted as colour-operation and colour-argument enums. That corrupted stage 0 at the end of the world's render-phase callback. Subsequent character passes bind their texture and change the colour operation, but can inherit the corrupted colour arguments. Other material modifiers can later reset them, explaining why some models or effects still show textures.

**Change:** restore all four original `SetSamplerState` calls and their order, including the clamp-to-wrap sequence. No extra texture reset is added to the character renderer. The fix removes the demonstrated state corruption at its source and matches the original client's D3D method and cache selection.

Both fixes are rebuilt together in the x86 release client. Runtime confirmation of the resulting character appearance and world-entry completion remains pending the user's next test.

## Rendering and world-entry release validation

- The updated x86 release client builds successfully with the existing English UI option.
- Post-link Ghidra inspection confirms all four sampler calls use device offset `0x114` and the sampler cache. The fortress formatter receives both string pointers; the optimized build passes the output object in a register and the three remaining arguments on the stack.
- All 42 reference client UI resources match byte for byte. The existing PK2 and launcher-version constants remain present.
- The final client was copied into the build output and the selected test installation; both copies match the linked image by SHA-256. Previous EXEs and the new matching debug symbols were retained locally.
- The launcher, server modules, and file-manager DLL were not changed by these two fixes.
- No game executable was launched by the build or validation process. Visual rendering, existing-character entry, and new-character HP/MP display await the user's runtime retest.

Client SHA-256: 103C1247441DA81A0AB13CBA09DEDF6ABAE62198C40B62B409C1103DC979B9B6.

## Companion references: guide crash while initializing the inventory

**Symptom:** an access violation during world entry while the initial inventory refresh asks the Guide system to classify a companion-summon item.

The new dump matches the deployed client and its retained PDB. Its fault is in `CollectItemConditions`, at a read of address `0x8`. Supporting stack return addresses identify `CIFInventory::RefreshSlot`, `RefreshInventory`, `CGInterface::InitializeGameWindows`, and the loading-progress path. Unlike the earlier region-title failure, this crash is reached later in entry, during inventory UI initialization.

The companion-reference vector exists but is empty. The level-based selection therefore keeps reference ID 0, and a failed character lookup is followed by the record accessor's `+8` adjustment. Ghidra confirms the reference accessor at **0x00971210** also performs that adjustment. Adding a different missing-record policy would not restore the missing reference data.

The root implementation gap is `CItemData::CollectReferences`: the source contained only a documented deferred stub returning 0. The reference **0x00974FA0** supplies the entries consumed by `BuildSpecialItemIndex` (**0x0093A830**), `AttachSpecialItemReferences` (**0x00941140**), and the guide collector (**0x00979360**).

**Change:** restore the original companion-item (`TypeID 3/3/3/2`) branch. With an empty second parameter, it resolves the first parameter as an unsuffixed object code and appends a level-0 reference. Otherwise it reads the comma-terminated level tokens, narrows each level to a byte, builds the original **`%s_%d`** object code (Ghidra string inspection at **0x00DA214C**), and appends each successfully resolved level/object-ID pair in source order. The original handling of a final unterminated token is preserved. Unused fields in companion entries are zero-initialized; the original consumers read only the required level and reference ID.

This change restores companion reference construction. Other previously deferred reference kinds are outside this crash fix. The Guide classification, character lookup, packets, and inventory refresh order are unchanged.

## Companion-reference release validation

- A standalone x86 test compiled the exact restored method body against a synthetic in-memory catalog. All seven cases passed: unsuffixed reference, ordered levels with a missing lookup, byte narrowing, final unterminated token, empty leading token, append behavior, and unrelated item type. This test did not launch a game executable.
- The complete release client rebuilt successfully. Post-link Ghidra inspection confirms the restored object-code lookup and vector insertion paths in the linked collector, alongside the special-item index and reference attachment routines.
- All 42 reference client UI resources and the expected PK2/version constants were verified. The linked EXE and both deployed copies match by SHA-256; the preceding client and the new matching debug symbols were retained locally.
- Existing rendering, region-title, launcher, and English UI fixes remain in the release. Client runtime confirmation remains pending the user's next entry test.

Client SHA-256: DFB31E0FFBBCB0AFBAA5390C8D4114C9A5A07DE13ADAC4EE3E02C9CCE2185D35.

## Guide content and title keys discarded by the table reader

**Reported symptom:** an empty Guide on first entry, clarified as the pop-up presentation rather than manual use of the menu.

The original `CGameGuideData::Read` at **0x00978020** discards the code-name token, then copies the content and title tokens into its record. Instructions **0x009780CF–0x009780D2** assign the token to object **+0x10**; **0x009780F1–0x009780F4** assign the next token to object **+0x2C**. These are `m_Data.strColumn6` and `m_Data.strTitleStrID`. The source instead erased the temporary after each token, leaving both keys empty.

**Change:** retain those two keys with the original wide-string assignment semantics. Menu entries, country-specific content selection, and Guide content presentation can now use their original text IDs. The first code-name token is still discarded. The exact pop-up appearance awaits runtime confirmation.

## Named effect attachment returned socket storage instead of the animated matrix

**Reported symptoms:** a Chinese sword's Seal of Moon glow is offset from the weapon; the third fire imbue effect appears near the feet instead of the hand.

Ghidra analysis of original `CCompoundObj::FindNodeTransform` at **0x00C2CB00** proves that **0x00C2CB80** loads the pointer stored at socket **+0x80**, followed by **0x00C2CB89** adding **0x40**. This returns the second 64-byte matrix in the socket's allocated pose buffer. The source returned `socket + 0x40`, which points inside transform storage in the socket object, not at a matrix.

**Change:** return `&socket->m_pPose[1]` after the existing successful named-socket lookup. Named skill/equipment-effect placement callers now receive the animated matrix used by the original. No hand, weapon, scale, or position offset is hardcoded. Ghidra comparisons also cover the original particle attachment and skill-placement helpers; runtime testing will determine whether this shared defect explains both reported placements completely.

## Ground click marker can lose its terrain geometry

**Reported symptom:** the ground click circle is missing with a European character on grass outside a town, while it has appeared with a Chinese character.

Original `SWorld::PositionToBlockKey` at **0x009F6980** adds the region's X coordinate multiplied by 1920 to the relative X position, converts that sum to a full-width signed integer through **0x009F69D8**, and divides it by 320 at **0x009F69DD–0x009F69EE**. There is no intervening signed 16-bit conversion. The source inserted a `(short)` cast before division. Coordinates outside the signed 16-bit range therefore selected another terrain block.

**Change:** remove that extra narrowing conversion, retaining the original integer division and packed block-key layout. `FindShadowNeighbourhood` uses this key to acquire the terrain needed by `GatherProjectedTriangles`; selecting an absent block leaves the projected click marker without geometry. This shared lookup also serves other terrain projections. The change follows the original coordinate calculation for all regions and adds no country-specific rule. Runtime confirmation of the reported European case remains pending.

### Guide, attachment and ground-marker build verification

Ghidra analysis of the final x86 Release image confirms both Guide assignments to object **+0x10** and **+0x2C** in `CGameGuideData::Read` (**0x004D5740**), the socket **+0x80** pointer load followed by **+0x40** in `CCompoundObj::FindNodeTransform` (**0x005DE0B0**), and full-width integer division without signed 16-bit narrowing in `SWorld::PositionToBlockKey` (**0x009004F0**).

The original clamped terrain-key helper at **0x009F6830** also uses full-width coordinates before division; the source's clamped helper already matches that behavior and required no change. This supports consistency between the corrected projected-terrain lookup and the terrain-cache coordinate calculation.

The build succeeded. All **42 original client UI resources** match, the release-copy hash matches the statically reviewed EXE, matching debug symbols are retained, and the previous EXE is backed up. Unrelated release modules remain unchanged. The verified EXE was copied to both release and test-client destinations after the client was closed; both destination hashes match. Visual confirmation of the Guide, weapon glow, fire imbue and European ground marker remains pending.

## Runtime follow-up: Guide, fire imbue and ground marker

The tester confirmed that the Guide text, fire imbue attachment and ground click marker now behave correctly. The Chinese degree-eight sword's Seal of Moon particle effect remains visibly offset; the prior named-socket correction is retained, and this remaining equipment-effect path is being investigated separately. Other swords may also be affected, but that broader scope has not been confirmed in-game.

## Options rows appear at the bottom with an empty area above

**Reported symptom:** a large empty area above the settings on each subtab.

The original layout loader binds named controls in reverse file order. Ghidra analysis of original `CNIFOption::AddGraphicsOptionSlot` (**0x005FEB50**), `AddHotkeyOptionSlot` (**0x005FEC80**) and `AddGameOptionSlot` (**0x005FED90**) shows each new slot inserted before the list's first node, then the display vector rebuilt from that list. For example, **0x005FEB59–0x005FEB73** loads the list head, then its first node, and allocates an insertion before that node; **0x005FEB83–0x005FEB89** links the new node there. The source instead appended each slot, reversing the visible order. Categories with fewer options consequently filled the bottom slots first and left the upper slots empty.

**Change:** use `push_front` in all three registration functions, restoring the original row order. The layout file, panel positions, row spacing and tab sizes are unchanged. Static verification of the rebuilt registration functions passed; visual retesting remains pending.

## Rare sword particle effect rotates to the wrong side of the weapon

**Reported symptom:** the Chinese degree-eight sword's Seal of Moon glow remains displaced beyond the blade after the named-socket repair. The same defect may affect other swords using this effect.

The equipment-effect creation, attachment selection, socket pose, effect placement, scale conversion and BAN position-command paths were compared with the original. The remaining proven difference is `ConvertEulerRotation` (**0x00C92030**, the EasyFx `RotVector` parameter). Its original Y step calls **0x0043CDA0**, which writes **_13 = sin(angle)** and **_31 = -sin(angle)**. The source called `D3DXMatrixRotationY`, which uses the opposite sine signs. Original X (**0x009ECC10**) and Z (**0x00A4D820**) use the D3DX signs and are retained.

The item-effect table selects `system/system_raretype_a_step2.efp` at the weapon's `ai_end` socket. Read-only inspection of that asset finds two `SetRotation` records with Euler values **(0, 270, 0)** and option **2**, inherited by its BAN-driven particle elements. The incorrect Y convention therefore reverses the relevant orientation, providing a concrete explanation for the shape appearing on the wrong side of the blade rather than requiring an item-specific position offset.

**Change:** use the existing `Matrix44_RotationY` helper in the EasyFx Euler conversion, matching the original helper's entries and preserving the original X/Y/Z composition order. The effect files, item tables, socket selection, scale and translations are unchanged. Static verification of the rebuilt function passed; visual retesting remains pending.

### Rare weapon effect and Options verification

The final x86 Release build succeeded. Ghidra analysis of the rebuilt `ConvertEulerRotation` (**0x00A54FA0**) confirms the restored Y sine signs in the inlined matrix calculation; the retained `Matrix44_RotationY` (**0x0095E340**) independently matches the original helper. The rebuilt graphics (**0x009E4D20**), hotkey (**0x009E4DD0**) and game (**0x009E4E80**) slot-registration functions all insert before the first list node.

A small independent executable compiled from the exact source math passed **five numerical cases**: the effect asset's 270-degree Y rotation, a 90-degree Y rotation, the unchanged X and Z signs, and mixed X/Y/Z composition. This test did not launch a game binary. Using the actual 20 game-option slots from the static layout, **four category cases** reproduced the old lower-slot placement and confirmed the restored upper-slot order; for the four-option category, the first visible row changes from Y=434 to Y=178 in layout coordinates.

All **42 original client UI resources** match. Both installed EXEs have the same hash as the statically reviewed image, the previous EXEs are backed up, matching debug symbols are retained, and unrelated modules are unchanged. Visual confirmation of the sword glow and Options subtabs remains pending.

## Runtime follow-up: rare weapon glow and Options layout

The tester confirmed that the rare sword glow and Options subtab layout are now correct.

## Hovering one NPC answer highlights every answer

**Reported symptom:** moving the pointer over any answer highlights all options in an NPC conversation, including teleporters and potion merchants.

NPC dialogue uses `CIFTextBox`, whose wrapped rows are stored by `CIFListCtrl`. The first row of each independent answer carries **0xFF** in `SIFListItem::byId`; continuation rows carry zero. Original `CIFListCtrl::SetItemGroupState` (**0x0063A100**, marker checks at **0x0063A15E** and **0x0063A1D3**) changes the group containing the hovered row and stops before the next 0xFF marker. The original text-wrapper function at **0x0064E930** was also inspected.

The port's append path in `CIFListCtrl::InsertItem` rewrote 0xFF to the row count, erasing those boundaries. Original **0x0063A395** instead uses `MOVZX ECX, byte ptr [EAX+1]`, then **0x0063A399** compares that zero-extended value with **0xFFFFFFFF**. That condition cannot be true for a byte. Consequently, the original retains the marker when copying the row into its list; simplifying this comparison to `BYTE == 0xFF` changed its behavior.

**Change:** remove the unreachable marker rewrite and preserve the original byte on append. Hover and pressed-state grouping can again stop between independent answers while retaining all wrapped lines of one answer. The item-count updates, return expression, indexed-insertion path, mouse hit testing and NPC action dispatch are retained. Appended boundary rows consequently return 0xFF as in the original, instead of the row index produced by the incorrect rewrite. Static verification of the rebuilt append function passed; in-game testing confirmed independent answer highlighting.

### NPC hover build verification

The final x86 Release build succeeded. Ghidra analysis of rebuilt `CIFListCtrl::InsertItem` (**0x779B50**) confirms that appending copies the row without replacing its 0xFF marker. Rebuilt `SetItemGroupState` (**0x77A040**) still uses those markers to find the start and end of the hovered group; `ClearHover` (**0x77A190**) resets that group.

An isolated native fixture compiled from the exact list functions reproduced the previous implementation's all-options highlight and passed **13 cases** with the correction. These cover three independent answers, both lines of wrapped answers, hover clearing, pressed state, invalid row bounds and preservation of a caller-provided marker. No game executable was launched by this check.

All **42 original client UI resources** match. Both installed EXEs have the same hash as the statically reviewed image, the previous EXEs are backed up, matching debug symbols are retained, and unrelated modules are unchanged. In-game testing confirmed independent NPC answer highlighting.

## First-entry Guide can hang while normalizing markup

**Symptom:** entering the world with a newly created Chinese character leaves the client unresponsive without an access violation.

Three bounded numeric thread samples place the main thread in `CPMLParser::NormalizeMarkupWhitespace`, reached through `CIFGGMenu::SelectEventGuide` and the controller-flags Guide notification. A targeted probe confirms that the token cursor equals the line length while the remembered separator is still LF. Only numeric cursor, length and delimiter values were retained; no character names, text contents or network packets were collected.

The original normalizer at **0x009B3B60** initializes its delimiter set with **NUL, CR, TAB and LF**. Instructions **0x009B3C07–0x009B3C1E** install the initial NUL entry and count 1 before adding the other three delimiters. The delimiter constructor (**0x004E8CA0**) itself starts empty. Original `CStringProcessW::ReadToken` (**0x00B9D580**, matching branch at **0x00B9D5DC**) updates the remembered delimiter when NUL is encountered at the end of a line.

The reconstructed normalizer registered only CR, TAB and LF. Once one of these had been read, the final token reached the end without replacing that remembered delimiter. The normalizer consequently repeated the same exhausted line forever. This is a shared markup-parser defect reached by the observed Guide topic; it is not evidence that every Chinese character or only Chinese characters trigger it.

**Change:** add NUL as the first delimiter, restoring the original four-entry set. The tokenizer, Guide selection, text data, packet handling and loop policy are unchanged. No timeout or arbitrary loop limit is added.

### Guide markup hang verification

An isolated native fixture compiled the exact normalizer, tokenizer and line-reader method bodies with standard wide-string storage. The previous implementation reproduced the exhausted-line hang; the corrected implementation passed **12 cases**, covering TAB, CR, LF, CRLF, repeated and mixed delimiters, trailing delimiters, unchanged plain markup, empty/blank input, and non-ASCII text. The fixture launched no game executable.

The x86 Release build succeeded. Post-link Ghidra inspection of `CPMLParser::NormalizeMarkupWhitespace` (**0x9590f0**) confirms the restored NUL/CR/TAB/LF delimiter set. All **42 original client UI resources** match. Both installed EXEs match the statically reviewed image by SHA-256, previous EXEs are backed up, matching debug symbols are retained, and unrelated modules remain unchanged. The regression fixture reproduces the reported Guide hang and verifies termination after the correction.

## Switching mastery tabs passes a cached pointer array to CRT free

**Symptom:** switching Chinese mastery/category tabs can crash the client during skill-board cleanup.

Both supplied dumps match the preceding release's PDB signature. They report an access violation inside heap deallocation. Their retained frame-pointer chains reach the same return address in `CIFSkillBoard::ClearSkillGroups`, immediately after its CRT `free(m_ppGroups)` call. Other stack candidates support the mastery/category click path, but are treated as candidates rather than a fully unwound stack.

Original `CIFSkillBoard::PopulateSkillGroups` (**0x0069D7B0**, allocation call **0x0069D80D**) obtains its pointer array from the CRT allocation entry **0x00B42753**. Original `ClearSkillGroups` (**0x0069BC20**, free call **0x0069BC88**) returns it through **0x00B4388E**, which reaches CRT `free` and `HeapFree`. Original `CIFSkill::RebuildMasteryCategories` (**0x006AACF0**, allocation call **0x006AB0EC**) uses the same CRT allocation entry for the category pointer array. Its original destructor (**0x006AA920**, free call **0x006AA99D**) uses the same CRT-free entry.

The source used unqualified `operator new(byteCount)` inside both window member functions. Because `CObjChild` defines an inherited class-specific allocation operator, C++ name lookup selects the window cache instead of global CRT allocation. Post-link Ghidra inspection confirms the preceding release calls `CMemPoolManager::Alloc` for these arrays, while the skill-board cleanup still calls CRT `free`. Passing an interior cached-pool pointer to `free` explains the reported heap access violations. The analogous category array also has a CRT-free destructor path.

**Change:** express both allocations as arrays of pointers (`new CIFSkillGroup*[nGroups]` and `new CIFSelectableArea*[m_byCategoryCount]`). Pointer element types select global array allocation and cannot inherit the window object's allocation operator. The original CRT-free paths are retained for these trivial pointer arrays with this toolchain, as in the reference binary. Actual window objects continue using the existing cache allocator. Window destruction timing, mastery selection, skills, packets and UI layout are unchanged. The reference's separate category-rebuild cleanup quirks are outside this allocator correction.

### Mastery pointer-array verification

An isolated native fixture compiled both actual allocation expressions inside classes inheriting a tracked class-specific allocation operator. The preceding expressions both selected the window cache. The corrected expressions passed **17 cases**, including zero and nonzero group/category counts, **200 repeated array allocation/free cycles**, and a check that a real window-object allocation still selects the inherited cache. The baseline was detected before attempting its invalid CRT free; the fixture did not launch a game executable.

The x86 Release build succeeded. Post-link Ghidra inspection confirms CRT array allocation in `PopulateSkillGroups` (**0x69c3b0**) and `RebuildMasteryCategories` (**0x6983c0**), with retained CRT frees in `ClearSkillGroups` (**0x69bc60**) and the skill-window destructor (**0x697970**). The prior Guide normalizer's NUL/CR/TAB/LF delimiter set remains present in the rebuilt image (**0x959110**).

All **42 original client UI resources** match. Both installed EXEs match the statically reviewed image by SHA-256, previous EXEs are backed up, matching debug symbols are retained, and unrelated modules remain unchanged. The allocation fixture verifies corrected ownership across repeated mastery-array cycles.

## Reverse-return destinations render as white squares

**Symptom:** opening the reverse-return map displays white squares instead of destination icons.

The original `CNIFWorldMap::LoadDestinationMarkers` (**0x006192F0**) assigns the static texture name at **0x00D99A2C** to every marker before acquiring its normal, focus and pressed textures. Instructions **0x00619389–0x00619395** copy the 40-byte string to the marker's string at **+0x40**. Ghidra static string inspection identifies it as `interface\worldmap\map\xy_returnicon.ddj`.

The source omitted that assignment. The destination records initially have an empty texture string, so the subsequent acquisitions cannot provide the intended textures and the draw receives a null texture. **Change:** restore the original assignment before all three acquisitions. The focus/press filename construction, marker positions, animation frames, hit testing and teleport requests are unchanged.

## Item Mall subcategory changes replace the panel background

**Symptom:** changing an Avatar subcategory gives the category panel a stretched tab-shaped background.

In original `CIFNewItemMallShopSlot::ClearVisibleItems` (**0x007E2810**), **0x007E28B5** loads the selected main-tab pointer from **this +0x9D4** into EBP; **0x007E28C1** moves that pointer into ECX before calling **0x007DFD80**, `CIFNewItemMallShopMainSlot::SetSelected(0)`. The source's preceding comment incorrectly claimed that the original receiver was the whole panel and directly assigned the main-tab picture to that panel.

**Change:** call `m_pSelectedMainTab->SetSelected(0)` on the original receiver. Remove the now-unused panel-side tab texture constant. The selected category resets normally while the host panel retains its background. Subcategory selection, item contents, preview rendering and purchase packets are unchanged.

## Mastery level-up confirmation truncates its mastery ID

**Symptom:** opening a mastery level-up confirmation can crash the client in `CIFSkillPracticeBox::SetPracticeData`, independently of the preceding mastery-tab pointer-array defect.

The new dump matches the preceding release's PDB signature. Its access violation reads address **0x20** in `WideToLString`, reached through `CTextStringManager::GetText`; a supporting stack candidate resolves to `SetPracticeData` while loading the mastery name. The rebuilt pre-fix code at **0x006A0D07** uses `MOVZX EAX,BL` before the mastery lookup at **0x006A0D11**, reducing the target ID to eight bits. A failed lookup is then used as a mastery record, producing an invalid string reference.

Ghidra analysis of original `SetPracticeData` (**0x007063D0**) shows the target ID loaded as a DWORD into EBP at **0x00706412**. The mastery branch passes that full value with **PUSH EBP** at **0x00706697** to `FindMasteryData` (**0x00937010**, call **0x007066A3**). Only the separate mastery-level argument is byte-sized; there is no corresponding byte conversion of the mastery ID.

**Change:** remove the `(BYTE)` conversion from the mastery-record lookup. The full DWORD target ID is preserved. Skill-mode lookup, text formatting, cost calculation, mastery-level handling, confirmation requests and missing-record policy remain unchanged. No null-record workaround is added in place of correcting the key.

This correction is separate from the mastery-tab pointer-array ownership fix.

### Destination icons, mall selection and mastery-confirmation verification

The x86 Release build succeeded. Post-link Ghidra inspection confirms the restored destination texture initialization in `LoadDestinationMarkers` (**0x984c40**), the selected-main-tab receiver in `ClearVisibleItems` (**0x73d0f0**), and the full-width mastery lookup in `SetPracticeData` (**0x6a0a80**).

An isolated native fixture compiled the complete `SetPracticeData` method body against a synthetic catalog and controls. The preceding implementation reproduced lookup of ID 1 from an input ID 257. The corrected method passed **12 cases**, covering IDs below, at and above the byte boundary, other full-width IDs, zero/current mastery-level costs, first and higher skill levels, and the unchanged unsupported-mode path. The catalog traps an invalid lookup before dereferencing it; no game executable was launched.

All **42 original client UI resources** match. Both installed EXEs match the statically reviewed image by SHA-256, previous EXEs are backed up, matching debug symbols are retained, and unrelated modules remain unchanged. The preceding Guide and mastery-array source changes are retained. In-game testing confirmed reverse-return destination icons, the Avatar subcategory background, and mastery level-up confirmation.

## Grab pet searches from the wrong object and cannot release an expired pickup lock

**Symptom:** an enabled grab pet does not collect nearby drops.

A bounded numeric-only observation confirmed an enabled cash pet with all pickup filters selected and no active request. The reference-data ID did not resolve to a world object; the live COS ID did. The pickup loop and target search ran repeatedly without selecting a target. No names, actual object IDs, positions, text or packet contents were logged.

Original `CDropItemManager::UpdatePetPickup` (**0x008AFB50**) loads the live COS ID from **SCOSInfo +4** at **0x008AFC69**, then passes it to `GetGidObject` at **0x008AFC70**. The source passed `dwRefId` at +0 instead, usually losing the existing pet object and searching from its fallback position. **Change:** look up `dwCosId`. Preserve the original missing-object fallback; an existing object with active-state bit **0x400** skips pickup, matching **0x008AFC7E–0x008AFC8B**.

Two timer reconstructions also differed. Original **0x008AFBCE–0x008AFBF4** processes a nonnegative generic countdown using the elapsed milliseconds, clears its associated value when it expires, and restores the -1 sentinel. Original **0x008AFC1F–0x008AFC40** subtracts elapsed milliseconds from the pickup cooldown, or zeroes it and clears request-state bit 2 at expiry. The source subtracted one per frame and never cleared the expired pickup-lock bit, which could permanently block further target searches. **Change:** restore those original elapsed-time and expiry transitions.

The pickup filters, target-distance calculation, request opcode/fields, successful-send marking and acknowledgement handling are unchanged. This corrects the observed lookup defect and the proven timer differences; it does not bypass ownership, range, inventory or server validation.

## Attached-effect callback uses a virtual-table address as an object

**Symptom:** a client crash was reported after a sequence of Roc Zoe kills. The matching dump returns into `CCompoundObj::ProcessAttachedCallbacks` from an invalid indirect call while rendering an attached effect. The count/species describes the reported reproduction; the defect is in the shared attached-effect path.

The saved receiver equals the `CEFEffect` interface virtual table. Its first entry resolves to `CEFEffect::Update`, but the next indirection treats that function's first four instruction bytes as another function address. Comparing the retained image bytes with the dump proves that the invalid call target is this misinterpreted prologue, rather than a valid code address.

Original callback polling (**0x00C2A700**, **0x00C2A74F–0x00C2A76D**) loads the stored callback object from the list node, loads its virtual table once, and calls the update slot with the object as receiver. It tests **AL**, matching `IEasyFxEffect::Update`'s byte return, and reads the current effect tick for each entry. Original cleanup (**0x00C2A670**) calls virtual slot +8 on each stored object, and original region shifting (**0x00C2A980**) calls slot +0x18 on that same object.

The source instead converted each object's `vptr` member into an `IAttachmentCallback*`, adding an extra indirection in polling, cleanup and region shifts. It also declared the update result as an int and read the tick outside the loop. **Change:** use the stored interface object directly in all three paths, declare the poll result as char, and obtain the tick per entry. The callback view's comment now distinguishes the object from its virtual table. List ordering, false-result removal, render/release/translate slot numbers, and borrowed ownership remain the same; callbacks are not deleted by the list.

### Grab-pet and attached-effect verification

An isolated native fixture compiled the complete pet pickup-update method against synthetic COS/object registries, positions, request gates and a non-networking message sink. It reproduced the preceding wrong-ID lookup and passed **20 cases** after correction: live-object and missing-object positioning, suppressed pets, pickup/type/player-state gates, pending requests, elapsed cooldown boundaries, generic timer sentinels, target/request rejection, filter forwarding, and the unchanged nine-byte pickup command with request flags. No live object identifiers or packet contents were captured by this fixture.

A separate native fixture detected the preceding vtable-as-object receiver before dispatch and passed **14 cases** using the corrected callback method bodies. Cases cover empty/null entries, mixed completion results, secondary-base interface pointers, per-entry ticks, borrowed ownership, release/clear behavior, region-shift forwarding order, and a false AL result with nonzero upper EAX bits. No game executable was launched by either fixture.

The x86 Release build succeeded. Post-link Ghidra inspection confirms the restored pet ID/timer paths in `UpdatePetPickup` (**0x499c80**), direct object receivers and byte-result handling in `ProcessAttachedCallbacks` (**0x5ddc20**), and direct receivers in `DrainAttachedCallbacks` (**0x5ddcc0**) and `OnRegionShift` (**0x5ddfa0**).

All **42 original client UI resources** match. Both installed EXEs match the statically reviewed image by SHA-256, previous EXEs are backed up, matching debug symbols are retained, and unrelated modules remain unchanged. The earlier client fixes are retained. Automatic pet collection was subsequently observed at runtime, including additions to existing stacks while every inventory slot remained occupied. The attached-effect correction has original-binary evidence, matching-dump analysis, and targeted regression coverage; these checks do not constitute a complete stress test of every effect.


## Auto-potion shortcut choices appear in reverse order

**Symptom:** The quickslot choices in the auto-potion window are displayed in reverse order, and the displayed choices no longer match their selected shortcut index.

**Original evidence:** `CIFAutoPotionSlot::OnCreate` (`0x741F20`) and `CIFAutoPotion::OnCreate` (`0x741980`) populate ascending bar and slot choices. `CIFComboBox::OpenDropDown` (`0x633590`, especially `0x6336E4..0x6337CA`) traverses the stored combo entries backwards and inserts each visible row at index zero. The reconstructed code traversed forwards while still inserting at zero, reversing the visible order.

**Change:** Restore the reverse traversal in the shared combo-box drop-down builder. Keep the stored item order, selection indices, notification messages, potion configuration, and shortcut encoding unchanged. This covers the HP, MP, and abnormal-status shortcut selectors and other users of the same combo control.

## Item skill tooltip throws on an empty reference list

**Symptom:** Opening an item tooltip can terminate the client with an uncaught `std::out_of_range` exception.

**Dump evidence:** Matching local debug symbols identify `CIFSlotWithHelp::AppendItemSkillHelp` and the checked `front()` access on `SItemReferenceEntry`. The special-item reference vector was empty. This is separate from the attached-effect callback crash.

**Original evidence:** The original tooltip at `0x67A480` also requires the first reference entry and reads its linked skill ID at `+0x1C`. `CItemData::CollectReferences` (`0x974FA0`) produces those entries. Its reconstructed implementation only handled companion objects, leaving the other indexed item types empty. Ghidra confirms the missing five-object branch (`0x97559E..0x975632`), the single skill / charged-item PSU1 branch (`0x9753A6..0x97551A`), and the socket-stone skill branch (`0x975558..0x975597`). The type tests and stream-map/key helpers were separately checked in the original binary.

**Change:** Restore the missing reference producers using the existing typed object and skill lookups. Preserve companion parsing, five-code order and zero entries for unknown objects, the last matching PSU1 map key for charged items, and socket-skill termination at the first empty parameter. The tooltip keeps the original first-entry contract; it is not replaced with a blanket exception catch or an empty tooltip.

## Grab-pet inventory capacity review

The original pickup driver (`0x8AFB50`) does not reject a request solely because every inventory slot is occupied. Such a guard would also prevent valid additions to an existing stack and gold pickup. The original command-result handler (`0x872590`) and pickup-result helper (`0x8AF960`) were inspected separately. The latter narrows the error to a byte before comparing it with wider error constants; those wider branches are unreachable in the reference binary as well. This review does not change that original behavior or add a new capacity policy. Runtime observation is kept separate from this static finding.


### Combo, item-reference, and capacity verification

- Both newly reported dumps match the same retained client symbols and the same checked first-entry access in `CIFSlotWithHelp::AppendItemSkillHelp`; they are the same item-reference failure.
- A native fixture reproduces reversed quickslot choices with the previous drop-down loop. The corrected loop passes six cases: empty, single-entry, shortcut-bar, numbered-slot, inserted-entry, and removed-entry lists.
- A separate fixture reproduces the previous missing skill reference. The exact restored collector passes 23 cases covering all restored branches, companion parsing, charged-item PSU1 selection, unknown-object preservation, socket-skill termination, type exclusions, and append semantics.
- The existing 20 pet-pickup and 14 attached-effect callback regression cases also pass with these changes retained.
- A bounded numeric-only live observation confirms that, while all pet inventory slots remained occupied, the quantity stored in existing slots increased. This supports valid stack merging rather than an inventory-capacity overflow. The observer detached automatically; no character names, text, packet payloads, or environment identifiers were recorded.
- The client build succeeded. Ghidra verification of the linked combo enumeration and item-reference collector passed against the original implementation. All 42 original UI resources and both copied executable hashes were verified, with the previous executable and matching debug symbols retained.
- In-game retesting confirmed the corrected auto-potion quickslot choices and item skill tooltips.


## Global-chat window fails while loading its layout

**Symptom:** Opening the global-chat input window can throw `std::out_of_range` before a message is sent. Matching dump symbols identify `CIFWholeChat::OnCreate` and `CInterfaceResource::CreateControlsFromLayout`.

**Original evidence:** `CIFWholeChat::OnCreate` (`0x7EF6F0`) passes the string at `0xDCDC3C` to `CInterfaceResource::SetResourceNameAndHash` (`0x8B50A0`), then creates the `Create` section. Ghidra inspection of the original string confirms the layout identifier `resinfo\ifwholechat.txt`. The reconstructed C++ literal used a single source backslash before `i`; the unrecognized escape removed that separator from the compiled identifier.

**Change:** Escape the backslash in the source literal so the compiled identifier matches the original byte for byte. Window layout logic, inventory-slot handling, text filtering, message formatting, and packet sending are unchanged.

## Re-entry crash in the original WAV copy path — behavior preserved

**Finding:** The second dump is a separate access violation in the memory-copy routine, called by `CWaveFile::ReadFromData` during `CPrimSound::FillBufferWithSound`. Numeric stack-object inspection confirms that the requested copy uses the whole archive-file length even though its source points inside that file at the audio payload. The copy extends beyond the source allocation.

**Original evidence:** `CWaveFile::OpenFromArchive` (`0xC66770`) stores the whole file length at `+0x30`, the data pointer at `+0x84`, and the data-chunk length at `+0x8C`. `GetSize` (`0xC66040`) returns `+0x30`. `ReadFromData` (`0xC66260`) caps its copy by that same whole-file length and copies from `+0x84`; it does not cap by `+0x8C`. The reconstructed code has the same behavior. The original sound-buffer creation and refill paths were inspected as well.

**Decision:** Preserve this original defect as explicitly requested. No WAV parser, copy bound, playback size, padding, or sound-buffer behavior is changed. This review diagnoses the re-entry crash; the global-chat layout correction is not a fix for it.


### Global-chat layout verification

The x86 Release build succeeded. Post-link Ghidra inspection confirms that the global-chat creation path uses the original layout identifier. The compiled malformed identifier is absent, all 42 original client UI resources match, and both installed EXEs match the reviewed image by SHA-256. Previous EXEs and matching debug symbols are retained.

The WAV reader, archive loader, and sound-buffer creation paths were statically reviewed again. Their source hashes are unchanged, and the WAV copy instructions match the preceding build after code-address normalization; the original whole-file copy limit and playback sizing are deliberately preserved. This build is ready for an in-game global-chat retest, and it intentionally does not resolve the diagnosed audio overread. No game executable was launched by the build or static checks.


## Active-buff tooltip appears to the right of its icon

**Symptom:** Hovering an active buff places its tooltip too far to the right, because placement uses the full buff panel instead of the hovered icon.

**Original evidence:** `CIFStateSlot::ShowTooltip` (`0x806640`) delegates local buff tooltips to `CIFMagicStateBoard::ShowStateTooltip` (`0x8051A0`). That function retains the hovered icon returned by `BuildHoveredStateTooltip` in EDI, stores it as the tooltip target, and calls `CGWnd::GetRect` (`0xB8F420`) with `ECX = EDI` at `0x8051F8..0x8051FA`. It separately reads the anchor mode from the board at `0x8051FF`. The reconstructed code instead called `GetRect` on the board itself.

**Change:** Obtain the rectangle from `pHovered` before calling `PositionNear`. Keep the board's anchor mode, tooltip contents, resizing, visibility, target pointer, and draw ordering unchanged. The shared `CIFHelperBubbleWindow::PositionNear` implementation (`0x776C00`), its spacing and screen-edge rules are unchanged. No compensating pixel offset is introduced. Original audio behavior, including the previously documented defect, is preserved.


### Active-buff tooltip verification

The x86 Release build succeeded. Post-link Ghidra inspection confirms that the hovered icon supplies the placement rectangle and the buff board still supplies the anchor mode. The shared tooltip-positioning instructions match the preceding build after code-address normalization. The original WAV-copy instructions also remain unchanged, and the preceding global-chat layout correction is retained.

All 42 original client UI resources match, both installed EXEs match the reviewed image by SHA-256, and the previous EXEs and matching debug symbols are retained. The corrected tooltip is ready for in-game retesting. No game executable was launched by the build or static checks.


## Thief/hunter NPC spawn leaves one byte unread and triggers a fatal assert

**Symptom:** A reproduced job-NPC spawn terminates the client in `AssertFailHandler`. A nearby mastery-tab interaction initially obscured the trigger. The initial dump was empty; a subsequent bounded numeric observation and valid matching dump identify the reproduced failure.

**Evidence:** The observed spawn handler ran immediately before the failure. The matching dump returns through `CGame::PumpClientMessages` to `BSAssertDialog` with assert line 186: opcode `0x3015`, 51 bytes read, 52 bytes written. `AssertFailHandler` deliberately writes to address zero, so that final access violation is the consequence of the unread-message assertion, not a mastery-array or sound-copy failure. Only protocol bookkeeping integers and code addresses were retained for this diagnosis; no spawn payload or character text was recorded.

**Original comparison:** Ghidra inspection of the original thief predicate (`0x779DD0`) and hunter predicate (`0x779E20`) requires bionic TypeID `1/2/1/2` and `1/2/1/3`. Both compare the TypeID3 mask with `0x80`, meaning TypeID3 1. `CICMonster::ReadSpawnData` (`0x9D3850`) uses these same tests before reading one disguise-selection byte and calling `BuildJobDisguise` (`0x9D3470`). The shared helpers' selection and disguise consumers (`0x9D3160`, `0x9D3470`) were checked as well.

**Change:** Correct the two reconstructed job-monster predicates from TypeID3 3 to TypeID3 1. The wrong tests skipped the disguise byte on job monsters, shifting the final spawn-type read and leaving one byte unread. Restore the original classification for all existing consumers, including disguise equipment selection. Keep the spawn parser's field order, ordinary-monster handling, final spawn-type read, packet-length assertion, and original invalid-data behavior. Do not discard the remaining byte or weaken the assertion. The previously documented original WAV defect remains unchanged.


### Job-monster spawn verification

A native fixture reproduces the preceding one-byte unread result with the exact old predicates and the disguise-read branch. The corrected predicates agree with the original bit masks for all 65,536 packed type words (131,072 predicate comparisons). Six synthetic stream-boundary cases cover thief and hunter records with and without the cash bit, ordinary monsters, and exclusion of the transport/COS type previously accepted incorrectly. The actual final spawn-type reader is retained in the fixture; no real packet payload or game executable is used.

The x86 Release build succeeded. Post-link Ghidra inspection confirms the restored job-monster tests in spawn, disguise, and selection consumers. Only four executable-section bytes differ from the preceding image, all inside the two corrected predicates; executable bytes outside those helpers match. The preceding buff-tooltip and global-chat corrections remain in the image. Source checks preserve the original message-length assertion, spawn dispatcher, mastery code, and previously documented WAV behavior.

All 42 original client UI resources match, both installed EXEs match the reviewed image by SHA-256, and the previous EXEs and matching debug symbols are retained. The corrected thief/hunter spawn path is ready for in-game retesting. No packet remainder is discarded to conceal the failure.


## Exchange completion updates the wrong inventory items

**Symptom:** After a completed player exchange, inventory contents remain stale or incorrect until a teleport reloads them.

**Original evidence:** The completion handler for opcode `0x3087`, `CNetProcessIn::OnExchangeCompleted` (`0x88BB50`), first calls `CIFExchange::GetItem(false, index)` at `0x88BBC7..0x88BBCD` and inserts each valid received item through `CIFInventory::RefreshSlot(-1, item)` (`0x6B7770`). Its second loop calls `GetItem(true, index)` at `0x88BC54..0x88BC5B` to subtract the given stack quantity or clear the source inventory slot, update shortcuts, and remove collected letters. The reconstructed handler reversed both selectors.

Ghidra confirms the physical list mapping independently: `GetItem` (`0x7B2320`) selects `+0x838` for false and `+0x1DF8` for true, with item stride `0x1D0`. `SetSlotItem` (`0x7B3AD0`), the two list-clear functions (`0x7B3380`, `0x7B3400`), and the list-update handler (`0x8806B0`, opcode `0x308C`) agree with those offsets. In the list-update handler, the local offer uses true. The existing member/parameter labels in the reconstructed exchange window are misleading; the fix follows original code and offsets rather than renaming or reversing the shared helpers.

**Change:** Restore only the two completion-handler selectors: false for received items and true for given items. Preserve insertion-before-removal order, first-free-slot selection, partial-stack subtraction, shortcut and letter updates, completion notifications, and window closure. No extra refresh, packet change, server change, full-inventory workaround, or original-behavior change is introduced. Previously documented original defects remain unchanged.


### Exchange completion verification

A native fixture executes the actual inventory-mutation loops against synthetic item and UI stand-ins. Eight cases cover receiving only, giving only, partial-stack giving, two-way exchange, full-stack giving, all twelve exchange slots, no item transfer, and receipt of a stack when another stack already exists. It checks final inventory contents and quantities, shortcut updates, and letter additions/removals. The previous selectors reproduce incorrect results in seven cases; all eight pass with the original selectors restored. No real item data, packet payload, player text, or game executable is used by this fixture.

The x86 Release build succeeded. Post-link Ghidra inspection confirms false for the incoming list and true for the outgoing list, and retains the original item-update order. Executable-section bytes outside the completion handler match the preceding image, preserving the shared inventory refresh, exchange-list helpers, prior client fixes, and original defects.

All 42 original client UI resources match. Both installed EXEs match the reviewed image by SHA-256; previous EXEs and matching debug symbols are retained. The corrected exchange is ready for an in-game retest, including both sides of a transfer and partial-stack quantities. No game executable was launched by the build or static checks.


## Action-window icons have empty tooltips

**Symptom:** Several action-window icons, including Exchange, have no tooltip, while actions such as Sit Down still show one.

**Original evidence:** `CActionWndData::Read` (`0x976E60`) reads the display-name token and then the column-4 UIIT key into a temporary wide string. At `0x976EF8..0x976F04`, it calls the wide-string assignment routine (`0x46ED50`) with the temporary as source, position zero and count -1, and with `ECX = this + 0x0C`. This is `m_Data.strUIITStrID`, not the temporary. It then reads the icon token. `CIFAction::OnCreate` (`0x6A4870`) looks up that retained key to set each slot's tooltip, excluding the existing special-case action. `RefreshActionCaptions` (`0x6A4320`) separately replaces the Sit Down, pickup, training-camp and party-match captions, explaining why those can still have text even when the initial parser is wrong.

**Change:** Assign the UIIT key to its original record field instead of erasing the temporary. Correct the misleading parser comments that described the reconstruction error as an original defect. Keep all seven column reads, IDs, icon conversion, slot mapping, localization and special-case tooltip rules unchanged.

**Hover timing review:** Original `CGWnd::SetHoverWindow` (`0xB9DBB0`) immediately sends hover-leave `0x400A` and hover-enter `0x4009` when the hovered window changes. `CIFWnd::OnWndMessage` (`0x652FB0`) invokes the tooltip handler directly for hover-enter. These paths agree with the reconstruction and contain no added tooltip-delay timer. No timing, GPU setting or global rendering behavior is changed. Perceived frame/render lag remains unconfirmed.


### Action tooltip verification

Three synthetic rows exercise the actual seven-column parser with short and long tooltip keys, enabled and disabled records, and different slot groups. The fixture checks the return ID, enable flag, tooltip key, icon, slot group, slot index, and total column reads. All three rows fail with the preceding parser and pass after the original assignment is restored. No real account data or game executable is used.

The x86 Release build succeeded. Post-link Ghidra inspection confirms the retained key assignment with destination `this + 0x0C`, and the existing action-slot setup and immediate hover notifications. All 42 original client UI resources match, unrelated release modules remain unchanged, and the previous EXEs and matching symbols are retained. The Build-folder EXE matches the reviewed image by SHA-256. The correction is included in the subsequently deployed combined portrait build described below; in-game verification remains pending.

## Exchange portrait investigation (initial narrowing)

The portrait drawing and setup paths (`0x7B21B0`, `0x7B2A20`), appearance-copy wrapper and loader (`0xA61C30`, `0xA619E0`), animation refresh, and preview camera (`0x4FFC50`) were compared with the original. The original framing constants were read through Ghidra: focus height 9, distance 40, field of view 30, and head-framing constants 17, 0.5 and 25. No portrait rotation or framing change is justified by those comparisons.

A bounded read-only observation retained numeric state only. The stored preview models have identity world rotation, and neither stored skeleton has an active bone-scale flag. The exchange panel was hidden during the observation, so no portrait render pass was captured. The subsequent visible reproduction described below isolated a render-state error. No corrective yaw, guessed offset, or bone-scaling change is applied.


## Exchange portraits show rear surfaces over the face

**Symptom:** An exchange portrait appears to have its head facing backward, and another portrait shows stray hair or equipment in front of the face.

**Numeric evidence:** A foreground reproduction confirms that both models have identity world rotation, no active bone scaling, and head/neck CPU pose matrices consistent with the original local-parent and inverse-bind products. During 111 exchange drawing cycles, all 4,172 observed indexed draw calls had depth testing enabled but depth writes disabled. Thus rear surfaces can overwrite nearer surfaces; rotating the model or changing a head offset would conceal the cause.

**Original comparison:** In `RenderModelPreview` (`0x4FFC50`), immediately after the renderer queue is consumed, the original disables lighting (render state `0x89`), depth testing (`7`), and fog (`0x1C`). Instructions `0x4FFFD9..0x4FFFE2` pass zero and state `0x1C` to `CRStateMgr::SetRenderState` (`0x471360`). The reconstructed code instead passes `0x0E`, `D3DRS_ZWRITEENABLE`. Static Ghidra inspection of the observed build confirms this wrong `0x0E` at `0xAA4E2C`. This leaves depth writes disabled for subsequent portrait draws.

**Change:** Restore only `D3DRS_FOGENABLE` in place of `D3DRS_ZWRITEENABLE` at that cleanup call. Preserve the incoming depth-write state as the original does. Do not add a compensating depth-write setter, alter yaw, change the skeleton or equipment, or modify framing, camera constants, draw ordering, culling or blending. Original behavior and previously documented original defects remain unchanged. The action-tooltip key correction is included in the same build.


### Portrait depth-state verification

The x86 Release build succeeded. Post-link Ghidra inspection confirms the cleanup call uses fog state `0x1C`, with no depth-write-disable call in the preview helper. Exactly one executable-section byte differs from the preceding action-tooltip build: the state identifier changes from `0x0E` to `0x1C`. All executable bytes outside the preview helper match, including animation, bone poses, material handling, message assertions, and the original audio behavior.

The final image also retains the action-parser assignment to object `+0x0C` and the corrected exchange-completion list selectors. All 42 original client UI resources match, unrelated release modules remain unchanged, and both installed EXEs match the reviewed image by SHA-256. Previous EXEs and matching debug symbols are retained, including the different preceding Build and test-client versions.

The combined portrait and tooltip build is ready for an in-game retest after restarting the client. No game executable was launched by the build or verification. The bounded numeric observers have detached.

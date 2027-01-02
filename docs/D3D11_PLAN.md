# D3D11 port — discovery and plan (no code changed)

Date: 2026-12-29. Scope: discovery and planning only. No source code was modified for this
document (`git status` clean except this file). Phase 1 (BSLib MemPool, see §8) is untouched.

Evidence IDs used below (E-numbers are cited in tables):

| ID | Evidence |
|---|---|
| E-01 | This checkout, `master` @ `8e96735a`; `git fetch origin` done; no `renderer/` directory; no `CLIENT_RENDERER` / `OPENVSRO_CLIENT_RENDERER_DX11` / `d3d11.h` anywhere under `SilkroadOnline/Client` (grep: no matches). |
| E-02 | `docs/MODERNIZE.md:5-7,138-139` — only VS2026 x64 builds remain; x86/VC++2005 dropped Dec 2026 (last x86 commit `70a180e27`); client uses last D3DX9 (`D3DX9_43.dll` next to client). |
| E-03 | `targets.py:796` — client links `d3d9.lib`, `toolchain\d3dx\Lib\x64\d3dx9.lib`, `dsound.lib`, `dxguid.lib` (x64 D3DX9). |
| E-04 | `docs/HANDOVER_client_port.md:12` (2026-12-03, stale) — analysis closed: 68,421 client functions, 2,443 ported, 13,519 pending, 33,875 library, 16,386 dead; `docs/address-map.tsv` = 36,901 rows total (counted this session). |
| E-05 | `C:\Users\ImPro\Downloads\Compressed\dx11-export\README.txt:1-15` — 4 commits on base `6566236d`; apply with `git am --keep-cr`; build `CLIENT_RENDERER=dx11` (define `OPENVSRO_CLIENT_RENDERER_DX11`), **x86 MSVC**. |
| E-06 | Patch headers 0001–0004 (subjects, bodies, stats) read in full this session; see §2. |
| E-07 | `docs/client-engine-upgrade.md` as added/updated by the patches (reconstructed from patch hunks; identical copy exists in the study worktree, E-09). |
| E-08 | Base commit `6566236d3df889b1601e398f25fde4f0c613b150` is **absent** from this repo after `git fetch origin` (`git cat-file` fails; not on `master`/`modernize`). Bundle clone fails: "Repository lacks these prerequisite commits". |
| E-09 | Study copy `C:\Users\ImPro\.local\share\opencode\worktree\d36ade\dx11-export-study\` contains the applied `renderer/` files (23 files) and `docs/client-engine-upgrade.md` (8,643 bytes), but its `targets.py`/`build.cmd` contain **no** `CLIENT_RENDERER`/`dx11` wiring (grep: no matches) and its `.git` link is broken. Treat as an incomplete/stale copy, not a runnable tree. |
| E-10 | `C:\Users\ImPro\Downloads\Compressed\Client\sro_client.exe` (user-confirmed client path): 10,126,336 bytes, SHA-256 `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`, PE machine `0x8664` (x64), ImageBase `0x140000000`, timestamp 2026-12-29. This is an x64 **rebuild**, not the original 32-bit client. |
| E-11 | IDA headless session `9ece696c` on a temp copy of E-10 (auto-analysis off): `imagebase=0x140000000`; imports include `d3d11!D3D11CreateDeviceAndSwapChain` @ `0x140714C70`, `Direct3DCreate9` @ `0x140714C80`, `D3DCOMPILER_47!D3DCompile`, and 32 `d3dx9_43` imports. Session closed without saving. |
| E-12 | `C:\Users\ImPro\Desktop\SRO_Client_Analysis_Report.md` describes a **different** exe: 14,176,256 bytes, x86-32, ImageBase `0x00400000`, entry VA `0x00D22E62`, imports `d3d9.dll!Direct3DCreate9`, SHA-256 `e1bc0d3a…` ("Rigid Silkroad" build). A disk search for a 14,176,256-byte exe under Desktop/Downloads/Documents found **no such file**. |
| E-13 | Current-tree D3D9 counts (script over `SilkroadOnline/Client` `*.cpp/*.h`, this session): `IDirect3D*9` 598 refs / 561 lines / 173 files; `D3DX*` 2,070 lines / 285 files; `SetRenderState` 632; `SetTextureStageState` 870; `SetTransform` 83; `DrawPrimitive*` 106; `SetVertexShader/CreateVertexShader` 23 refs / 9 files; `Direct3DCreate9` 3 sites; DirectSound 151 refs / 17 files; XAudio2 0. |
| E-14 | Device-creation sites in current source: `client/CD3DApplication.cpp:1143`, `client/CGFXVideo3d.cpp:146`, `client/CDDJD3D.cpp:44` (throwaway helper pair for DDJ loads). Globals: `g_pd3dDevice` @ `0x0110F7CC` (`CGFXMainFrame.cpp:32`), `g_RStateMgr.m_pDevice` @ `0x01112428` (`CRStateMgr.h:13,167`). |
| E-15 | Shader path in current source: `CVertexShader.cpp:66-68` — `AssembleShader(...)` then `g_RStateMgr.m_pDevice->CreateVertexShader(...)`; header comment cites `AssembleShader (0xC81970)` (`CVertexShader.cpp:2`). |
| E-16 | `git status --short` clean at start and end of discovery (only this new doc). BSLib MemPool files present at `JMX_Library/EngineCommon/MemPool.h` (`CMemPool : CAllocPool`, line 18) — untouched. |

---

## 1. `PLAN.md` / `evidence/*.md` — missing; what is already ported

**Finding: neither `PLAN.md` nor `evidence/` exists in this checkout.** A recursive search for
`PLAN`, `evidence`, `task_plan`, `HANDOFF`, `findings`, `progress` found no such planning files
(only `*Progress*` source files). The instruction to "read PLAN.md and evidence/*.md" cannot be
satisfied as written; the authoritative status documents actually present are `README.md`,
`docs/MODERNIZE.md`, `docs/HANDOVER_client_port.md`, `docs/PORTING_RULES.md`, and
`docs/address-map.tsv`. If a `PLAN.md`/`evidence/` set exists elsewhere (e.g. another machine or an
uncommitted folder), it was not available to this discovery — **UNKNOWN**.

What those documents establish (with dates — all pre-date the Dec-2026 x64 cutover except
MODERNIZE):

- **Servers/libraries (most complete):** full C++20/VS2026 x64 rewrite of the Joymax servers;
  packet/file layouts byte-checked (`check_packets.py`/`check_layouts.py`, 160 types identical);
  farm tests pass login/world/chat/logout in mixed x86/x64 builds (historic), x64 client played
  login → town → dungeon → UI windows (MODERNIZE "Results"). Linux port started (`docs/LINUX.md`).
- **Client (partial, D3D9-only):** analysis of all 68,421 functions closed 2026-12-03 with only
  2,443 marked ported and 13,519 pending (E-04; numbers are from Dec 3 and are certainly stale —
  the address map has since grown, but no newer census exists in-repo). The giant/UI tier
  (entity base chain, CIF/NIF/CPS window chains, ~277 message maps) is analyzed; many bodies
  remain follow-ups (HANDOVER "Parked"/"Leftover analyses"). The current client builds and runs
  as **x64 + D3DX9_43** (E-02, E-03, E-10 imports). Chat-by-keyboard, NPCs, fights/skills,
  teleporting, sound, and long sessions were **not** tested in the x64 client (MODERNIZE "Open").
- **Renderer:** 100% D3D9/fixed-function today (E-01, E-13). No D3D11 code exists in this tree.

## 2. `dx11-export` inventory — what each file is and how it applies

Directory: `C:\Users\ImPro\Downloads\Compressed\dx11-export\` — 6 files total (E-05, E-06):

| File | Size | What it is |
|---|---|---|
| `README.txt` | 727 B | Apply instructions + build flag (E-05). |
| `0001-…-CL.patch` | 282,487 B | Commit 1/4 `efcd7332`: introduce `CLIENT_RENDERER`, `gfx` layer (`GfxTexture/GfxBuffer/CD3D11Backend/CD3D11Buffer/CD3D11Surface/CD3D11Texture`), tests `D3D11RendererTest/D3D11StateTest`. 79 files, +3,907/−275. Body states: game still renders via D3D9 in both builds. |
| `0002-…-.patch` | 57,820 B | Commit 2/4 `700fcd01`: `CD3D11VertexShader` (HLSL port of `shader\vss0.c`/`vss2.c`, all 195 `CObjRendererVS` permutations, two-bone skinning) + `D3D11VertexShaderTest`. 17 files, +793/−37. Game still D3D9-only. |
| `0003-…-.patch` | 57,574 B | Commit 3/4 `8ec29ac5`: remaining fixed-function effects in `CD3D11StateMgr` (specular, bump-env, projected/camera-space texcoords, clip plane, point size via geometry shader), DXT2/4 + DXT mip completion in `CD3D11Texture`, `D3D11EffectsTest`. 11 files, +722/−47. Game still D3D9-only. |
| `0004-…-.patch` | 357,985 B | Commit 4/4 `2ca5eebd` (**cut-over**): dx11 build creates no D3D9 device; `GfxTypes.h/GfxDevice/GfxApp.h/GfxShader.h` switch types/calls; `CRStateMgr → CD3D11StateMgr`; DDJ via `CreateFromDDS` (power-of-two rounding); Win32 cursor. 180 files, +1,576/−582. |
| `dx11-4-commits.bundle` | 153,286 B | Git bundle, head `2ca5eebd` (`refs/heads/dx11`). Incremental: requires base `6566236d…` (E-08). |

**Application method: source patches only.** `git am --keep-cr 0001…0004` on a tree containing
`6566236d`, or fetch the bundle (E-05). There is **no DLL hook and no binary patch** anywhere in
the export: no `.dll`, no byte patterns, no hook code, no runtime addresses. The unit of change is
C++ source behind `#ifdef OPENVSRO_CLIENT_RENDERER_DX11` (study-tree headers, E-09/E-11 style:
`GfxTypes.h:8-26` typedefs `GfxDevice/GfxTexture/GfxVertexBuffer/…` to the `CD3D11*` classes;
`CD3D11StateMgr.h:18-26` lists covered/not-covered fixed-function surface).

**Completeness caveats (author's own words, E-07):** patches 1–3 are groundwork/tests with the
game still on D3D9; patch 4 reports *"Seen running: character selection and the world in Jangan"*
but **not checked**: fullscreen, resizing/Alt+Tab, reflection/glow/shadow options, screenshot key,
guild marks, long session, side-by-side DX9 comparison; plus a known divergence (viewport-scoped
clear clears the whole target). `IDirect3D9` is still created in the dx11 build for adapter/mode
enumeration and caps. The dx11 client ignores server-modified `vss0.c/vss2.c` (HLSL is compiled
in). Treat the series as a promising x86 prototype, **not** verified-complete: its tests
(`renderer/test/D3D11*Test.cpp`) are standalone D3D9-vs-D3D11 pixel comparisons, not in-game runs.

**Base-tree problem (load-bearing):** base `6566236d` ("client: show attendance icon on interface
startup") does not exist in this repo or on `origin` (E-08), and the patches target **x86 MSVC**
(E-05) while this tree is x64-only (E-02/E-03). Direct `git am` onto current `master` is therefore
expected to conflict/fail; the amount of drift is **UNKNOWN** until a trial apply is attempted on a
scratch branch (Phase A, §7 — not done here, per "do not modify source").

Unique files touched across the series: **214** (79+17+11+180 with overlaps), concentrated in
`SilkroadOnline/Client/client/` (UI `CIF*/CNIF*`, fonts, textures, `CRStateMgr`, `CObjRenderer*`),
`Landscape/MapEngine/` (`SWorld`, cache/atmosphere), new `client/renderer/` (23 files incl. 4 tests),
plus `targets.py`, `build.cmd`, `docs/client-engine-upgrade.md`.

## 3. Client-address verification (IDA)

The patches contain **no runtime VAs to verify** (§2). The only client addresses in play are the
original-exe VAs recorded in `docs/address-map.tsv` and source comments (layout offsets, globals).
Those VAs describe the 32-bit original (ImageBase `0x400000`, E-12). The exe actually present at
the confirmed client path is the x64 rebuild (E-10/E-11). Checks (IDA session `9ece696c`, temp
copy, auto-analysis off — function definitions may be incomplete, so `null` means "not a defined
function at this VA in this DB", E-11):

| Address (32-bit VA) | Claimed identity | Present x64 exe (E-10/E-11) | Original x86 exe (E-12) | Evidence |
|---|---|---|---|---|
| `0x00BB0910` | `CD3DApplication::CD3DApplication` (address-map) | **MISMATCH** — `lookup_funcs: null / Not a function`; imagebase is `0x140000000`, so VA `< imagebase` | **UNCHECKED** — exe not on disk | E-04, E-11 |
| `0x00BB1E30` | `CD3DApplication::Create` (address-map) | **MISMATCH** (same) | **UNCHECKED** | E-04, E-11 |
| `0x00C5A710` | `CVertexShader::CVertexShader` "Construct" (address-map) | **MISMATCH** (same) | **UNCHECKED** | E-04, E-11 |
| `0x01112428` | `g_RStateMgr.m_pDevice` global (`CRStateMgr.h:13`) | **MISMATCH** (same; below imagebase) | **UNCHECKED** | E-14 |
| `0x0110F7CC` | `g_pd3dDevice` global (`CGFXMainFrame.cpp:32`) | **UNCHECKED** by lookup (not queried); VA-space argument identical to above rows | **UNCHECKED** | E-14 |
| `0x1407B0910` | RVA-equivalent of `0x00BB0910` in x64 DB (test) | **MISMATCH** — also `null / Not a function` (x64 codegen/layout differs from x86; RVA equivalence does not hold) | n/a | E-11 |

No **MATCH** is claimed for any VA. Imports (E-11) are the positive control: the DB *did* load and
parse — `D3D11CreateDeviceAndSwapChain`, `Direct3DCreate9`, `D3DCompile`, and the `d3dx9_43` set are
all present — so the nulls above are meaningful for VA space, with the auto-analysis-off caveat for
function boundaries. **To upgrade any row to MATCH, the original 32-bit exe (E-12 fingerprint) must
be supplied and opened; until then all original-VA rows stay UNCHECKED.** (The study-tree x64 exe
already importing D3D11 — E-11 — also suggests that exe was built from a dx11-carrying tree;
which tree exactly is **UNKNOWN**.)

## 4. D3D9 usage map in the current source

Counts are this session's grep over `SilkroadOnline/Client` (E-13); the patch doc's older figures
(447 refs/148 files; 2,095 D3DX lines/288 files, E-07) are close in spirit but stale — use E-13.

- **Device creation (3 sites, E-14):** `CD3DApplication` (adapter/mode/present-params/reset owner —
  the DX version of the sample framework class; patch doc E-07 describes the same role),
  `CGFXVideo3d` (`GetDevice()` used by camera/world), and a throwaway device in `CDDJD3D` for
  one-off DDJ texture work. Shared globals `g_pd3dDevice` (`0x0110F7CC`) and
  `g_RStateMgr.m_pDevice` (`0x01112428`, `CRStateMgr.h:167` member `+0x000`).
- **Central state hub:** `CRStateMgr`/`g_RStateMgr` — every `SetRenderState` (632), texture-stage
  state (870), sampler state, transform (83), light/material, stream/indices, and draw
  (106 `DrawPrimitive*`) funnels here or through the raw device pointer it exposes. Many callers
  still grab `g_RStateMgr.m_pDevice` directly (e.g. `SWorld.cpp:2994`, `SBlockCache.cpp:574`,
  `SAtmosphere.cpp:495,541`, `CCamerWorkingObject.cpp:138,156`, `CIBStatic.h:90`).
- **Fixed-function surface to reimplement in HLSL:** 3 texture stages (DISABLE/SELECTARG/MODULATE/
  ADD/SUBTRACT + alpha blends), alpha test, fog, texture transforms incl. projected/camera-space,
  specular, bump-env luminance (water + `CRTModBumpEnv`), 1 user clip plane (`SWorld` reflection
  pass), point size (stars), lights (incl. spot-as-point), FVF **and** vertex-declaration paths,
  triangle fans. The patch series' coverage list (`CD3D11StateMgr.h:18-26`, E-09 headers) matches
  this surface; explicitly **not** covered there: fixed-function skinning (XYZBn), pixel shaders,
  indexed fans; stencil is switched off only.
- **Shaders:** the only client-loaded shaders are `shader\vss0.c`/`vss2.c` from Data.pk2, assembled
  at runtime via `AssembleShader` → `CreateVertexShader` (E-15); `CObjRendererVS` selects among
  195 permutations (patch 2, E-06/E-07). No pixel shaders in the original path (per E-07 header).
- **Textures/resources:** DDJ/DDS loading through D3DX (`D3DXCreateTextureFromFileInMemory[Ex]`,
  cube/volume variants — all imported, E-11), `CDDJFile/CDDJTexture/CPrimTexture`, async path
  (`AsyncTextureList`, `CTextureLoadingManager`, `CTextureCache`), render targets/surfaces
  (reflection, glow/shadow options), LOD copy in `CDDJFile`.
- **UI & fonts:** the entire `CIF*`/`CNIF*` window tree draws textured quads via `CRStateMgr` +
  FVF (hence the patches touching ~70 UI files); text via `CNGFontCharManager`/`CGFontCharManager`/
  `CGFontTexture`/`CNGFontTexture`/`SGFontChar` glyph-texture batches (device grabs at
  `CNGFontCharManager.cpp:470,521`). Cursor via `DXUtil` device cursor (`DXUtil.cpp:147`) — D3D11
  needs the Win32 cursor (patch 4 does this). Occlusion via `CVisibleChecker` (`IDirect3DQuery9`,
  `CVisibleChecker.h:5`) — patch 4 moves queries behind `GfxShader.h`.
- **Audio (for later targets):** DirectSound 151 refs/17 files, XAudio2 zero (E-13); engine in
  `CDxSound`-family classes. No asset-cache/PK2-background-loader exists beyond the archive
  readers (`CJArchiveFm`/`IFileManager`, `GFXFileManager.dll` ships next to the exe, E-10 dir listing).

## 5. Can D3D11 be built in the source rebuild now, or must it hook the original exe?

**Inside the source rebuild — yes, and that is the only credible route.** Reasons:

1. The reference series *is* a source-rebuild port and, on its x86 base tree, reached a running
   dx11 client (char-select + Jangan world) behind `CLIENT_RENDERER=dx11` (E-06 patch 4 body,
   E-07). The architecture (gfx typedef layer + `CD3D11StateMgr` mirror + HLSL fixed-function
   replacement) is independent of x86/x64; nothing in it depends on binary addresses.
2. This tree already builds the client as x64 against the last D3DX9 (E-02/E-03) and the exe at
   the client path already imports `D3D11CreateDeviceAndSwapChain` (E-11), proving the toolchain
   side (Windows SDK `d3d11/d3dcompiler/dxgi`) is available in principle — exact build provenance
   of that exe is **UNKNOWN** (§3), so this is supporting, not conclusive, evidence.
3. A DLL/binary-hook route against the original 32-bit exe would have to interpose a D3D11 device
   behind ~598 D3D9 interface references (E-13) in layout-pinned classes (e.g. `CGFXMainFrame`
   asserted `0x490`, E-07), fake COM vtables for device/texture/buffer/query objects, and translate
   every fixed-function call at runtime — strictly harder, no fallback story, and it still needs
   the original exe (§3: currently absent). **Recommendation: no hook/DLL work unless a
   binary-only constraint is imposed.**

**But:** the series cannot be landed by blind `git am` onto current `master` — base commit absent
(E-08), x86-vs-x64 drift, and build wiring already missing in the study copy (E-09). Phase A is
therefore a *replay/port* of the four commits onto the x64 tree (or onto the last x86 commit
`70a180e27` if an x86 line is ever revived — not recommended), resolving conflicts file-by-file
against the §4 map. Expected conflict volume: **UNKNOWN** until a trial apply on a scratch branch.

## 6. Is a 1.5 GB asset cache safe in a 32-bit process?

**No — not as a resident 1.5 GB cache in the original 32-bit process.** Arithmetic (user-mode VA):

- 32-bit process VA = 4 GiB theoretical, 2 GiB usable by default; `/LARGEADDRESSAWARE` on 64-bit
  Windows raises the user limit to 4 GiB. LAA alone does not create headroom: image (~10–14 MB),
  DLLs and their heaps, thread stacks (default 1 MB reserved each), the D3D9 driver's in-process
  allocations, and the game's own pools all consume the same 4 GiB.
- D3D9 resources are the hidden tax: every texture/buffer has a CPU-side VA footprint (driver
  bookkeeping + lockable system copies) on top of VRAM. A 1.5 GiB CPU cache *plus* decompressed
  GPU copies of the same assets *plus* fragmentation (variable-size cache blocks in a 32-bit heap;
  MemPool fixed-block pools mitigate this only for fixed-size object classes) invites
  allocation failure long before the nominal limit — the classic failure is not "out of memory"
  but "no contiguous block of N MB".
- The rebuilt client is **x64** (E-10: ImageBase `0x140000000`, ~128 TiB VA): there, 1.5 GiB is
  unremarkable and the binding limits become commit charge / RAM / VRAM, not VA. (The x64 exe's
  LAA flag is therefore moot.) If the cache is ever backported to a 32-bit binary, cap the resident
  cache far lower (budget ≤512 MiB–1 GiB of *VA including GPU-resource overhead*, with eviction)
  and stream from PK2 instead of pinning.
- Design rule either way: cache **compressed** DDS/DDJ payloads on CPU; create D3D11 GPU resources
  on demand and let the GPU evict; never hold both a decompressed CPU copy and a GPU copy of the
  same texture. Budget in *committed bytes*, measured (log), not in nominal file sizes.

## 7. Phases (Phase A = visual parity; each phase has a look/log test)

**Phase A — bring the dx11 series onto current x64 master at visual parity.**
Replay patches 0001→0004 semantically (typedef layer → buffers/textures → vertex-shader HLSL →
fixed-function effects → cut-over), wire `CLIENT_RENDERER=dx11` in `targets.py`/`build.cmd` for
x64, keep dx9 default. *Tests (eyeball + log):* (a) `build.cmd CLIENT_RENDERER=dx11 client`
succeeds, dx9 build still succeeds; (b) standalone `renderer/test` exes pass (pixel readbacks vs
D3D9); (c) launch to char-select → enter world in Jangan: terrain, water+reflection, models/
monsters+skinning, effects, UI windows, minimap, text all match the dx9 build screenshot-for-
screenshot; (d) the patch-4 unchecked list (E-07): fullscreen toggle, resize, Alt+Tab away/back,
reflection/glow/shadow options on/off, screenshot key, guild marks, 30-min soak — each logged
pass/fail. *Exit:* parity checklist green or divergences ticketed; no fix silently changes dx9.

**Phase B — parity hardening (still no enhancements).**
Side-by-side capture harness (same account/scene, both renderers), fix viewport-clear divergence
and any remaining direct-device leaks found by grep (`IDirect3DDevice9*` outside the gfx layer =
0 in dx11 build). *Test:* automated diff of paired screenshots beyond a stated tolerance must be
empty on the Phase-A scenes; log lists every remaining `IDirect3D9` use (caps/enumeration only).

**Phase C — engine: PK2/background loading + bounded asset cache.**
Async PK2 reader (loose-file override first), streaming texture/mesh cache with the §6 budget,
loading without hitching traversal. *Test:* log shows cache hits/evictions and peak committed
bytes under budget; teleport/rides between regions show no multi-second stalls and no
missing-texture flashes; forced-eviction run stays stable. (x64 build: budget is RAM/commit, §6.)

**Phase D — audio: XAudio2/WASAPI with DirectSound fallback.**
Replace the 151-ref DirectSound path (E-13) behind the same class surface; stream music/effects
from the cache. *Test:* log-in/world/music/SFX audible, no crackle at 30-min soak; fallback flag
reproduces DirectSound behavior; mute/pause/device-unplug handled without crash.

**Phase E — enhancements (only after A–D):** GPU instancing (terrain/props), GPU skinning
(characters), multithreaded scene prep, cheaper shadows/reflections, normal mapping, morph meshes.
One at a time behind build/runtime flags. *Test per item:* before/after screenshots + a logged
frame-time measurement in the same scene (threading must not change draw order where order is
visible, cf. `SWorld::RenderVisibleObjects` hash-order note in MODERNIZE).

## 9. Phase A verification results (2026-12-30, branch dx11-port @ 6a0cc30c)

All in-game checks via `Silkroad.exe` launcher → Start → login 1/1 → char select → world,
screenshots taken by desktop capture (1366×768). dx11 exe swapped into the Client folder
(original backed up as `sro_client_user_backup.exe`, restored after; SHA-256 verified).

| Check | Result | Evidence |
|---|---|---|
| dx9 build still links | PASS | `build.cmd client` LINK ok (9,925,632 B) |
| dx11 build links, imports D3D11 | PASS | `build\dx11\bin\sro_client.exe`; dumpbin: `D3D11CreateDeviceAndSwapChain`, `D3DCompile` |
| Renderer/State/Effects standalone tests | PASS | RendererTest + StateTest exit 0; EffectsTest 26/26 (re-run 2026-12-31, incl. `points 2`, `points 7`, clipped) |
| Login → char select → Jangan world | PASS | screenshots: login scene, skinned model+weapon, terrain/NPC/fire/minimap/text match dx9 |
| Movement (click-to-move) | PASS | gate→Grassland, coords X6420→6418 |
| ESC system menu + Options dialog | PASS | Video tab renders; dropdowns operate |
| PrintScreen screenshot key | PASS | new `ScreenShot\SRO[2026-12-29 23-19-50]_00.jpg` (181 KB) written by dx11 build |
| Guild window (`g`) | PASS (cold) | mini guild panel opens; spawn fade frame is normal |
| Fullscreen on (Options→Apply) | PASS | edge-to-edge stable at +10 s/+20 s, no crash |
| Fullscreen revert via UI | NOT VERIFIED (harness limit) | synthetic wheel/drag/arrow input never scrolled the custom list (`GAME_WINDOW_MODE` is game-list row 6 of 24, 6 visible); code path `CIFOption_Game.cpp:270` → `ReapplyDisplayOptions` is renderer-agnostic |
| Window resize (MoveWindow) | PASS | 1024×600 and back, responsive throughout |
| Water Reflection Off → Apply | PASS | option row flips to Off; world keeps rendering |
| Bloom Effect Off → Apply | PASS | row flips to Off; world renders |
| Shadow Detail→Nothing → Apply | FAIL (UI, shared) | keyboard selection shows Nothing, reverts to Detail after Apply; **dx9 control reproduces identically** (same handler code) — not a dx11 regression |
| Options Apply (any) — post-Apply frame | **FIXED** (`131e3af2`) | was: frame degraded to sky/water only and persisted (dx9 control healthy). Fixes: (1) `CRStateMgr::ResetCachedStates` now clears `m_pVertexShader` (dx11 `ResetStates` already nulled the manager's shader; the cache kept believing it bound, so `SetFVF` never reached the manager); (2) `CD3D11Backend::Present` drops `DXGI_STATUS_OCCLUDED` instead of returning it (chain reports occluded after fullscreen resize; stale buffer stayed on screen). Post-fix verified: Water/Bloom/Shadow Applies render healthy frames at +8 s/+98 s, Alt+Tab cycle clean. |
| 25-min soak (dx11, in world) | PASS | WS flat 986.3 MB, PM 992.6→992.5 MB, responsive at every 5-min shot |
| Paired dx9 vs dx11 (char select + spawn) | PASS (visual) | same scenes, same layout/text; dx9 standard WS 665 MB vs dx11 986 MB (D3D11 staging/pools) |

Phase A is green except two harness-limited items: fullscreen revert (custom
scroll list unreachable by synthetic input; code path is renderer-agnostic)
and Shadow→Nothing (reverts identically on dx9 — shared UI quirk, not a
regression). The post-Apply blank frame is fixed (`131e3af2`). A manual
30-second mouse test by a human would close the first item. MemPool untouched
throughout.

### Phase B results (2026-12-30)

- Viewport-clear divergence fixed (`3f5332cb`): `CD3D11StateMgr::Clear`
  scissor-restricts to the viewport like D3D9.
- Paired dx9/dx11 spawn captures: structurally identical (same camera, pose,
  layout, text); 27% pixels differ >16, dominated by idle-animation phase and
  time-of-day sky drift between runs — pixel-exact pairing across separate
  sessions isn't achievable. No renderer-attributable divergence found.
- `points 2` GS alignment: FIXED (`0c2a287d`, 2026-12-31). Earlier attempts
  (inset, shift, rounded-size) were reverted; the cause was the Intel driver
  dropping the first geometry-shader point draw when GS output carries
  `SV_ClipDistance0`. A separate `POINT_SPRITE` VS/GS pair now carries the clip
  value in `TEXCOORD4` and culls clipped points in the GS (`D3DRS_POINTSIZE > 1`).
  `D3D11EffectsTest` 26/26 (adds `points 2, clipped` / `points 7, clipped`);
  in-world night captures at Lake Forest show the star field in dx11 and dx9,
  `dx11_shader_errors.log` absent.
- GPU instancing (Phase E scoping): the state manager gained `DrawIndexedInstanced`
  + an `INSTANCEOFFSET` element, but terrain blocks each own a distinct vertex
  buffer (per-block heights), so instancing terrain needs a VB merge refactor
  first. Deferred; the instanced draw path is ready for merged meshes.
- Multithreaded scene prep (Phase E scoping): `PrepareVisibleBlocks` per-block
  work (`BuildTerrainLayer`, `PrepareObjects`, alpha) mixes file I/O, GPU uploads
  and cache acquires whose thread-safety is unproven; `CollectVisibleWorldBlocks`
  intertwines cache acquires/releases with frustum tests. Parallelizing safely
  needs a resource-loader audit first. Deferred with the constraint recorded;
  no speculative threads added.
- Direct-device audit: zero raw `m_pDevice->` calls outside the gfx layer;
  remaining `IDirect3D9*` only for caps/enumeration (`GfxApp.h`) and in tests.
- Vanishing-frame observation (2026-12-30, parity sweep): one dx11 mid-run
  capture (`sweep4_par11_run_mid.png`) showed the character, HUD and minimap
  missing with terrain/sky present. Follow-up 2026-12-31 classified this class
  as a GDI capture-path artifact, not a presented-frame fault (see Phase 1
  closeout below). Cloth-in-motion, water and shadow parity: verified by
  matched pair + manual check (2026-12-30, cloth swing, lake edge and cast
  shadows all pass); matched-time-of-day re-check still open.

### Phase 1 parity closeout (2026-12-31)

- **`points 2` point-sprite path**: fixed in `0c2a287d` (see Phase B above).
  Unit tests re-run 2026-12-31: `D3D11RendererTest`, `D3D11StateTest` exit 0;
  `D3D11EffectsTest` 26 cases, 0 failures (incl. `points 2, clipped`,
  `points 7, clipped`). In-world night run (Lake Forest, dx11 and dx9): stars
  visible in both, clients responsive, `dx11_shader_errors.log` absent.
- **dx11 world-only GDI captures**: classified as capture-path artifact; no
  renderer change:
  - Clean dx11 idle run: 22/246 desktop `CopyFromScreen` probes were partial
    (sky + fog, or sky + terrain; no objects/character/HUD; gold-HUD pixel
    count 0 vs 707 complete). All 20 in-game PrintScreen JPGs were complete
    (gold 239–240) and all 20 desktop probes during that phase were complete.
  - Dual-method dx11 run (102 probes): 8 `CopyFromScreen` partial, 4
    `PrintWindow(hwnd, hdc, 2)` partial, 8/102 methods disagreed, 2/102 both
    partial; adjacent probes complete.
  - Concurrent DXGI Desktop Duplication (15 s, overlapping 83 GDI probes):
    dx11 281 frames, 280 complete, 1 black first frame at t=46 ms; those 83
    GDI probes had 9 partial reads (7 CopyFromScreen, 2 PrintWindow, none
    both). Standalone dx11 DD: 325 frames / 324 complete / same first-frame
    black. dx9 control: DD 518 frames / 517 complete / first-frame black;
    0/79 GDI partial reads.
  - Reading: GDI screen reads on the dx11 swapchain can sample a partially
    rendered surface; the duplicated (composited/presented) frame and the
    in-game PrintScreen backbuffer stayed complete throughout. The exact
    runtime/driver race is not proven. The earlier one-off sighting is
    consistent with the same artifact class.
  - Watch protocol: use in-game PrintScreen or DXGI Desktop Duplication as
    authoritative captures on dx11; discard isolated GDI partial reads; only
    escalate if a user reports a visible partial frame or DD/PrintScreen
    records one (keep `dx11_shader_errors.log` and a DD frame).
- **Open parity items (harness-limited / user testing needed):**
  - *Fullscreen revert via Options → Game → Window Mode*: not verified in the
    harness. The Game list is a custom scroll control; synthetic wheel, drag
    and arrow input never reached row 6 of 24 (`GAME_WINDOW_MODE`). Shared path
    `CIFOption_Game::ApplySettings` → `ReapplyDisplayOptions(0)`
    (`CIFOption_Game.cpp:270`) is renderer-agnostic. Needs a human pass on dx11
    (dx9 as control): in world → Options → Game tab → scroll to Window Mode →
    toggle → Apply → confirm the window mode changes and the world keeps
    rendering; toggle back.
  - *Shadow Detail → Nothing → Apply*: selection shows Nothing, reverts to
    Detail after Apply; dx9 control reproduces identically (shared handler).
    A fix would change dx9 UI behaviour too; left unchanged pending approval.
  - *Water / cloth / shadow matched-time-of-day re-check*: 2026-12-30 manual
    check passed. Back-to-back spawn captures at Lake Forest (X:6672 Y:479,
    dx11 02:01:49 and dx9 02:03:16, ~1.5 min apart) show lake, character and
    glow at the same spot/camera in both builds. Cloth-in-motion and cast
    shadow decals at matched time of day still need a human side-by-side
    (bright day, moving cape, tree/player shadows).
  - *Inventory interactions*: parity sweep covered inventory rendering; item
    click/tooltip/drag interactions were not exercised by the harness. A quick
    human click-through in both builds is needed.
  - *Dungeon*: not re-captured in this Phase 1 pass (no scripted route).

### Phase 2 baseline (2026-12-31)

- **Instrumentation:** `125f0e70` added the dx11 QPC ring buffer + opt-in
  CSV log (`OPENVSRO_DX11_FRAME_LOG`). `fbf8afaa` aligned the `# start=` header
  with the first `Present()` (same clock as `t_ms`) and flushes every frame so
  force-kill loses no tail. Verified in-world on dx11 and dx9: last logged
  frame lands within ~50 ms of the kill marker.
- **Route:** launch `Silkroad.exe` → Start → log in (`1`/`1`) → wait for HUD
  gold → `/TimeOff` `/Day` `/Clear` → `/GoTown` (server `ReturnToTown`, Jangan)
  → 10 s wait → hold `VK_UP` 4 s → `/PosTo 169 94 1441.1 22.0 958.2` (Lake
  Forest) → 10 s wait → hold `VK_UP` 4 s → force-kill. Phase markers are local
  timestamps mapped to the CSV via `# start= + t_ms`. Route verified with
  screenshots (dx11 Jangan X:6434 Y:1097 → X:6476 Y:1076, Lake Forest X:6672
  Y:479 → X:6683 Y:487; dx9 Jangan X:6456 Y:1069, Lake Forest X:6710 Y:451).
- **dx11 baseline (two runs, same script, no screenshots during capture):**

| Phase | Run A (03:34) n / avg / p95 / >50 ms | Run B (03:39) n / avg / p95 / >50 ms |
|---|---|---|
| Overall log | 1529 / 50.09 / 63.56 / 386 | 2216 / 33.40 / 60.11 / 396 |
| Login/startup (first Present → HUD) | 625 / 46.86 / 60.01 / 56 | 627 / 43.61 / 49.95 / 31 |
| Town entry (`/GoTown` send → ready) | 198 / 56.77 / 95.10 / 77 | 210 / 53.56 / 66.43 / 127 |
| Town run (4 s `VK_UP`) | 76 / 52.88 / 59.82 / 58 | 73 / 55.41 / 67.53 / 54 |
| Field entry (`/PosTo` send → ready) | 246 / 48.69 / 58.65 / 55 | 923 / 12.99 / 50.98 / 56 |
| Field run (4 s `VK_UP`) | 71 / 56.53 / 68.26 / 57 | 83 / 48.63 / 53.82 / 24 |

  - Steady world runs around 20–21 fps (48–57 ms avg). Login has the largest
    stalls: 6.69 s / 6.26 s startup freeze and 1.83 s / 1.40 s + 1.80 s /
    0.56 s char/world-load hitches. Town entry peaks at 273 / 190 ms; field
    entry peaks at 173 / 161 ms.
  - Run B shows ~4 s of ~5 ms frames on the field loading screen (~200 fps),
    which pulls its `field_entry` avg to 12.99 ms and overall avg to 33.40 ms;
    Run A's field loading stayed at ~47 ms. Compare p95, `>50` counts, and
    steady-world phases for before/after; overall avg is sensitive to loading
    screen duration.
- **dx9 sanity:** same script route on the dx9 build completed without crash
  or error, markers matched the same cadence, and screenshots confirmed Jangan
  and Lake Forest movement. No dx9 timing log (dx11-only instrumentation).
  Client directory restored to the user backup hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.

### Phase 2 progress (2026-12-31)

- **Temporary profiling (removed before commit):** dx11-only QPC timers
  around `PrepareRegionArea`, `ApplySpawnPosition`, `LoadRegionWithNeighbours`,
  `UpdateLoadedRegions`, `PrepareVisibleBlocks`/`CollectVisibleWorldBlocks`,
  and the `ProcessFrame`/`RenderProcess` phases, on the same route.
  - Loading work does not show as one stall in the CSV. `PrepareRegionArea`
    calls `RequestFrameUpdate` per block, so the loading screen renders from
    inside that loop; the log shows ~50-80 ms loading-screen frames plus a
    residual post-load frame, not the full ~2 s.
  - Town entry (`ApplySpawnPosition` 1.90 s): `LoadRegionWithNeighbours`
    80 ms (`regions` 79 ms); `PrepareRegionArea` 1.82 s (697 blocks):
    `PrepareObjects` 1128 ms, `BuildTerrainLayer(0)` 265 ms, block acquire
    171 ms, `PrepareNearObjects` 129 ms, `LoadTerrainTexture` 59 ms,
    `PrepareRegionObjects` 19 ms, `BuildAlphaTexture` 13 ms.
  - Field entry: `ApplySpawnPosition` 296 ms (`PrepareRegionArea` 282 ms;
    `BuildTerrainLayer` 208 ms, near objects 35 ms, acquire 15 ms).
  - `PrepareRegionArea` also runs during login/title/char-select (8 calls of
    0.2-1.14 s plus a 5.68 s first-world call: terrain textures 3.52 s,
    objects 0.85 s, layers 0.36 s).
  - Steady world (~50-60 ms/frame) is render-bound: `RenderProcess` 60 ms =
    3D 44-50 ms + 2D 12-18 ms, `Present` <1 ms; `Update` 3-28 ms.
  - On the first post-teleport world frame `PrepareVisibleBlocks` was
    ~34 ms, almost all `BuildTerrainLayer` (92 layers; one block 8.3 ms);
    `CollectVisibleWorldBlocks` cells ~10-15 ms, blocks ~3 ms.
- **Optimization `11dc5309` (dx11 only):** `PrepareVisibleBlocks` builds
  terrain layers under a 4 ms per-frame budget (nearest blocks first). Stale
  finer layers are released under the same budget once the target layer
  exists, and the terrain lighting/modulation passes draw the block with any
  existing layer until then (`ResolveTerrainDrawLayer`). The dx9 path is
  unchanged (`#ifdef OPENVSRO_CLIENT_RENDERER_DX11`).
- **Paired A/B (same route, no screenshots during capture):** machine noise
  is large between runs (base run 1 was ~20-25% slower in every phase,
  including steady-world runs), so steady p95/avg are not separable from
  variance in two pairs. The largest entry-frame hitches fell in both pairs:

| Run | Town entry max / p95 / >50 | Field entry max / p95 / >50 | Town run avg / p95 / >50 | Field run avg / p95 / >50 |
|---|---|---|---|---|
| base 1 | 223.2 / 78.25 / 154 | 204.2 / 73.01 / 173 | 63.91 / 81.13 / 63 | 62.08 / 77.10 / 64 |
| opt 1 | 178.7 / 62.10 / 106 | 172.6 / 65.14 / 154 | 52.30 / 57.30 / 55 | 47.39 / 52.20 / 18 |
| base 2 | 185.1 / 64.02 / 100 | 174.4 / 57.87 / 62 | 48.06 / 53.93 / 17 | 53.11 / 66.60 / 40 |
| opt 2 | 164.5 / 62.69 / 88 | 164.9 / 60.42 / 83 | 53.27 / 61.38 / 59 | 48.98 / 56.31 / 25 |

  Town entry max fell 223 -> 179 ms and 185 -> 164 ms; field entry max fell
  204 -> 173 ms and 174 -> 165 ms. This matches removing ~30 ms of layer
  builds from the first post-load frame (the post-load frame in the profiling
  run was 229 ms with `PrepareVisibleBlocks` 34 ms), though the A/B runs
  carried no per-frame hooks.
- **In-world check:** dx11 route screenshots show intact terrain in Jangan
  (X:6434 Y:1098 -> X:6397 Y:1128) and Lake Forest (X:6672 Y:479 ->
  X:6715 Y:458); dx9 sanity route completed, gold 707, Jangan X:6433 Y:1146,
  Lake Forest X:6626 Y:484; client restored to backup hash `DF286212...`.
- **Profiling round 2 (textures and DDS; temporary, removed before commit):**
  dx11-only QPC timers in `DDJTexture.cpp` (`CreateTextureFromDDJStream`)
  and `CD3D11Texture::CreateFromDDS` (decode/create2d/srv/update/half/bits/
  keep), logging calls that reached 0.5 ms on the same route.
  - Per phase main-thread `TEX` (tid 3456) and worker `TEXW` (tid 12792):
    pre-login 1747 calls / 4144.2 ms (read 1975.3, create 2149.7; 1573
    distinct paths); town entry 750 / 1201.6 ms (read 593.8, create 601.6)
    plus 15 worker calls / 59.6 ms; field entry 5 / 74.9 ms plus 2 worker
    calls / 11.0 ms. Worker path total over the route: 34 calls / 130.5 ms.
    All 765 town-entry load paths are distinct, so the repeated 128x128 and
    256x256 loads are different lightmaps/materials, not duplicate cache
    misses.
  - Town-entry DDS breakdown (416 calls, 398 ms): decode 57.0, create2d
    54.2, srv 4.0, alloc 12.6, update 126.0, half 66.5, bits 5.9, keep 27.8;
    residual 44.1 ms is 41.6 ms in one 1024x768 loading screen (generic
    per-texel `Channel()` conversion). `gen=1` (full chain): 372 calls /
    325.9 ms, of which 272 are 128x128 A8R8G8B8 -> DXGI 87 = 167.7 ms
    (decode 20.5, create2d 32.0, update 71.0, half 30.2, keep 6.3);
    `gen=0`: 44 calls / 72.1 ms. Pre-login DDS: 706 calls / 1596.8 ms
    (gen=1 441 / 1214.1; gen=0 265 / 382.8; decode 300.1, update 507.8,
    half 276.5, keep 123.5).
  - The five 1024x768 16-bit loading screens (`loading_charactercustom_europe`,
    `loading_charactercustom`, `loading_europe_1`, `loading_zangan`,
    `loading_china_1`) cost 71-81 ms each = read 29-37 + create 41-50 ms;
    the untimed per-texel `Channel()` loop accounts for 38-47 ms of each
    create.
  - `SDDJRecord::nSize` is never populated, so `GetImageSize()` reads stale
    scratch bytes (logged as 4294967288 for many records) and the size
    bounds in `CreateFromDDS` do not catch truncated data in practice.
    Observed then; fixed in `9ba0709c` (below).
- **Optimization `c057a39b` (dx11 only):** `CD3D11Texture::CreateFromDDS`
  creates full-chain 32-bit 2D textures with `D3D11_BIND_RENDER_TARGET` +
  `D3D11_RESOURCE_MISC_GENERATE_MIPS`, uploads only level 0, and calls
  `GenerateMips` instead of halving and uploading every level on the CPU.
  The worker-thread loader passes `allowGpuMips=false` and keeps the CPU
  chain (it shares the immediate context with the render thread). dx9
  callers and the dx9 build path are untouched.
- **Texture timing after (profiled opt build, same route):** town-entry
  main-thread create 601.6 -> 290.9 ms; 118 fewer calls cleared the 0.5 ms
  log threshold (each now < 0.5 ms), so the saving is at least ~252 ms.
  Same-count groups: 256x256 create 110.8 -> 52.3 ms (n=100), 512x512
  32.2 -> 18.9 ms (n=40); 128x128 create 294.9 -> 95.6 ms (n 438 -> 325;
  at least ~143 ms saved after allowing < 0.5 ms for the 113 dropped
  calls). Pre-login logged create 2149.7 -> 1231.5 ms (n 1747 -> 1093;
  lower bound ~591 ms if the dropped 654 calls are the same set). The
  field-entry 1024x768 loading screen stayed flat (create 43.3 -> 48.9 ms,
  no mip chain; run noise).
- **Paired route A/B (final build, frame CSV):** machine noise still
  dominates. Adjacent pair (base 12:01 / opt 12:03): overall p95 62.16 ->
  59.90 ms, >50 ms 340 -> 416; town entry max 172.8 -> 187.6 ms, p95
  66.05 -> 62.68; field entry p95 63.07 -> 63.74. Earlier opt runs
  (11:55 / 11:57): overall p95 62.05 / 56.47 ms, >50 ms 353 / 350.
  Frame CSV cannot isolate a ~0.25 s loading-loop saving on this machine;
  the texture timing above is the evidence.
- **In-world check (final build):** dx11 visual route at 12:06 shows intact
  terrain/textures in Jangan (X:6435 Y:1096) and Lake Forest (X:6672 Y:479
  -> X:6716 Y:472), gold 707, no `dx11_shader_errors.log`. Unit tests:
  `D3D11StateTest` (2x2 mip average, DXT chain), `D3D11RendererTest`,
  `D3D11EffectsTest` 26/26 passed. dx9 route at 11:59 completed all markers
  and restored hash `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Optimization `85cb0240` (dx11 only):** `CD3D11Texture::CreateFromDDS`
  expands 16-bit masked RGB texels through per-channel lookup tables using
  `Channel()`'s exact rounding, instead of a per-texel `Channel()` call loop
  for every channel. Masks wider than 8 bits and non-16-bit widths keep the
  old loop. `D3D11StateTest` gained an exact R5G6B5 case: 5-bit 3 expands to
  25 and 6-bit 15 to 61 (Channel() rounding, not bit replication's 24/60).
- **Texture timing after (temporary profiler removed before commit):** the
  five 1024x768 loading screens expand in 5.44-7.74 ms each, down from
  40.5-50.3 ms in the baseline profiling run; summed create over the five
  screens 227.2 -> 34.7 ms (~192 ms per route). `loading_zangan` example:
  create 43.74 -> 5.44 ms, total 80.61 -> 43.44 ms (read 36.85 -> 38.00 ms,
  so the shared `GFXFileManager.dll` read is now most of the load).
- **In-world check (final build):** dx11 visual route at 12:20 shows intact
  terrain/textures in Lake Forest spawn (X:6689 Y:625), Jangan (X:6430
  Y:1096) and Lake Forest move (X:6682 Y:488), gold 707, no
  `dx11_shader_errors.log`. Unit tests: `D3D11StateTest` (including the new
  R5G6B5 case), `D3D11RendererTest`, `D3D11EffectsTest` 26/26 passed. dx9
  route at 12:22 completed all markers; restored hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Profiling round 3 (DDS phases; temporary, removed before commit):**
  dx11-only QPC timers in `CD3D11Texture::CreateFromDDS` (parse/decode/
  create2d/srv/alloc/conv/upd/bits/gen), logging calls that reached 0.5 ms
  on the same route. On the current code (GPU mips + 16-bit tables) logged
  calls were 586 / 979.2 ms; `decode` (CPU DXT block expansion) was the
  largest controllable phase at 300.0 ms (253.6 ms before login, 34.9 ms
  town entry). `upd` (driver `UpdateSubresource`) was 416.4 ms but includes
  outlier stalls (an 8x8 upload logged 24 ms, first 1024x768 40 ms); the
  remaining `bits` copy was 79.9 ms and `conv` 40.5 ms.
- **Optimization `50eefc58` (dx11 only):** `DecodeBlocks` now handles full
  4x4 blocks with direct row writes, pre-packed A8R8G8B8 colours (DXT1
  colour 3's transparent black baked into the entry), per-row DXT3 alpha
  nibbles and DXT5 3-bit row indices. Partial edge blocks keep the old
  bounds-checked path; decoded pixels are bit-identical to the previous
  implementation (checked against 8000 random blocks/odd sizes in a
  temporary harness). 512x512 microbench: DXT1 2.49x, DXT3 1.66x, DXT4
  1.60x, DXT5 1.83x.
- **Texture timing after (profiled opt build):** logged `decode` fell
  300.0 -> 170.8 ms over the route (586 -> 517 calls cleared the 0.5 ms log
  threshold, so the saving is at least the logged drop): pre-login 253.6 ->
  150.8 ms (304 -> 271 logged), town entry 34.9 -> 17.9 ms (82 -> 58
  logged). 512x512 decode 180.9 -> 107.9 ms over 136 -> 137 calls (average
  1.33 -> 0.79 ms); 256x256 47.6 -> 19.7 ms with 137 -> 81 calls logged.
- **Unit tests:** `D3D11StateTest` gained exact locked-pixel cases for DXT1
  three-colour index 3 (`0x00000000`), DXT3 alpha nibbles with the 2/3
  palette and DXT5's 255 -> 0 alpha ramp; `D3D11StateTest`,
  `D3D11RendererTest` and `D3D11EffectsTest` 26/26 passed.
- **In-world check (final build):** dx11 visual route at 12:40 shows intact
  textures in Lake Forest spawn (X:6630 Y:435), Jangan (X:6434 Y:1097) and
  Lake Forest move (X:6640 Y:443), gold 707, no `dx11_shader_errors.log`.
  dx9 route at 12:42 completed all markers; restored hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Optimization `49fb8a38` (dx11 only):** `CD3D11Texture::CreateFromDDS`
  no longer allocates (`calloc`) or copies the top level into `m_bits` for
  plain 2D textures. `m_lockOnDemand` marks the texture; the first `Lock`
  copies the top level into a staging texture and reads it back into
  `m_bits` (`EnsureBits`). Empty textures (`Create`) keep their zeroed
  buffer, and cube maps, volumes and render targets still cannot be locked.
- **Texture timing after (round-3 profiler re-used, removed before commit):**
  same route with lazy readback: logged DDS calls 517 / 824.6 ms -> 407 /
  655.9 ms. Directly timed eager phases `alloc` (calloc) 48.3 ms and `bits`
  (memcpy) 69.8 ms were eliminated; first-Lock readbacks logged two 512x512
  calls at 2.11 and 3.09 ms (5.20 ms total). Net phase saving across the
  route is at least ~113 ms; remaining logged phases: `upd` 390.3, `decode`
  167.6, `create2d` 54.7, `conv` 35.5, `srv` 4.4, `gen` 3.2 ms. The 110
  fewer logged calls are calls now under the 0.5 ms threshold. `upd` still
  includes noisy outliers; no steady-frame claim.
- **Unit tests:** `D3D11StateTest` now locks a raw DXT1 texture, checks the
  read-back blocks match the file, edits every block to green, unlocks and
  checks the rendered pixel; the 16-bit RGB case also verifies that Unlock
  uploads an edit. Cube map and volume `Lock` calls return `E_UNEXPECTED`.
  `D3D11StateTest`, `D3D11RendererTest` and `D3D11EffectsTest` 26/26 passed.
- **In-world check (final build, hash `E360D71A...`):** dx11 visual route at
  13:20 shows intact water/terrain/textures and fonts in Lake Forest spawn
  (X:6630 Y:502, gold 707), Jangan (X:6433 Y:1096; after move X:6387
  Y:1083) and Lake Forest (X:6672 Y:479; after move X:6642 Y:517), no
  `dx11_shader_errors.log`. The `town_move` capture frame was a partial
  sky/terrain GDI capture artifact; `town_move_pos` and `field_*` frames
  are intact. dx9 route at 13:23 completed all markers; restored hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Buffer profiling (round 9, temporary dx11-only timers in
  `CD3D11Buffer`/`CD3D11Texture`, removed before commit):** in the town
  entry (`61A8`) `PrepareRegionArea` created 1706 static buffers: `calloc`
  6.03 ms, `CreateBuffer` 103.94 ms (~58 us each), `Unlock`
  `UpdateSubresource` 25.68 ms over 3536 unlocks. The `5EA9` field
  re-entry created 697 buffers: `CreateBuffer` 46.37 ms, `Unlock` 15.32 ms.
  Cumulative after the route: 20125 buffers created, only 2920 ever bound
  through `Resource()`, 14894 destroyed, of which 13288 (89%) had never
  been bound. Textures showed the same waste (10718 `Create` textures, only
  951 ever passed to `View()`) and a redundant initial zero upload in
  `CD3D11Texture::Create` (30-41 ms per region, 470.9 ms over 14 regions).
- **Optimization `2ea49bec` (dx11 only):** `CD3D11Buffer` no longer creates
  static buffers in `Create`; it keeps the zeroed system-memory copy and
  creates the D3D11 buffer on the first `Resource()` (first bind) with
  `D3D11_SUBRESOURCE_DATA` pointing at that copy. `Unlock` only calls
  `UpdateSubresource` once the buffer exists, so writes before first bind
  are picked up by the initial data and later edits still reach an
  already-bound buffer. Dynamic buffers keep mapping/unmapping directly.
- **Buffer timing after (`hitch10` profiling build):** town `61A8` AREA
  `CreateBuffer` fell 103.94 -> 0.06 ms (1706 static buffers, 0 dynamic);
  `5EA9` re-entry 46.37 -> 0.03 ms. Cumulative: 20106 created, 2920 bound,
  2914 realized, 14850 destroyed, 13285 destroyed unbound. The realization
  cost now lands in the first draw of a buffer (0 ms inside the AREA log):
  the 17192 never-realized buffers allocate no GPU resource, and 13285
  destroyed buffers had never been bound.
- **Frame A/B (`hitch9e` vs `hitch10`, same baseline route):** overall p95
  60.7 -> 59.7 ms, frames >100 ms 11 -> 9, >50 ms 322 -> 379, frame sum
  74495 -> 75282 ms (+1.1%). Login p95 51.1 -> 50.2 (>50: 41 -> 37),
  town_entry 67.3 -> 60.2 (107 -> 93), field_entry 53.8 -> 63.5 (29 -> 99),
  field_run 65.9 -> 62.0 (49 -> 30). Mixed: the loading screen sheds the
  CreateBuffer burst, while first-seen blocks pay it during draw (frames
  hover near 50 ms in this scene). No steady-frame claim.
- **Unit tests:** `D3D11StateTest` gained `CheckStaticUpdates`: two writes
  before first bind render red, an edit while the buffer stays bound
  renders green, and the dynamic ring test is unchanged.
  `D3D11StateTest`, `D3D11RendererTest` and `D3D11EffectsTest` all passed.
- **In-world check (final build, hash `D7B1BA8F...`):** dx11 visual route
  at 14:26-14:28 shows intact terrain, water, trees, characters, effects and
  UI in Lake Forest spawn, Jangan and Lake Forest (field_pos X:6672 Y:479;
  field_move X:6681 Y:507), gold 707, no `dx11_shader_errors.log`; the
  `town_move` capture frame was the known partial GDI capture artifact and
  `town_move_pos` is intact. dx9 route at 14:28-14:30 completed all markers,
  gold 707; restored hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Optimization `4d0eab2a` (dx11 only):** `CD3D11Texture::Create` no
  longer uploads its zeroed top level at creation; it sets `m_pendingZero`
  and uploads the zero copy lazily in `Resource()` / `View()` if the texture
  is used before an `Unlock`. `Unlock` uploads the filled texels and clears
  the flag, so the normal `Lock`/fill/`Unlock` path uploads once instead of
  twice.
- **Texture timing after (`zero11` profiling build, round-11 temp timers,
  removed before commit):** with the lazy buffers already in place, the town
  `61A8` AREA logged `zero=0.00(0)` and every one of the 14 regions logged
  `zero=0.00(0)`; the deferred-flush log was never created, so zero initial
  uploads ran over the whole route. Texture create counts were unchanged
  (`61A8` 773 textures; `5EA9` login 739; re-entry 697), all filled through
  Lock/Unlock before first View. Before this change the same profile route
  (`hitch10`) logged 30-41 ms of zero uploads per region, 470.9 ms over all
  14 regions; that phase is now 0 ms. `CreateTexture2D` (32-64 ms/region)
  and `Unlock` uploads (26-42 ms/region) are unchanged; cross-run AREA
  totals still vary widely (route variance), so only the direct phase
  counters are compared.
- **Frame A/B (`hitch10` vs `zero11`):** route wall time differed
  (world_loaded 62.6 vs 66.5 s), so the frame CSV is not a clean A/B:
  overall p95 59.7 -> 61.5 ms, >50 ms 379 -> 416, >100 ms 9 -> 16, frame sum
  75282 -> 78989 ms; town_entry p95 60.2 -> 69.5, field_entry 63.5 -> 60.1,
  field_run 62.0 -> 59.3. No steady-frame claim; the direct zero-upload
  phase is the evidence for this change.
- **Unit tests:** `D3D11StateTest` gained `CheckEmptyTexture`: an empty
  texture sampled through `View()` renders black (zero copy flushed on
  first view), an edit while bound renders green, and a second empty
  texture locked/filled/unlocked before any view renders blue.
  `D3D11StateTest`, `D3D11RendererTest` and `D3D11EffectsTest` all passed.
- **In-world check (final build, hash `0D1904DF...`):** dx11 visual route
  at 14:47-14:49 shows intact terrain, water, trees, characters, effects and
  UI in Lake Forest spawn (X:6628 Y:459, gold 707), Jangan (X:6430 Y:1096;
  after move X:6440 Y:1062) and Lake Forest (X:6672 Y:479; after move
  X:6628 Y:500), no `dx11_shader_errors.log`. A first visual run stalled on
  character select because the route probe mistook the select screen for
  the world; it was rerun as `zerovis2` and entered the world with all
  frames intact. dx9 route at 14:50-14:52 completed all markers, gold 707;
  restored hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Optimization `59571a38` (dx11 only):** `CD3D11Texture::Create` now
  creates the D3D11 texture and SRV on first use (`Resource()` / `View()`),
  uploading the system-memory copy once at that point (`Realize()`). Until
  then `Lock` / `Unlock` only edit the copy and `Unlock` skips the GPU
  upload. `GetLevelCount()` computes the level count from `m_levels` and the
  dimensions while unrealized, and `SetLOD()` realizes first. This replaces
  the deferred-zero `m_pendingZero` / `FlushPendingZero` fields. Render
  targets, DDS textures, cube maps and volumes are unchanged.
- **Texture timing after (round-12 temporary timers in `CD3D11Texture` and
  `SWorld::PrepareRegionArea`, removed before commit):** same route, 14 AREA
  calls, 10,061 textures created. Before (`hitch10.log.area`): 10,061 unlocks;
  `ctex` 550.18 ms (30.69-57.68/region), `zero` 470.92 ms (29.95-41.38),
  `unlk` 374.49 ms (20.81-40.48), `view` 53.88 ms, `calloc` 35.12 ms.
  After (`hitch12.log.area`, profile build `2576FF92...`): every region logs
  `real=0.00(0)` and `unlk=0.00(0)`, so the 10,061 region textures create no
  D3D11 texture, SRV or upload during `PrepareRegionArea`; across the whole
  route only 812 of 10,772 created textures were realized (`cumReal=812`,
  100.55 ms total create+upload, `cumUnlkMs=2.40`). The system-memory
  `calloc` copies are still allocated. AREA total sums differ across runs
  (4669.29 before; 3504.96 and 2299.61 after), so only the direct phase
  counters are compared; route time to `world_loaded` was 66.5 s (`zero11`)
  vs 60.5 s and 59.5 s (runs 12 and 12b).
- **Frame A/B (`zero11` vs `lazytex12` / `lazytex12b`):** overall p95
  61.5 -> 56.5 / 59.0 ms, >50 ms 416 -> 280 / 338, >100 ms 16 -> 11 / 10,
  frame sum 78989 -> 73521 / 72162 ms; login p95 60.8 -> 50.6 / 49.8,
  town_entry 69.5 -> 64.9 / 59.5, town_run 56.9 -> 56.1 / 58.1,
  field_entry 60.1 -> 55.9 / 60.3, field_run 59.3 -> 59.3 / 64.3.
  Route-dependent and noisy; no steady-frame claim.
- **Unit tests:** `CheckEmptyTexture` covers the empty texture through
  `View()`, an edit while bound, and an empty texture edited twice before
  its first view (uploads only the last copy). `D3D11StateTest`,
  `D3D11RendererTest` and `D3D11EffectsTest` 26/26 passed after removing the
  temporary timers.
- **In-world check (final build, hash `DD28120A...`):** dx11 visual route at
  15:08-15:10 (`lazytexvis2`) shows intact terrain, water, trees, characters,
  effects and UI in Lake Forest spawn (X:6629 Y:457, gold 707), Jangan
  (X:6434 Y:1099) and Lake Forest (X:6672 Y:479), no
  `dx11_shader_errors.log`. A first visual run (`lazytexvis`) stalled on
  character select (gold=15 probe flake) and was rerun. dx9 route at
  15:10-15:12 completed all markers, gold 707; restored hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Profiling round 13 (`PrepareObjects`; temporary dx11-only timers in
  `SIsBig.cpp`, `SBlockCache.cpp`, `SWorld.cpp`, `ResourceMgr.cpp`,
  `CCompoundObj.cpp`, `CResObject.cpp`, `CPrimMesh.cpp`, `CPrimMtrlSet.cpp`
  and `CPrimTexture.cpp`, removed before this docs commit):** per-AREA logs
  on the same route. Fine run `objprof13d` (`hitch13.log.area`, 14 AREA
  calls including the empty `5EA9` re-entry) spent 2907.83 ms in AREA total
  with `ensure` 1670.66 ms / 4920 objects and `load` 2052.05 ms / 7395
  resource loads. Nested timers overlap, but the largest single cost is
  synchronous DDJ/DDS texture loading in `CPrimTexture::OnQueryName`
  (`GetOption1B4()` was true; async queue count 0): `tex(sync)` 1385.91 ms
  / 2039 texture primitives, 48% of AREA total. Per-region: `61A8` 600.57
  ms / 745 textures, `545A` 243.46 / 216, `694E` 148.86 / 402, `6951`
  99.13 / 236, `555A` 92.49 / 87, `5EA9` 72.29 / 181, `565A` 67.13 / 109,
  `4F5A` 26.74 / 25, `535A` 25.80 / 25. Those loads are nested inside
  material-set loads (`prim load0` 1184.75 ms / 460 sets; `mtrl body`
  1176.89, `mtrl open` 6.52; `prim load4` 1396.60 / 2039) and inside skinned
  mesh build (`EnsureVertexBuffer` acquires kind 4; `pm build` 266.03 ms
  total, `61A8` 232.53 with `prim load4` 604.75 overlapping). Other
  measured costs: mesh loads `prim load1` 534.06 ms / 3299 meshes (`pm open`
  20.32, `pm hdr` 67.96, `pm data` 163.60, `pm build` 266.03; `res mesh`
  541.76); compound `.d` loads `d` 205.96 ms / 183 (`545A` 162.83 / 16,
  `555A` 24.04 / 62, `61A8` 8.10 / 10, `565A` 8.71 / 85) dominated by
  `LoadCompoundArchive` including nested resource loads; runtime dispatch
  `rDispatch` 223.26 ms / 7212 (`add buf` 176.37, `add fx` 43.72, `add
  geom` 17.39, `add anim` 4.01; heaviest `694E` 54.87 with `buf` 44.01,
  `61A8` 46.07, `4F5A` 34.76 with `fx` 21.09 / `buf` 11.99); primitive
  cache lookup is negligible (`cache hit` 4.15 ms / 6517, `miss` 1.22 ms /
  695). Earlier runs `objprof13a` / `13b` showed ~2x run-to-run archive-read
  variance in `LoadResObject::ReadFromArchive`, so only within-run phase
  splits are compared. Temporary instrumentation was reverted and the clean
  dx11 build rebuilt before this docs commit.
- **Profiling round 14 (`texSync` split and DDS upload; temporary dx11-only
  timers in `CTextureRuntime.cpp`, `DDJTexture.cpp`,
  `CD3D11Texture.cpp`, `SWorld.cpp` and a temporary header, removed before
  the code commit):** per-AREA logs on the same route (`texsplit14b` before,
  `texsplit15` after; 14 AREA calls each including the empty `5EA9`
  re-entry). Sync load counts differed slightly between runs (2073 vs 2097;
  `6951` 223 vs 247), so splits are compared within a run. Before
  (`texsplit14b`, profile build `F4398689...`): `sync` 1770.79 ms / 2073
  loads, split into `open` 13.66, JMX header 54.86, DDJ record reads 708.81,
  `D3DXGetImageInfoFromFileInMemory` 15.69, `CreateFromDDS` 974.42 and
  `close` 2.19 ms. Inside `CreateFromDDS`: parse 0.38, decode 194.11 (DXT
  decode 143.27 / 895 calls; conversion and stretch 0), `CreateTexture2D` +
  SRV 200.72, `UpdateSubresource` 538.22 ms / 11,322 levels / 307.90 MB,
  `GenerateMips` 8.81 ms / 910 calls. Archive record reads and dx11
  `CreateFromDDS` were thus roughly 40% / 55% / 5%; archive reads go
  through shared `IFileManager` / `GFXFileManager.dll` and were not changed.
  Heaviest regions before: `61A8` sync 720.22 (read 442.01, dds 230.89; upd
  105.60 / 2779 levels), `5EA9` 244.11 (153.44 / 76.95), `545A` 234.30
  (33.27 / 194.45; decode 71.99), `694E` 150.96 (24.16 / 119.32; upd 85.27
  / 3383 levels), `6951` 156.49 (15.34 / 136.21; upd 110.52 / 1826 levels).
- **Optimization `463bb536` (dx11 only):** `CD3D11Texture::CreateFromDDS`
  now builds a `D3D11_SUBRESOURCE_DATA` array for non-cube, non-volume,
  unconverted 2D DDS files whose supplied levels need no CPU mip
  generation, and passes it to `CreateTexture2D` at creation instead of
  issuing one `UpdateSubresource` per level. Converted formats, cubes,
  volumes and generated-mip paths keep the per-level upload loop. Truncated
  data now fails before a texture is created.
- **Texture timing after (`texsplit15`, profile build `B7F92543...`):**
  2097 sync loads: `sync` 1408.12 ms, split into `open` 12.20, header
  51.06, DDJ record reads 676.47, image info 13.96, `CreateFromDDS` 651.62
  and `close` 1.85 ms. Inside `CreateFromDDS`: parse 0.32, decode 196.35
  (DXT 139.61), create 232.01, `UpdateSubresource` 177.13 ms / 910 levels /
  254.80 MB, `GenerateMips` 14.35 ms. Direct initialization moved 10,412
  per-level upload calls (53.10 MB) into `CreateTexture2D`: create +31.29 ms
  while `UpdateSubresource` fell 361.09 ms. `CreateFromDDS` fell 322.80 ms
  and `sync` 362.67 ms (record reads also fell 32.34 ms, which is
  archive-run variance, not the change). Regions after: `61A8` sync 676.02
  (read 460.57, dds 168.91; upd 38.22 / 490 levels), `5EA9` 167.50 (107.11
  / 50.02), `545A` 215.74 (32.20 / 177.52), `694E` 71.99 (22.42 / 43.47),
  `6951` 55.19 (14.53 / 36.54). `texSync` is now roughly half archive reads
  (676.47) and half dx11 `CreateFromDDS` (651.62: decode 196.35, create
  232.01, remaining GPU-mip uploads 177.13, `GenerateMips` 14.35). Frame
  CSVs of the instrumented builds (`texsplit14b` vs `texsplit15`): overall
  p95 59.4 -> 57.3 ms, >50 ms 402 -> 281, >100 ms 12 -> 12, frame sum
  71210 -> 71802 ms; login p95 49.0 -> 48.4, town_entry 68.7 -> 65.1,
  town_run 61.2 -> 56.9, field_entry 61.4 -> 61.5, field_run 54.6 -> 52.0.
  Mixed and route-duration-sensitive; no steady-frame claim. The clean dx11
  validation route `dirup14` was noisier (p95 62.5 ms, >50 ms 381, frame
  sum 77457 ms).
- **Unit tests:** `D3D11StateTest` gained a supplied-mip test: a 4x4
  A8R8G8B8 DDS with two file levels and no mip generation loads both levels
  through initial data (level 0 renders `0x202020`; level 1 selected with
  LOD bias renders `0xa0a0a0`), and a truncated copy missing level 1 returns
  `NULL`. `D3D11StateTest`, `D3D11RendererTest` and `D3D11EffectsTest` 26/26
  passed after removing the temporary timers.
- **In-world check (final build, clean dx11 hash `519F72A8...`):** dx11
  visual route `dirup14vis` at 16:21-16:24 shows intact terrain, water,
  trees, characters, effects and UI in Lake Forest spawn (X:6654 Y:435),
  Jangan (X:6431 Y:1097; after move X:6383 Y:1098) and Lake Forest (X:6672
  Y:479; after move X:6700 Y:518), all shots gold 707, no
  `dx11_shader_errors.log`. Clean dx9 build hash `74D80B5B...` completed the
  route markers at 16:20-16:21; restored installed client hash
  `DF2862122551F79556A6F0404EABFEFF9A8FD27ABCA34EE93ED80B008B735C3F`.
- **Profiling round 15 (`BuildRenderBuffers` object render-buffer build
  and static buffer allocation; temporary dx11-only `Dx11BufProf.h` and
  timers in `CResObject.cpp`, `MeshDataBlock.cpp`, `MtlMeshDataBatch.cpp`,
  `CIBStatic.h`, `CD3D11Buffer.cpp`, `SWorld.cpp`, removed before the code
  commit):** per-AREA route logs (14 AREA calls each, including the empty
  `5EA9` re-entry). Run `bufprof15` (`957AC926...`): `brb` 229.95 ms
  (`fill` 22.62, `fdl` 100.08 incl. `conv` 88.86, `rib` 8.63, `mb+lmb`
  207.91); `buf` 74.02 ms / 20,091 static buffers (`calloc` 61.21 ms,
  ~158.8 MB). Run `bufprof15b` (`C15E8B19...`): `brb` 235.21 ms, split
  `mbLoop` 193.70, `lmbLoop` 19.29, `fill` 21.58 (nested), `rib` 8.13;
  `addMesh` 171.11 ms / 3431 meshes = `pre` 59.21 + `fdl` 110.10
  (`fdlConvert` 73.73, `fdlLod` 10.08, weighted `remap` 23.38 / 98 calls;
  simple/alternative remap 0) + `push` 1.23. Inside `convert` 73.38 ms:
  `skLoop` 10.03 (22,795 skinned verts), `meshLoop` 49.78 (1,115,049
  verts), `lmLoop` 5.83 (99,489 verts), `idx` 7.24 (736,000 tris);
  `BuildSkinnedVertex` 20.35 ms / 38,257 calls (`findSock` 11.14,
  `findBone` 3.21, palette 0.93). `buf` 67.93 ms / 20,196 static buffers:
  `calloc` 58.11 ms (~160 MB), small new/context/lock costs. Nested timers
  overlap and the static-buffer counters cover every `CD3D11Buffer`
  created in the AREA window, dominated by terrain block buffers, not just
  object render buffers.
- **Fine split `bufprof15c` (`149A187E...`):** `brb` 201.61 ms
  (`mbLoop` 164.64, `lmbLoop` 18.59, `fill` 17.70, `rib` 7.21, `fdl`
  91.94); `addMesh` 147.22 ms, `pre` 53.72 ms split into `blockNew` 23.52
  / 3229 calls, `faceNew` 28.85 / 3350, `find` 0.19, `blockPush` 0.56,
  `canAdd` ~0 (35 calls, 0 overflow-path name scans). The two pool `New`
  calls were 97% of `pre`. Code read (`AllocPool.cpp`): `CAllocPool::Grow`
  allocates and free-links a full 1000-item block, `PushFree` frees all
  blocks when the last item is returned, so every short-lived material
  batch re-grows and frees full blocks for both `g_poolMeshDataBlock` and
  `g_poolFaceDataBlock`.
- **Optimization `cb3b5378` (dx11 only):** `MtlMeshDataBatch`,
  `MeshDataBlock` and `FaceDataBlock` are allocated with plain `new` and
  released with `delete` on dx11 (`CResObject::BuildMeshBatches` /
  `BuildLightmapBatches` / `BuildRenderBuffers` and
  `MtlMeshDataBatch::~MtlMeshDataBatch` / `AddMesh`); dx9 keeps the
  original pools.
- **Buffer build timing after (`bufprof15d`, profile build `E69EEE21...`,
  still instrumented):** `pre` 53.72 -> 6.92 ms (`blockNew` 2.89 / 3263,
  `faceNew` 2.50 / 3384, `find` 0.21, `blockPush` 0.64), `addMesh` 147.22
  -> 120.07 ms (-27.15), `brb` 201.61 -> 164.13 ms (-37.48). Other
  nested phases rose in the same after-run (`cvt` 63.72 -> 77.95,
  `fdlCvt` 64.08 -> 79.41, `fill` 17.70 -> 20.03, `rib` 7.21 -> 8.35,
  `buf` 57.15 -> 66.71), so the run was noisier; the removed pool timers
  themselves are the direct before/after evidence. Remaining measured
  costs: `meshLoop` 41-52 ms over 1.1M verts (per-vertex `push_back`
  without reserve), skinned weighted remap 17.8-20.6 ms with
  `BuildSkinnedVertex` `findSock` 10.1-11.6 ms (`CRTBranch::FindSocketByName`
  linearly `_stricmp`-scans sockets despite `m_socketByName`;
  `MeshDataBlock::FindBoneBySocket` linearly scans the palette),
  `fill` 18-20 ms, `rib` 7-8 ms; static-buffer `CD3D11Buffer::Create`
  zeroing `calloc` 48.7-58.1 ms (~20k buffers / ~160 MB) remains and is
  dominated by terrain blocks.
- **Unit tests:** after removing the temporary timers and rebuilding clean
  dx11, `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all
  exited 0.
- **In-world check (final build, clean dx11 hash `5C4ED48A...`):** dx11
  visual route `round15vis` at 17:02-17:05 (spawn, Jangan with move, Lake
  Forest with move; 10 shots) all gold 707, no `dx11_shader_errors.log`;
  installed client restored to `DF286212...`. Clean dx9 build hash
  `3F4DCAEC...` completed all route markers at 17:06-17:07 (dx9 does not
  write the dx11 frame CSV) and restored the same backup hash.
- **Profiling round 16 (`ConvertMeshVerticesAndPalette` vertex vector
  growth; temporary dx11-only `Dx11MeshProf.h` and timers in
  `CResObject.cpp`, `MeshDataBlock.cpp`, `SWorld.cpp`, removed before the
  code commit):** same route, 14 AREA calls. Before (`meshprof16a`,
  profile build `BBAA11DB...`): `brb` 127.62 ms; `fill` 22.01 ms / 709
  calls / 1,231,196 verts; conversion loops `mesh` 52.10 ms / 2,749
  appends / 1,105,326 verts, `lm` 6.88 ms / 466 / 99,489 verts and `sk`
  6.86 ms / 62 / 22,795 verts; index loop 7.74 ms, weighted LOD remap
  3.37 ms / 30 calls. Reallocating `push_back` was 34.11 ms / 34,707
  reallocs copying 2,778,649 elements (84.9 MB) of `mesh`, 4.98 ms / 5,355
  / 249,681 elements (9.5 MB) of `lm`, and 1.52 ms / 741 / 56,852 elements
  (2.2 MB) of `sk`: ~40.6 ms of the ~65.8 ms conversion loops, copying
  ~3.4x the final vertex count from repeated vector growth.
- **Optimization `f89ac46a` (dx11 only):** `ReserveForAppend` grows each
  of the three `MeshDataBlock` vertex vectors geometrically (2x, or the
  exact needed size when larger) before conversion, then `resize` +
  raw-pointer fill writes the converted vertices directly; dx9 keeps the
  original per-vertex `push_back` loops.
- **Mesh conversion timing after (`meshprof16b`, profile build
  `800D535B...`, still instrumented):** identical counts (mesh 1,105,326
  verts / 2,749, lm 99,489 / 466, sk 22,795 / 62, fill 1,231,196 / 709):
  `mesh` 52.10 -> 23.10 ms (-29.00, -55.7%), `lm` 6.88 -> 3.02 ms
  (-3.86, -56.1%), `sk` 6.86 -> 5.47 ms (-1.39, -20.3%; the skinned loop
  is dominated by `BuildSkinnedVertex`), `brb` 127.62 -> 90.90 ms
  (-36.72, -28.8%). `fill` 22.01 -> 19.48 ms though its path did not
  change, `idx` 7.74 -> 7.10 ms and weighted LOD remap 3.37 -> 3.02 ms
  (unchanged paths, run variance). Per-region: `694E` mesh 20.34 -> 9.53
  ms, `61A8` lm 5.89 -> 2.29 ms.
- **Unit tests:** clean dx11 build after removing the temporary timers:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0.
- **In-world check (final build, clean dx11 hash `5BA806A0...`):** dx11
  visual route `round16vis` at 17:51-17:53 (spawn, Jangan with move, Lake
  Forest with move; 10 shots) all gold 707, no `dx11_shader_errors.log`;
  installed client restored to `DF286212...`. Clean dx9 build hash
  `3892B918...` completed all route markers at 17:54-17:55 (dx9 does not
  write the dx11 frame CSV) and restored the same backup hash.
- **Profiling round 17 (skinned socket and palette lookups; temporary
  dx11-only `Dx11SkinProf.h` and timers/counters in `CResObject.cpp`,
  `MeshDataBlock.cpp`/`.h`, `SWorld.cpp`, removed before the code commit):**
  same route, 14 AREA calls; skinned work counts were stable across runs
  (62 skinned loops / 22,795 vertices, 26,381 `BuildSkinnedVertex` calls,
  29,501 influences, 386 palette additions, 30 weighted remaps). Before
  (`skinprof17a`, profile build `C9B3C016...`): `brb` 94.04 ms, `skLoop`
  9.06 ms, `build` 9.83 ms, `findSock` 4.90 ms for 29,501 lookups scanning
  936,167 sockets (~31.7 candidates each), `findBone` 1.72 ms for 29,367
  lookups scanning 324,569 palette entries (~11.1 each), palette append
  0.30 ms, weighted remap `remapW` 4.31 ms.
- **Optimization `b714e4d0` (dx11 only):** `SkinnedLookupCache` resolves
  each mesh bone name once against the branch sockets and caches the palette
  slot per skeleton socket index; `BuildSkinnedVertex` reads the cached
  socket index and slot, falling back to `FindBoneBySocket` and palette
  insertion only on a miss. Used by `ConvertMeshVerticesAndPalette`
  (`KIND_SKINNED`) and `RemapWeightedMeshTriangles`; dx9 keeps the original
  per-influence lookups.
- **Skinned lookup timing after (instrumented `skinprof17b`, profile build
  `B07883F8...`):** same skinned counts; `skLoop` 9.06 -> 3.10 ms, `build`
  9.83 -> 1.98 ms, `remapW` 4.31 -> 2.66 ms; `findSock` 4.90 -> 0.13 ms
  (410 name lookups scanning 9,701 sockets), `findBone` 1.72 -> 0.03 ms
  (404 lookups scanning 2,468 entries), palette additions 386 unchanged
  (`pal` 0.30 -> 0.60 ms); `brb` 94.04 -> 93.59 ms (calls differed 7,607
  vs 7,684, so whole-function change is not claimed). No-inner-timer A/B
  pair with identical outer counts (`brb` 7,601 calls, `skLoop` 62 /
  22,795 verts, `remapW` 30, `build` 26,381, influences 29,501): before
  `skinouter17before` (profile build `B73E3754...`) `skLoop` 6.73 ms,
  `remapW` 3.26 ms, `brb` 90.11 ms; after `skinouter17after` (profile
  build `F5FA0AC7...`) `skLoop` 1.53 ms (-5.20, -77.3%), `remapW` 2.27 ms
  (-0.99, -30.4%), `brb` 85.57 ms (-4.54, -5.0%; other `brb` work
  varies between runs). No steady-frame claim.
- **Unit tests:** clean dx11 build after removing the temporary timers:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures).
- **In-world check (final build, clean dx11 hash `DD77720B...`):** dx11
  visual route `round17vis` at 19:35-19:37 (spawn, Jangan with move, Lake
  Forest with move; 10 shots) all gold 707, no `dx11_shader_errors.log`;
  installed client restored to `DF286212...`. Clean dx9 build hash
  `A0A85CA5...` completed all route markers at 19:38-19:40 (dx9 does not
  write the dx11 frame CSV) and restored the same backup hash.
- **Profiling round 18 (`CD3D11Buffer::Create` static copy allocation;
  temporary dx11-only `Dx11BufProf.h`, timers in `CD3D11Buffer.cpp` and an
  `SWorld.cpp` area scope, removed before the code commit):** same route,
  14 AREA calls. Before (`bufprof18a`, profile build `2457DF26...`):
  `create` 60.70 ms / 16,538 buffers, of which static `calloc` 55.00 ms
  for 147,906,956 bytes (6,287 vertex buffers / 79,094,240 bytes and
  10,251 index buffers / 68,812,716 bytes); every static buffer took
  exactly one whole-buffer lock (16,538 locks / 16,538 whole-buffer,
  0 partial), and no buffer was realized inside these scopes (realize
  counters 0), so the whole-buffer lock precedes any realization there.
  Dynamic creation and fallback zeroing were 0 in these scopes.
- **Optimization `5ca73c5e` (dx11 only):** static system copies are
  allocated with `malloc`; a whole-buffer `Lock` marks the caller write as
  covering every byte, while a partial first lock or a first `Realize`
  without one still `memset`s the buffer to zero before it can be observed
  (`m_zeroFilled` / `m_fullLock`). The original `calloc` semantics remain
  for unobserved or partially written bytes.
- **Buffer creation timing after (instrumented `bufprof18b`, profile build
  `789E2B2B...`):** identical counts and bytes (16,538 buffers, 147,906,956
  bytes; 6,287 / 10,251; 16,538 whole-buffer locks, 0 partial): `create`
  60.70 -> 26.04 ms (-34.66, -57.1%), static allocation 55.00 -> 21.26 ms
  (-33.74, -61.3%); fallback zero-fills 0 / 0 bytes. Realisation still
  occurs outside the area scopes.
- **Unit tests:** clean dx11 build after removing the temporary timers:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures).
- **In-world check (final build, clean dx11 hash `FC3997EF...`):** dx11
  visual route `round18vis4` at 20:12-20:14 (spawn, Jangan with move, Lake
  Forest with move; 10 shots) all gold 707, no `dx11_shader_errors.log`;
  earlier runs of this same hash hit 1-2 known world-only GDI capture frames
  while normal shots in the same process showed the UI and character;
  installed client restored to `DF286212...`. Clean dx9 build hash
  `40D3FA65...` completed all route markers at 20:10-20:12 (dx9 does not
  write the dx11 frame CSV) and restored the same backup hash.
- **Profiling round 19 (`CreateFromDDS` DXT decode target; temporary
  dx11-only `Dx11DdsProf.h`, timers in `CD3D11Texture.cpp` and an
  `SWorld.cpp` area scope, removed before the code commit):** same route,
  14 AREA calls. Before (`ddsprof19b`, profile build `170A44A4...`):
  `CreateFromDDS` 692.75 ms / 2,449 calls, split into create 282.65,
  `UpdateSubresource` 161.94 ms / 875 top-level uploads / 250,937,344 bytes,
  DXT decode 133.74 ms / 863 decodes / 62,009,344 px (DXT1 and DXT3 only in
  these regions), `GenerateMips` 7.98, SRV 14.20, and the full-chain decode
  target `decoded.resize` (vector zero-fill) 54.37 ms / 863 calls; the
  remaining alloc/free/parse gap was 37.87 ms. CPU mip generation (`HalfSize`)
  never ran inside these scopes (`half` 0), so all 863 decoded DXT chains
  were on the GPU-mip upload path.
- **Optimization `dea5b02c` (dx11 only):** the full-chain DXT path now
  decodes into `DecodeBuffer`, a per-thread `malloc` scratch that only grows
  and is freed at thread exit, instead of resizing a fresh zero-initialised
  `std::vector<DWORD>` per texture. `DecodeBlocks` writes every texel, and
  the scratch is not used after the upload loop in the same call.
- **Texture timing after (instrumented `ddsprof19c`, profile build
  `B6ED6F72...`):** identical DXT work (863 decodes / 62,009,344 px;
  updates 875 / 250,937,344 bytes): `CreateFromDDS` 692.75 -> 639.64 ms
  (-53.11). `resize` 54.37 -> 0 ms (-54.37) and the remaining alloc/free gap
  37.87 -> 7.42 ms; DXT decode measured 133.74 -> 141.31 ms and
  create/update 282.65 -> 297.07 / 161.94 -> 169.78 ms (machine variance,
  the work counts were identical). `545A` with identical counts (236 calls,
  162 decodes / 24,944,640 px, 163 GPU-mip uploads): `CreateFromDDS`
  179.16 -> 155.93 ms, `resize` 19.85 -> 0 and residual gap 16.09 -> 0.82
  while DXT decode 49.99 -> 55.65 and create/update 26.33 -> 29.84 /
  64.02 -> 66.55 ms.
- **Unit tests:** `D3D11StateTest` gained a 16x16 DXT1 full-chain case that
  grows the shared decode buffer and checks locked corner texels. Clean dx11
  build after removing the temporary timers: `D3D11RendererTest`,
  `D3D11StateTest` and `D3D11EffectsTest` all exited 0 (EffectsTest 26
  cases, 0 failures).
- **In-world check (final build, clean dx11 hash `B1F9BCA7...`):** dx11
  visual route `round19vis` at 20:41-20:43 (spawn, Jangan with move, Lake
  Forest with move; 10 shots) all gold 707, no `dx11_shader_errors.log`;
  installed client restored to `DF286212...`. Clean dx9 build hash
  `8DDD5750...` completed all route markers at 20:44-20:45 (dx9 does not
  write the dx11 frame CSV) and restored the same backup hash.
- **Profiling round 20 (mesh payload split; temporary dx11-only
  `Dx11MeshProf.h` with timers in `JArchiveFm.cpp`, `CPrimMesh.cpp`,
  `ResourceMgr.cpp`, `CCompoundObj.cpp` and an `SWorld.cpp` area scope,
  removed before the code commit):** same route, 14 AREA calls; warm
  `meshprof20f` totals. ARCH archive reads `dll` 132.48 ms / 20,544 reads
  / 63,221,116 bytes (`jar` 125.51 ms, `refill` 11.49). PM loads 3,223
  calls: total 351.65, open 17.95, hdr 34.70 (name 1.09, size 0.23, read
  32.79), data 122.48 (dll 82.19 ms / 4,880 reads / 48,292,869 bytes,
  jar 83.62, refill 0.03, vec 35.13, own 1.45), close 0.75, build 174.47
  (cloth 0.08, skLod 4.11, ensure 135.63 / 466, lod 34.39 / 2,718);
  PM `inclDll` 114.25 ms / 11,326 reads / 58,444,865 bytes. Shared
  `GFXFileManager.dll` read time dominates the file bytes; our archive
  copy/refill overhead is small (`data.own` 1.45 ms) and `ensure` is the
  synchronous skinned-texture load path counted as DDS work in round 19.
  Client-owned mesh work inside PM data/build: vertex vector `reserve`
  9.30 ms and fill `resize` 23.29 (plus skin/skinned 0.06, triangles 1.33,
  cloth 0.18), progressive-mesh LOD build `lod0` 4.85 + `lodN` 29.18
  (includes step counters) and `skLod` 4.11. `.d` loads 183 calls /
  180.33 ms: `resLoad` 159.92 / 395 overlapping PM and texture loads,
  `resAdd` 17.77 / 395, `inclDll` 12.42 / 3,214 reads / 7,847,483 bytes.
  `.r` loads 766 calls / 1,070.15 ms: `body` 1,053.52 (`inclDll` 124.20 /
  18,732 / 60,814,641 bytes), also overlapping PM and texture work.
- **Profiling round 20 LOD split (temporary dx11-only timers in
  `CPrimMesh.cpp`, removed before the code commit):** same route; before
  `lodprof20before` (profile build `BB7D43A7...`): non-skinned
  `BuildLodIndices` 2,912 calls / 693,875 triangles / 1,136,519 vertices
  total 29.62 ms (`lod0` 5.42, `lodN` 24.21), with 2,093 calls (369,841
  triangles) having `m_field7C == 0`; skinned `BuildSkinnedLodIndices`
  466 calls / 52,026 triangles / 99,489 vertices total 3.58 ms (`lod0`
  0.57, `lodN` 3.01), with 413 calls (35,608 triangles) at `m_field7C ==
  0`. When `m_field7C == 0` the cut equals the vertex count, so no corner
  can collapse and levels 1-4 are plain copies of the triangle list.
- **Optimization `357ce547` (dx11 only):** LOD0 is flattened with one
  `memcpy` of the `Elem6` triangle list; each level is built by
  `BuildLodIndexLevel`, which copies the triangle list directly when the
  cut is at or past the end of the vertex list (covers all `m_field7C ==
  0` meshes) and otherwise runs the collapse walk over `[cut, vertex
  count)` into a raw output pointer. dx9 keeps the original loops. A
  per-vertex collapse-root cache was also tried and dropped:
  `lodprof20after`/`lodprof20after2` measured 20.37 / 20.08 ms (A) and
  1.92 / 2.16 ms (B), slower than the direct walk.
- **LOD build timing after (instrumented `lodprof20fast`, profile build
  `6249B5A5...`; `lodprof20fast2` repeat):** counts 2,915 calls /
  694,474 triangles in `fast2` vs before's 2,912 / 693,875 (route loads
  vary slightly): `BuildLodIndices` 29.62 -> 16.90 ms (-12.72, -42.9%),
  `lod0` 5.42 -> 2.47 and `lodN` 24.21 -> 14.44; skinned counts identical
  (466 / 52,026 / 99,489): `BuildSkinnedLodIndices` 3.58 -> 1.54 ms
  (-2.04, -57.0%), `lod0` 0.57 -> 0.27 and `lodN` 3.01 -> 1.27.
  Combined 33.20 -> 18.44 ms (-14.76); the first fast run measured 16.57
  / 1.69 ms with fewer loaded triangles. No steady-frame claim.
- **Unit tests:** clean dx11 build after removing the temporary timers:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures).
- **In-world check (final build, clean dx11 hash `E9373AF9...`):** dx11
  visual route `round20vis4` at 21:55-21:57 (spawn, Jangan with move, Lake
  Forest with move; 10 shots) all gold 707, no `dx11_shader_errors.log`;
  earlier runs of the same hash hit the known GDI capture artifacts
  (`round20vis` world-only `town_pos`, `round20vis2` world-only
  `spawn_pos`) or stayed at character select (`round20vis3`) and were not
  counted; installed client restored to `DF286212...`. Clean dx9 build
  hash `DB417866...` completed all route markers at 21:58-21:59 (dx9 does
  not write the dx11 frame CSV) and restored the same backup hash.
- **Profiling round 21 (`resAdd` split; temporary dx11-only
  `Dx11ResAddProf.h`, timers in `CCompoundObj.cpp`, `CResObject.cpp`,
  `MtlMeshDataBatch.cpp`, `MeshDataBlock.cpp`, `CRTModPalette.cpp`,
  `CRTModSet.cpp` and an `SWorld.cpp` area scope, removed before the code
  commit):** same route, 14 AREA calls. First pass `resaddprof21a`
  (profile build `D2584B82...`): `src=d` 397 calls / 29.05 ms, split
  `tCreate` 14.36, `tFx` (`EnsureRuntimeModPalette`) 12.25 / 319 calls,
  `tGeom` 1.64, `tEnsure` 0.39, rest <= 0.07. Path 4 (actual buffer
  build) 77 calls / 26.34 ms (`tCreate` 14.21, `tFx` 11.61, `tGeom`
  0.33), path 3 (buffers already present) 294 calls / 2.68 ms, path 1
  (no materials) 26 calls / 0.04 ms. Inside path 4:
  `BuildMeshBatches` 11.91, AddMesh 7.68, vertex-buffer create 3.55
  (`fillInit` 0.32, `fillLoop` 3.21, `fillEnd` 0.02),
  `BuildRenderIndexBuffers` 1.13, batch free 1.07; no lightmap batches.
  Top single `tFx` calls were in `694E` 5.106 ms and `61A8` 3.827 ms
  (one named modifier set, three modifiers each). `src=o` context: 7,424
  calls / 311.19 ms, `tCreate` 106.09 (`BuildRenderBuffers` 105.28),
  `tFx` 162.07, `tGeom` 23.17.
- **Round 21 deeper split (`resaddprof21b`, profile build `33BDA8FF...`):**
  `src=d` 397 calls / 23.63 ms: `tCreate` 13.29, `tFx` 7.79 / 309
  nonzero calls, `tGeom` 1.78, `tEnsure` 0.39, rest <= 0.07. Path 4 77
  calls / 20.72 ms: `tCreate` 13.15, `tFx` 7.03, `tGeom` 0.35;
  `brbTotal` 13.14. `BuildMeshBatches` 11.03 = AddMesh 6.99
  (`BuildFaceDataAndLods` 5.98, of which `ConvertMeshVerticesAndPalette`
  5.41 with index rebase 0.87 and `resize(3*tri)` 0.50; new block 0.42,
  new face 0.31, push 0.15), vertex-buffer create 3.42 (`fillInit` 0.31,
  `fillLoop` 3.09, `fillEnd` 0.02); `BuildRenderIndexBuffers` 1.05;
  batch free 0.98. The 77 path-4 builds covered 586 meshes, 163,670
  vertices and 91,323 triangles, all unskinned and `bLod == 0`. `tFx`
  total 7.25 ms from 221 named palettes / 278 modifiers;
  `CRTModParticle::Initialize` dominates (`fxModInit` 6.39,
  `fxCreateMod` 0.34) and its slow calls land in the EasyFx factory
  creates (`61A8` 2.885, `694E` 2.281), not the `CRTModSet` loop itself.
  `src=o` context: 7,435 calls / 214.29 ms, `tCreate` 102.51
  (`BuildRenderBuffers` path 4 100.20), `tFx` 73.24, `tGeom` 19.71.
- **Optimization `963d14cf` (dx11 only):** `MeshDataBlock::MeshVertex`
  has an empty default constructor on dx11 so `resize()` in
  `ConvertMeshVerticesAndPalette` no longer zero-fills the appended
  block before every field is overwritten; appending `KIND_MESH`
  vertices copies the 32 leading bytes of each `Elem44` directly with
  `memcpy` (a static_assert pins the `Elem44::field32` offset to
  `sizeof(MeshVertex)`), and the triangle-corner rebase writes through a
  raw `WORD*` instead of checked `std::vector` indexing. dx9 keeps the
  original loops and vertex type.
- **Conversion timing after (same temporary timers; two alternating
  baseline/candidate pairs on the same route, identical `.d` counts
  397 / 163,670 verts / 91,323 tris):** baseline build `703FB54F...`
  (`resaddprof21b2`, `resaddprof21b3`) vs candidate build `021041FF...`
  (`resaddprof21e2`, `resaddprof21e3`): `.d` `fdlConv` 4.75 / 4.53 ->
  3.21 / 3.01 ms (mean 4.64 -> 3.11, -1.53, -33.0%), split into index
  rebase 0.90 / 0.84 -> 0.29 / 0.29 and vertex copy 3.86 / 3.68 ->
  2.92 / 2.72; `AddMesh` 6.22 / 5.97 -> 4.64 / 4.36; `tCreate` 11.68 /
  11.19 -> 10.34 / 9.40; `.d` `tTotal` 20.37 / 17.40 -> 17.99 / 16.99
  (mean 18.89 -> 17.49, -1.40). Other `.d` phases did not move with the
  change (`tFx` 6.55 / 4.14 vs 5.19 / 5.41, vertex-buffer fill 2.71 /
  2.73 vs 3.02 / 2.60) and run-to-run speed varies; no steady-frame
  claim. Across all `AddResource` calls (`src=o`, route loads vary
  slightly in vertex/triangle counts), `fdlConv` 33.68 / 29.77 -> 23.88 /
  23.78 ms.
- **Unit tests:** clean dx11 build after removing the temporary timers:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures).
- **In-world check (final build, clean dx11 hash `D5FB36F9...`):** dx11
  visual route `round21vis2` (spawn, Jangan with move, Lake Forest with
  move; 10 shots) all gold 707, no `dx11_shader_errors.log`; the first
  run `round21vis` had the known first `spawn` capture artifact (gold 16,
  remaining shots 707) and was not counted; installed client restored to
  `DF286212...`. Clean dx9 build hash `CDB9F70B...` completed all route
  markers (dx9 does not write the dx11 frame CSV) and restored the same
  backup hash.
- **Profiling round 22 (static-buffer staging fill; temporary dx11-only
  `Dx11BufProf.h`, timers and C/F/L/U logging in `CCompoundObj.cpp`,
  `CResObject.cpp`, `CVBStatic.cpp`, `CD3D11Buffer.cpp/.h`, removed before
  the code commit):** same route. First pass `bufprof22a` (profile build
  `EBB4B21D...`): `FillVertexBuffer` 760 calls; `.d` 77 calls / 163,670
  verts / 5.24 MB, loop ~3.0 ms; `o` 683 calls / 1,050,624 verts /
  34.73 MB, loop ~13.8 ms. A half-call pre-touch probe (one byte per
  4 KiB page before the writes) cut loop cost from ~0.61 to ~0.13 ns/B
  `.d` and ~0.39 to ~0.12 ns/B `o`: fault cost ~2.5 ms `.d` and ~9.6 ms
  `o`, warm memcpy ~0.5 ms `.d` / ~4.2 ms `o`. `InitializeDescriptor`
  (malloc only) 1.52 / 1.6 ms across `.d` / `o`; begin negligible; end
  ~0.17 ms.
- **Rejected direct upload attempt (`bufprof22b`, profile build
  `E7EAFC6A...`):** per-block `UpdateSubresource` with a `D3D11_BOX`
  regressed badly against `bufprof22a`: `.d` begin 2.66 ms normal /
  2.94 probe and loop 12.02 / 4.64 ms for 3.16 / 2.08 MB, `o` begin
  26.73 / 26.14 ms and loop 76.11 / 62.97 ms for 17.65 / 18.34 MB
  (~230-260 MB/s, ~20-30 us/call) versus baseline ~0.39-0.61 ns/B. It
  also eagerly created all VBs, losing the lazy-buffer savings; reverted,
  not committed.
- **Broad static-buffer profile (`bufprof22all1`, profile build
  `F351F66B...`):** 20,331 static creates (9,161 VB / 11,158 IB),
  15,186 frees, 950,583 locks (event logging heavy). Pre-realize static
  VB fills total 102.92 MB / ~40 ms: CResObject tag3 773 locks / 41.16 MB
  / 16.41 ms, direct terrain/atmosphere tag0 9,375 / 61.70 MB / 23.54 ms,
  tag1 4 / 0.07 MB; static IB pre-realize 11,158 / 71.34 MB / 16.16 ms;
  dynamic render-ring locks VB 887,823 / 109.71 ms, IB 41,059 / 12.39 ms.
  The staging copy still faults fresh `m_bytes` in both builds; the
  direct-fill change targets the extra converted block copy in front of it.
- **Optimization `005416a8` (dx11 only):** unskinned non-LOD mesh pass:
  `MeshDataBlock` no longer stores converted `m_vecMeshVertices`;
  `m_nDirectVertexCount` tracks the block's count (included in
  `GetVertexCount()`), `ConvertMeshVerticesAndPalette` increments it for
  `KIND_MESH` while still writing the rebased face indices, and
  `CResObject::CreateDirectMeshVertexBuffer` copies each mesh's leading
  32 `Elem44` bytes directly into the static vertex buffer with
  `CVBStatic::Write` in batch/face order. LOD, skinned and lightmap paths
  are unchanged; dx9 keeps the original loops and fields.
- **Fill timing after (same temporary timers; two alternating
  baseline/candidate pairs on the same route with direct-capable fills
  flagged):** baseline profile build `9BB59324...` (`r22b1`, `r22b2`) vs
  candidate profile build `C72A48F6...` (`r22c1`, `r22c2`). `.d` direct
  counts identical (77 calls / 163,670 verts / 5.24 MB): `BuildMeshBatches`
  total 10.39 / 9.14 -> 6.17 / 6.56 ms (mean 9.77 -> 6.37, -3.40, -34.8%).
  `o` direct-capable baseline 545 / 541 calls, 951,379 / 933,672 verts,
  30.44 / 29.88 MB vs candidate 535 / 535 calls, 925,035 / 925,035 verts,
  29.60 / 29.60 MB: total 51.30 / 51.00 -> 31.06 / 33.02 ms (mean 51.15
  -> 32.04, -19.11, -37.4%). Combined mean 60.92 -> 38.41 ms (-22.51,
  -37.0%). Nested staging fill unchanged within noise (`.d` 3.83 / 3.29
  vs 3.65 / 3.87; `o` direct-capable 19.76 / 16.89 vs 18.52 / 20.04);
  subtracting it leaves AddMesh conversion/block/face work `.d` mean
  6.21 -> 2.61 and `o` mean 32.82 -> 12.76 (combined 39.02 -> 15.37 ms,
  -23.65, -60.6%), matching removal of the intermediate block allocation
  and copy. Route `o` counts vary slightly between runs. Overall frame CSV
  (noisy, loading-duration-sensitive) baseline p95 73.1 / 70.4 ms,
  >50 ms 56.1% / 47.7%; candidate p95 70.6 / 74.0 ms, >50 ms 54.0% /
  62.2% (one pair slower); no steady-frame claim.
- **Unit tests:** clean dx11 build after removing the temporary profiling:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures).
- **In-world check (final build, clean dx11 hash `269DD775...`):** dx11
  visual route `round22vis` (spawn, Jangan with move, Lake Forest with
  move; 10 shots) all gold 707, no `dx11_shader_errors.log`; installed
  client restored to `DF286212...`. Clean dx9 build hash `BFF07D9B...`
  completed all route markers (dx9 does not write the dx11 frame CSV) and
  restored the same backup hash.
- **Profiling round 23 (static buffer copies; temporary dx11-only
  `Dx11BufProf.h` and logging in `CD3D11Buffer.cpp/.h`, removed before
  the code commit):** same route, recording static `CD3D11Buffer` create
  (`C`, malloc), release (`R`, free), static lock-to-unlock fill (`L`)
  and `Realize` (`U`). Two alternating baseline/candidate pairs:
  baseline profile builds `294E0320...` (`buf23_b1`, `buf23_b2`) vs
  candidate `1E13F400...` (`buf23_c1`, `buf23_c2`); all events ran on one
  thread in each process. Baseline `C` 32.391 / 30.911 ms for 166.87 /
  167.25 MB (20,275 / 20,281 calls), `R` 26.437 / 25.920 ms for 134.73 /
  135.52 MB (15,152 / 15,219), `L` 68.023 / 63.687 ms for 175.91 /
  176.24 MB (21,654 / 21,627), `U` 323.073 / 327.759 ms. Lengths were
  dominated by 6,936-byte blocks (6,987 calls / 48.46 MB / 11.191 ms):
  the terrain grid copies. The length distribution showed repeated
  recycling of 256-byte-rounded classes; a 64 KiB maximum block and
  32 MiB cache bound was chosen from the baseline trace.
- **Optimization `0ebe01d5` (dx11 only):** static system-memory copies
  are recycled through 256-byte classes from 256 B to 64 KiB (256
  classes), LIFO free lists protected by a small Interlocked spin lock,
  with total cached bytes capped at 32 MiB; larger blocks and excess
  frees stay on `malloc`/`free`. The existing zero-fill and whole-buffer
  rules still run for every new buffer, so a recycled copy never leaks
  old bytes; dynamic buffers and dx9 are unchanged. `D3D11StateTest`
  gained `CheckStaticPoolReuse`, which fills a 64-byte buffer with
  `0xa5`, releases it, reuses the class for a 32-byte buffer and checks
  that a partial first write zeroes the rest.
- **Buffer timing after (same temporary logging, two alternating
  pairs):** `C` total 32.391 / 30.911 -> 18.706 / 18.508 ms (mean 31.651
  -> 18.607, -13.044, -41.2%); candidate hits 12,841 / 12,870 of 20,176 /
  20,274 creates (63.6% / 63.5%), with misses allocating 79.51 / 79.63 MB
  (16.754 / 16.649 ms) of 166.45 / 166.70 MB requested and all hits
  costing 1.953 / 1.859 ms total. `R` total 26.437 / 25.920 -> 6.618 /
  7.623 ms (mean 26.179 -> 7.121, -19.058, -72.8%); 14,628 / 14,657
  releases were
  cached and 507 / 507 went to `free`. `L` fill 68.023 / 63.687 ->
  60.881 / 61.388 ms (mean 65.855 -> 61.135, -4.720, -7.2%) over nearly
  equal bytes (176.08 -> 175.08 MB mean), consistent with warm recycled
  pages; `U` Realize 325.416 -> 323.313 ms mean was unchanged within run
  variance. Combined `C` + `R` + `L` mean 123.685 -> 86.862 ms (-36.823,
  -29.8%). Route counts vary slightly between runs. Overall frame CSV
  was not used for a steady-frame claim.
- **Unit tests:** clean dx11 build after removing the temporary logging:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures); StateTest passed the new reuse
  case.
- **In-world check (final build, clean dx11 hash `B145D6FE...`):** dx11
  visual route `round23vis3` (spawn, Jangan with move, Lake Forest with
  move; 10 shots) all gold 707, no `dx11_shader_errors.log`; an earlier
  `round23vis` run had one known intermittent world-only GDI capture
  frame (`town_pos` gold 0) and was not counted. Installed client
  restored to `DF286212...`. Clean dx9 build hash `BFF07D9B...` (no
  work to do; renderer and test files are dx11-only) completed all route
  markers (dx9 does not write the dx11 frame CSV) and restored the same
  backup hash.
- **Profiling round 24 (`DecodeBlocks` split; temporary dx11-only
  `Dx11DdsProf.h` plus timers in `CD3D11Texture.cpp`, removed before the
  code commit):** same route, logging every `DecodeBlocks` call
  (format, width, height, call site, duration) and total `CreateFromDDS`
  duration. Two alternating baseline/candidate pairs: baseline profile
  builds `697870FA...` (`tex24_b1`, `tex24_b2`) vs candidate `571B0241...`
  (`tex24_c1`, `tex24_c2`); all events ran on one thread in each process.
  Every route decode used site 1 (full-chain DXT expansion); site 0 (the
  power-of-two stretch path) ran zero times. Pair 1 had only DXT1 and
  DXT3, 387 decodes / 51,148,800 px, in both runs: baseline
  `CreateFromDDS` total 706.778 ms and decode 123.103 ms (DXT1 221 calls
  / 80.203 ms, DXT3 166 / 42.900); candidate total 660.984 ms and decode
  98.361 ms (DXT1 62.469, DXT3 35.892). Pair 2 loaded a larger
  DDS set (baseline `CreateFromDDS` 6399 calls / 1549.376 ms, candidate
  6383 / 1427.732) with 960 vs 957 decodes / 68.13M vs 67.86M px:
  baseline decode 176.686 ms (DXT1 695 / 124.861, DXT3 213 / 49.296,
  DXT2 52 / 2.529) vs candidate 135.922 ms (DXT1 693 / 91.777,
  DXT3 212 / 41.673, DXT2 52 / 2.472). Route DDS counts vary between
  runs; comparisons use each pair's own counts and per-pixel rates.
- **Optimization `b858dbfa` (dx11 only):** full 4 x 4 DXT1/2/3 blocks
  expand a whole 4-pixel row through one SSSE3 `pshufb` from the
  four-colour palette, driven by a 256-entry 16-byte row mask table and
  a 256-entry DXT2/3 alpha-pair table; partial edge blocks keep the
  scalar bounds-checked path, DXT4/5 are unchanged, and a cached CPUID
  SSSE3 check falls back to the existing scalar decoder on older CPUs.
  The palette calculation is shared as `BlockColors`. `D3D11StateTest`
  gained a full-chain DXT2 case, a 5 x 5 DXT1 partial-edge case and a
  5 x 5 DXT3 partial-alpha-edge case. Temporary equivalence harness:
  27,410 comparisons over DXT1..5, sizes 1..37 and large/odd sizes
  (including 300x250 and 511x257) were bit-identical to the previous
  decoder.
- **Decode timing after (same temporary logging, two pairs):** pair 1
  decode 123.103 -> 98.361 ms (-24.742, -20.1%); pair 2 176.686 ->
  135.922 ms (-40.764, -23.1%). Combined weighted decode 299.789 ->
  234.283 ms (-65.506, -21.9%; 2.513 -> 1.969 ns/px). By format over
  both pairs: DXT1 205.064 -> 154.246 ms on 916 / 914 calls (-50.818,
  -24.8%; 2.405 -> 1.812 ns/px), DXT3 92.196 -> 77.564 ms on 379 / 378
  calls (-14.632, -15.9%; 2.789 -> 2.356 ns/px); DXT2 (pair 2 only)
  52 calls 2.529 -> 2.472 ms (2.661 -> 2.602 ns/px, small share).
  Logged `CreateFromDDS` total fell 706.778 -> 660.984 ms in pair 1 and
  1549.376 -> 1427.732 ms in pair 2 (-6.5% / -7.9%). Overall frame CSV
  was not used for a steady-frame claim.
- **Unit tests:** clean dx11 build after removing the temporary logging:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures); StateTest passed the new DXT2
  and edge-block cases.
- **In-world check (final build, clean dx11 hash `3CA49115...`):** dx11
  visual route `round24vis2` (spawn, Jangan with move, Lake Forest with
  move; 10 shots) all gold 707, no `dx11_shader_errors.log`; an earlier
  `round24vis` run on clean build `8CE443CF...` also had 10/10 gold 707.
  Installed client restored to `DF286212...`. Clean dx9 build hash
  `BFF07D9B...` (no work to do; renderer and test files are dx11-only)
  completed all route markers (`round24dx9`; dx9 does not write the dx11
  frame CSV) and restored the same backup hash.
- **Profiling round 25 (shared GFX read path; temporary dx11-only
  `Dx11EnsureProf.h` and timers in the client ensure/DDJ/load files,
  removed before the code commit):** full-route `L`/`D`/`C` logging and
  ensure-gated logging on the same route. Baseline ensure (466 unique
  misses): `E` 323.1 ms, `L` 312.0 ms (open 3.0, header 15.3, stream
  293.1, close 0.7), `D` 291.3 ms (size 0.1, body read 165.4, D3DX info
  3.0, `CreateFromDDS` 122.9), `C` 113.4 ms; all flags 27, DXT1 x416 /
  DXT3 x50, 8-10 mips. First full-route baseline trace: `L` 6,879 calls
  / 4,951.3 ms (stream 4,458.2), `D` body read 3,210.25 ms / 6,360
  calls, `C` 1,316.03 ms; 403 repeated successful DDJ paths / 467 extra
  calls. OS file-cache state varied strongly between route runs (the
  first trace was cold; later warm runs read the packs from RAM), so all
  before/after comparisons below use consecutive interleaved runs and
  discard the first cold run.
- **Optimization `a65517d7` (dx11 opt-in in shared `GFXFileManager.dll`):**
  `CPFileManager` gains `SetConfig`/`GetConfig` key 4 (`m_bFastRead`,
  appended to the packed class); `Read` uses `ReadCoalesced` only when
  the flag is set, the pack is read-only (`!m_bWritable && !file.bWrite`)
  and the request is at least one 4 KB page. Cached pages are copied from
  `m_cache`; each contiguous uncached run is served by one `ReadFile`
  straight into the caller's buffer (looping on short reads, preserving
  the page-read error callback), instead of one 4 KB `ReadFile` plus
  cache insertion per page. Smaller reads keep the existing page-cache
  path. The dx11 client sets key 4 on its five main packs and four loader
  packs in `CGame::OpenPackFiles`; dx9 sets nothing, and the DLL default
  path and write/dirty-page behavior are unchanged.
- **Read timing after (temporary logging, same route; warm-cache runs
  b2-b4 baseline `F5AA5762...` vs c1-c4 candidate `2331E4F7...`, one
  thread per process; one truncated log tail line per forced exit
  ignored):** full-route `D` body read 380.9 / 380.6 / 381.7 ms
  (mean 381.1) -> 111.8 / 101.0 / 118.7 / 103.0 ms (mean 108.6),
  -272.4 ms (-71.5%), on 6,326-6,351 vs 6,341-6,388 `D` calls; route
  `L` total 1,649.6 / 1,694.5 / 1,610.5 ms (mean 1,651.5) -> 1,483.9 /
  1,442.5 / 1,546.9 / 1,465.4 ms (mean 1,484.7), -166.9 ms (-10.1%),
  with `L` stream 1,559.8 -> 1,380.9 ms (-11.5%) and `L` open 48.0 ->
  42.9 ms. `L` header (small reads) rose 39.2 -> 56.2 ms (+43%) because
  coalesced bulk reads no longer populate `m_cache` for later small
  reads; the net `L` still fell. Ensure `D` body read 11.43 / 9.22 /
  8.97 ms (mean 9.87) -> 3.87 / 4.17 / 5.44 / 4.01 ms (mean 4.37,
  -55.7%), ensure header 1.28 -> 4.11 ms (+2.83), while ensure `E`
  total was dominated by `CreateFromDDS` GPU variance (baseline
  127.96-165.86 ms vs candidate 133.04-174.03 ms) and gives no reliable
  claim. Overall frame CSV was not used for a steady-frame claim.
- **Unit tests:** clean dx11 build after removing the temporary logging:
  `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest` all exited
  0 (EffectsTest 26 cases, 0 failures).
- **In-world check (final build, clean dx11 hash `BAC9C4E2...`, rebuilt
  `GFXFileManager.dll` `1155B7A1...`):** dx11 visual route `round25vis`
  (spawn, Jangan with move, Lake Forest with move; 10 shots) all gold
  707, no `dx11_shader_errors.log`; installed client restored to
  `DF286212...`. Clean dx9 build hash `CE560689...` (shared `CGame.cpp`
  rebuilt; dx9 sets no key 4) completed all route markers with the
  rebuilt DLL in its default path (`round25dx9`; dx9 does not write the
  dx11 frame CSV) and restored the same backup hash. The rebuilt DLL
  was deployed from a backup of the installed `GFXFileManager.dll`
  (`1097CE40...`) and the installed DLL was restored and hash-checked
  afterwards.
- **Geometry corruption fix `5b3bac3b` (dx11 only; regression from
  round-22 `005416a8`):** reported building/terrain geometry spikes. Root
  cause: `CResObject::CreateDirectMeshVertexBuffer` copied
  `sizeof(MeshVertex) * vecVertices.size()` (32 bytes per vertex) as one
  contiguous block from `CPrimMesh::m_vec44`, whose `Elem44` elements
  are 44 bytes; after the first vertex the copy read each element's
  trailing `field32` / `collapseParent` / `collapseTris` as the next
  vertex's position/normal/UV data. Unskinned non-LOD meshes (the Lake
  Forest pavilion, Jangan buildings) therefore rendered with garbage
  vertices. Evidence: current `2426b494` (and `check25prepool`, round-25
  exe with `CD3D11Buffer` reverted to pre-round-23 and the original
  installed DLL) showed the exploded pavilion at `/PosTo 169 94 1441.1
  22.0 958.2`; reverting only `005416a8` (temp build `550F0426...`)
  restored the intact pavilion. The fix packs each `Elem44`'s leading
  32 bytes per element straight into the locked `CVBStatic` cursor.
- **Unit tests:** clean dx11 build after the fix: `D3D11RendererTest`,
  `D3D11StateTest` and `D3D11EffectsTest` all exited 0 (EffectsTest 26
  cases, 0 failures); `git diff --check` clean.
- **In-world check:** clean dx11 build `38B122CE...` visual route
  `check25fix1` with original installed `GFXFileManager.dll`
  `1097CE40...` (10 shots all gold 707, no `dx11_shader_errors.log`;
  Lake Forest pavilion and Jangan buildings intact) and route
  `check25fixfast` with rebuilt `GFXFileManager.dll` `1155B7A1...`
  deployed from a backup of `1097CE40...` (10 shots all gold 707,
  pavilion and Jangan intact); installed DLL restored and hash-checked
  `1097CE40...`, client restored `DF286212...`. Clean dx9 build
  `1C11422B...` completed all route markers (`check25fixdx9`, unchanged
  dx9 path, pavilion intact) and restored the same backup hash.
- **Wider dx11 visual sweep and Niya Remains texture crash `094dc0a9`
  (dx11 only):** pre-fix builds (`38B122CE...`, original installed DLL
  `1097CE40...`) visited Jangan, Lake Forest, Donwhang, Hotan,
  Constantinople, Samarkand, Qin-Shi Tomb entrance, Donwhang field and cave
  interior, Asia Minor, Europe field, Central Asia, Karakoram ruins,
  Taklamakan, Roc Mountain, Black Robber Den and Western China Ruins with
  intact geometry and no `dx11_shader_errors.log`; Alexandria and
  Alexandria Delta could not be validated because their regions bind
  offline GameServer 2. At `/PosTo 128 104 1285 206 176` (Niya Remains)
  dx11 exited and wrote `Dump\1V[2027-01-01 09-31-35]...dmp`. The dump was
  the intentional null write in `AssertFailHandler` (`client.cpp:75`,
  exception `0x1404fef8c`) after `ASSERT("prim\mtrl\bldg\ruins\taklamakan
  des\remain etc\ruin_takla_destroyh03_04.ddj Loading Failed."), 125,
  ResourceMgr.h`. That DDJ is 248 x 256 DXT1 with 9 stored mip levels;
  `CPrimTexture::OnQueryName` validates device texture dimensions with
  `ComputeMipLevels`, which rejects 248 as non-power-of-two. D3DX's default
  dx9 load rounds it up to 256 x 256, while dx11 `CreateFromDDS` only
  rounded single-level (`fileLevels == 1`) images and left the 9-level
  texture at 248 x 256. The same teleport on clean dx9 `1C11422B...`
  (`dx9niya`) succeeded (gold 707, intact Niya Remains buildings, no dump),
  confirming a dx11 loader mismatch.
- **Fix `094dc0a9`:** `CreateFromDDS` now rounds every non-power-of-two 2D
  DDS loaded with `fullMipChain`, decodes and stretches the top level to the
  next power of two and rebuilds the chain from it (`fileLevels = 1`),
  matching D3DX's default load. `D3D11StateTest` adds a 5 x 5 two-level
  DXT1 case checking 8 x 8 A8R8G8B8, 4 levels and the stretched corners.
- **Unit tests:** clean dx11 build after the fix: `D3D11RendererTest`,
  `D3D11StateTest` and `D3D11EffectsTest` all exited 0 (EffectsTest 26
  cases, 0 failures); `git diff --check` clean.
- **In-world check after fix:** clean dx11 build `6845B063...` route
  `wide4fix` visited spawn Jangan, Asia Minor, Europe field, Central Asia,
  Karakoram ruins, Taklamakan, Roc Mountain, Black Robber Den, Western
  China Ruins, Niya Remains (`/PosTo 128 104 1285 206 176`), Bandits
  Mountain Stronghold (`/PosTo 160 92 771 1390 966`), Lake Forest pavilion
  and back to Jangan; every stop responded. Niya Remains rendered the same
  intact ruins as dx9 (gold 707); Bandits stronghold (following shot), Lake
  Forest pavilion and Jangan were intact, with no new dump and no
  `dx11_shader_errors.log`. Some `_pos` captures and the Bandits first shot
  caught terrain/sky before objects/UI appeared (the Black Robber Den
  capture pair was terrain-only in this run; its full scene was verified
  in `sweep_wide3`). Installed client restored `DF286212...` / DLL
  `1097CE40...`. Clean dx9 build
  unchanged `1C11422B...` route `dx9verify` (Lake pavilion, Niya Remains,
  Jangan) completed all markers gold 707 and restored the same backup hash.
- **Fix `9ba0709c` (shared DDJ loaders; applies to both renderers):**
  both `CreateTextureFromDDJStream` implementations (`DDJTexture.cpp`
  main thread, `CTextureLoadingManager.cpp` worker) read the record size
  into a local but never stored it in `SDDJRecord::nSize`, leaving the
  descriptor fields stale. Scanned 16,181 loose Server Data DDJ files:
  16,169 had `nSize == file length - 12`; 12 horse/hat files
  (`c_dhorse1_02`, `c_dhorse5_02`, `c_dhorse6_02`, `c_horse_1..3`,
  `t_dhorse2_02`/`03`, `t_dhorse3_02`/`03`,
  `avatar_m_2017_saytan_hat`, `avatar_w_2017_saytan_hat`) overstate
  `nSize` by 256 or 65536 bytes while carrying a complete DDS. The shipped
  client `Data.pk2` entries for those 12 files have the same overstatement,
  and `CPFileManager::Read` clamps reads to the open entry/file end and
  returns TRUE on a short read. Both loaders now validate the first size
  read and the body read, store the bytes actually read plus the size field
  in `nSize` (so `GetImageSize()` matches the readable DDS payload for both
  loose and packed records), reject an empty image, and
  `SDDJRecord::GetImageSize()` returns 0 for `nSize <= 8`; the worker also
  clears its scratch capacity when `malloc` fails.
- **Unit tests:** clean dx11 build after the fix: `D3D11RendererTest`,
  `D3D11StateTest` and `D3D11EffectsTest` all exited 0 (EffectsTest 26
  cases, 0 failures); `git diff --check` and `check_reinvention.py` clean.
- **In-world check after fix:** clean dx11 build `2DC25420...` route
  `ddjfix` visited spawn Jangan, Hotan, Constantinople, Samarkand, Niya
  Remains, Lake Forest pavilion and back to Jangan; every stop responded,
  all shots showed gold 707, Lake Forest pavilion and Niya Remains were
  intact, with no new dump and no `dx11_shader_errors.log`. Clean dx9 build
  `A5383ABF...` route `ddjfixdx9` repeated the same stops with the same
  result (all gold 707, no new dump). Installed client restored and
  hash-checked after both routes: exe `DF286212...`, DLL `1097CE40...`.
- **In-world verification of the 12 overstated DDJ records:** temporary
  dx11 instrumentation on the loader request/async result paths (removed
  before commit) exercised all 12 records through real item use/equip:
  - Male avatar hat `ITEM_MALL_AVATAR_M_2017_SAYTAN_HAT` (43840) equipped
    on the character: `avatar_m_2017_saytan_hat.ddj` and its `_dress` and
    `_01` companions reached `async 1`.
  - `ITEM_COS_C_HORSE1..3` mounts: `c_horse_1..3.ddj` reached `async 1`.
  - `ITEM_COS_C_DHORSE1..3` transports: `c_dhorse1/5/6_01/02.ddj`
    reached `async 1` (`c_dhorse1_02`, `c_dhorse5_02`, `c_dhorse6_02`
    are overstated records).
  - `ITEM_COS_T_DHORSE2/3` transports (require trader job state and
    level 90; scroll consumed on right-click): `t_dhorse2/3_01/02.ddj`
    reached `async 1`; PgUp -> agreement Yes destroyed the transport and
    deleted the `_CharCOS`/`_InvCOS` rows.
  - `t_dhorse2_03.ddj` and `t_dhorse3_03.ddj`: both records were read
    and passed to DDS decode, returning `async 0`. They are valid 8-bit
    palettized DDS files (`DDPF_PALETTEINDEXED8`, flags 0x20, 8 bpp,
    256x256, 9 mips, 1024-byte palette, 88,533-byte DDS / 88,553-byte
    entry, overstated `nSize` 88,797). `CD3D11Texture::CreateFromDDS`
    does not map palette-indexed formats (pre-existing dx11 format gap,
    not a clamp failure).
  - Female avatar hat `ITEM_MALL_AVATAR_W_2017_SAYTAN_HAT` (43841):
    `CIFNewItemMall::AddPreviewItem` gates on
    `CSOItem::CheckRequirements(0xFFFF)`, whose `REQ_RACE` rejects the
    female item for the male character; the old `CIFItemMall` window is
    not instantiated in this build. Verified instead with a temporary
    female character model (`RefObjID` 1908 -> 1930), empty equipment
    slots and the avatar item in `_InventoryForAvatar` slot 0:
    `avatar_w_2017_saytan_hat.ddj` (with `_dress` and `_01`) reached
    `async 1`. The DB was backed up before the change and restored
    afterwards; normal client (exe `DF286212...`, DLL `1097CE40...`)
    logged in at level 77 and the baseline row/slot/item state
    (items max ID 27, pool 27 rows, `_LatestItemSerial` 202, COS rows
    cleared, inventory/avatar slots restored) was checked. Temporary
    instrumentation was removed and the test item-2159 dump deleted.
- **Fix `5b89a30c` (shared GFXFileManager.dll key 4):**
  `a65517d7`'s `ReadCoalesced` read uncached runs straight into the
  caller's buffer without inserting those pages into `m_cache`, so
  later small reads missed pages `ReadRaw` would have cached. Temporary
  aggregate read instrumentation on the same warm route (cold first
  runs discarded, baseline/fix runs interleaved, removed before the
  code commit) measured small-read page misses 30,917-31,035 with
  `ReadRaw` (`nofast2`/`nofast3`) versus 36,102-36,137 with the
  unpatched coalesced path (`old3`/`old4`), +5,067 to +5,102, with
  `Data.pk2` small-read misses 7,314-7,397 -> 11,817-11,873 and time
  72.1-75.2 -> 110.9-112.4 ms; total small-read time 325.1-326.5 ->
  376.5-395.4 ms, while coalesced bulk reads were 293.4-294.7 ms
  versus 894.7-922.0 ms for `ReadRaw`. The fix copies each full
  uncached page run with one `ReadFile` straight into the buffer and
  then inserts those pages into `m_cache` in order, and loads an
  uncached partial boundary page whole (4 KB) into `m_cache` before
  copying the requested slice, matching `ReadRaw`'s cached pages and
  LRU order. A 32 KB scratch-chunk variant also restored cache parity
  (small misses 30,955-31,058) but measured 498.7-534.5 ms bulk
  against 471.6-475.7 ms for the direct version, so it was dropped.
  With the fix (`fastfix1`/`fastfix2`) small-read misses were
  30,973-30,979 and small-read time 336.0-345.9 ms; bulk reads were
  471.6-475.7 ms, keeping the combined small + coalesced time at
  811.7-817.5 ms versus 1,221.2-1,247.1 ms baseline and 669.9-690.1 ms
  for the regression version.
- **Unit tests:** clean dx11 build after removing the temporary
  instrumentation: `D3D11RendererTest`, `D3D11StateTest` and
  `D3D11EffectsTest` all exited 0 (EffectsTest 26 cases, 0 failures);
  `git diff --check` and `check_reinvention.py` clean.
- **In-world check:** clean dx11 build `78D6602F...` and rebuilt
  `GFXFileManager.dll` `8D122CA2...` route `round25cachefix_dx11d`
  visited spawn Jangan, Hotan, Constantinople, Samarkand, Niya Remains,
  Lake Forest pavilion and back to Jangan; all route markers and final
  captures gold 707 (one Samarkand capture caught a transient loading
  frame, gold 0, and was retaken to gold 707), `/GetCurPos` captures
  taken at each stop, with no new dump and no `dx11_shader_errors.log`.
  Clean dx9
  build `1E7309CE...` and rebuilt DLL `78E71287...` route
  `round25cachefix_dx9` repeated the same stops with all captures gold
  707 and no retries. Installed client restored and hash-checked after
  both routes: exe `DF286212...`, DLL `1097CE40...`.
- **Fix `3ce01805` (dx11 P8 DDS decoding):** `t_dhorse2_03.ddj` and
  `t_dhorse3_03.ddj` are valid 8-bit palette-indexed DDS records
  (`DDPF_PALETTEINDEXED8`, flag 0x20, 8 bpp, 256x256, 9 mips, 1024-byte
  palette, 88,533-byte DDS / 88,553-byte entry). `CreateFromDDS` handled
  only FOURCC, V8U8 and RGB(A) flags, so P8 fell through with
  `D3DFMT_UNKNOWN`, `MapFormat` returned NULL and the loader reported
  `async 0` even after the `SDDJRecord::nSize` fix. The palette path maps
  P8 to `X8R8G8B8`, requires the 1024-byte RGBA palette after the 128-byte
  header, expands every entry to `0xff000000 | R<<16 | G<<8 | B` (ignoring
  the palette alpha byte, as D3DX does), decodes stored mip levels with
  the same palette, and handles single-level `fullMipChain` through the
  existing CPU/GPU mip generation path (the NPOT stretch conversion
  clears the palette flag once it expands to 32-bit). Unit tests in
  `D3D11StateTest.cpp` cover stored mips, top/mip palette expansion,
  truncated palette and payload rejection, and single-level P8 with
  `allowGpuMips=false`. Standalone tests after removing the temporary
  logger: `D3D11RendererTest`, `D3D11StateTest` and `D3D11EffectsTest`
  all exited 0 (EffectsTest 26 cases, 0 failures); `git diff --check`
  clean. A standalone `P8ActualProbe.exe` decoded both actual records:
  `w=256 h=256 levels=9 format=22 dxgi=88 row0[0]=ff4e413f
  row0[1]=ff4e413f failures=0`. In-world verification with temporary
  dx11-only `OPENVSRO_DX11_DDJ_LOG` instrumentation (removed before
  commit) and temporary character state restored afterwards: after
  equipping `ITEM_CH_M_TRADE_SUIT_TRADER_01` (46557) in job-suit slot 8,
  using `ITEM_COS_T_DHORSE2` logged
  `async 1 prim\mtrl\cos\cart\t_dhorse2_03.ddj fmt=22 levels=9`; the
  mounted cart rendered and arrow-key riding moved the HUD position from
  `X:6432 Y:1094` to `X:6425 Y:1089`. PgUp -> Yes destroyed it and
  deleted `_CharCOS`/`_InvCOS`. Using `ITEM_COS_T_DHORSE3` logged
  `async 1 prim\mtrl\cos\cart\t_dhorse3_03.ddj fmt=22 levels=9`; the
  white horse cart rendered and moved from `X:6424 Y:1098` to
  `X:6423 Y:1060`, then PgUp -> Yes destroyed it and cleared the COS
  rows. Character level/job/inventory/free-item/COS state and
  `_CharTrijobSafeTrade` were restored to baseline, backup tables dropped
  and the test-generated server dump removed. Clean dx11 build
  `CEAFDD43...` with DLL `8D122CA2...` route `p8vdx11` visited spawn
  Jangan, Hotan, Constantinople, Samarkand, Niya Remains, Lake Forest
  pavilion and back to Jangan; all markers gold 707 (one transient
  `jangan_return` gold 0 retried to 707), `/GetCurPos` captured at each
  stop, with no new dump and no `dx11_shader_errors.log`. Clean dx9
  build `DB0179E1...` with DLL `78E71287...` route `p8vdx9` repeated the
  same stops with all captures gold 707 and no retries. Installed client
  restored and hash-checked after both routes: exe `DF286212...`, DLL
  `1097CE40...`.
- **Optimization (native R5G6B5 DDS):** profiling the fixed route found
  163 single-level R5G6B5 (`D3DFMT_R5G6B5`, 5/6/5 RGB masks, no alpha)
  interface/loading loads, all `flag=0`; PK2 probing found 224 such DDJ
  in `Data.pk2` (dungeon lightmaps) and 383 in `Media.pk2`. The old
  detector fell through to `X8R8G8B8` with `convertBytes=2`, expanding
  the texels to 32 bits and uploading through create-NULL plus
  `UpdateSubresource`. `CD3D11Texture.cpp` now maps `D3DFMT_R5G6B5` to
  `DXGI_FORMAT_B5G6R5_UNORM` (`blockBytes=2`) and recognizes `bits=16`,
  masks `0xf800/0x07e0/0x001f`, alpha mask 0. Non-generating loads use
  the native format and direct `CreateTexture2D` initial data; a
  single-level 2D R5G6B5 image that needs `fullMipChain` still expands
  to `X8R8G8B8` with generated mips because `B5G6R5_UNORM` has no
  `D3D11_FORMAT_SUPPORT_MIP_AUTOGEN` on the test adapter. On the same
  route with the temporary dx11-only profiler (removed before commit)
  the 163 loads were 217.35 -> 23.04 ms total; create 14.64 -> 21.89 ms
  (now including the direct initial upload), upload 201.45 -> 0.01 ms,
  decode 0.08 -> 0.04 ms. On the 161 paths common to both runs the drop
  was 205.53 -> 21.82 ms (the other two were loading-screen images
  swapped by route timing: `loading_europe_2`/`start_loading_09` before
  versus `loading_europe_1`/`start_loading_08` after). Unit tests:
  `D3D11StateTest` checks the native format and level desc, 16-bit pitch
  and raw texels, sampled 5/6/5 rounding, an Unlock edit and the
  `fullMipChain` `X8R8G8B8` 2-level fallback; `D3D11RendererTest` adds
  R5G6B5 to packed-16 DDJ verification and the create/lock/sample
  cases; `D3D11EffectsTest` stays 26/26. All three tests exited 0 after
  removing instrumentation; `git diff --check` and
  `check_reinvention.py` clean. Clean dx11 build `6B0E5C2D...` and DLL
  `8D122CA2...` route `r5vdx11` visited spawn Jangan, Hotan,
  Constantinople, Samarkand, Niya Remains, Lake Forest pavilion and back
  to Jangan; all captures gold 707 (one transient `constantinople_pos`
  capture retried from 0 to 707), no new dump and no
  `dx11_shader_errors.log`. Clean dx9 build `040DC917...` and DLL
  `78E71287...` route `r5vdx9` completed the same stops with all
  captures gold 707 and no retries, no new dump. Installed client
  restored and verified after both routes: exe `DF286212...`, DLL
  `1097CE40...`; temporary DB backup tables restored and dropped.
- **Optimization (skip dx11 D3DX image info):** both DDJ loaders
  (`DDJTexture.cpp` main thread, `CTextureLoadingManager.cpp` worker)
  called `D3DXGetImageInfoFromFileInMemory` before the dx11
  `CD3D11Texture::CreateFromDDS` path even though its
  `D3DXIMAGE_INFO` was used only by the dx9 creators and the failure
  diagnostic. On dx11 the `<d3dx9.h>` include and the whole D3DX
  info/create branch are now compiled out, and `CreateFromDDS`
  validates the header directly; the worker still logs
  `DDJCreateTextureHForMThread Error` when creation fails. The dx9
  branch is unchanged. The earlier fixed-route profile `ddsprof1`
  attributed 48.722 ms to the main-thread `D3DXGetImageInfoFromFileInMemory`
  phase over 8,792 calls (plus about 0.5 ms at the same per-call rate
  over 100 worker calls). A repeat route with temporary dx11-only
  instrumentation (removed before commit) recorded 8,763 main STR
  calls and 96 worker calls, all successful, with `d3dx=0` on every
  main call (the call counts differ slightly from the earlier run by
  route timing). Clean build standalone tests: `D3D11RendererTest`,
  `D3D11StateTest` and `D3D11EffectsTest` all exited 0 (EffectsTest
  26/26); `git diff --check` and `check_reinvention.py` clean. Clean
  dx11 build `98F4873F...` and DLL `8D122CA2...` route `d3dxvdx11`
  visited spawn Jangan, Hotan, Constantinople, Samarkand, Niya Remains,
  Lake Forest pavilion and back to Jangan; all captures gold 707 (one
  transient `jangan_return_pos` capture retried from 0 to 707), no new
  dump and no `dx11_shader_errors.log`. Clean dx9 build `3106A17E...`
  and DLL `78E71287...` route `d3dxvdx9` completed the same stops with
  all captures gold 707 and no retries, no new dump. Installed client
  restored and verified after both routes: exe `DF286212...`, DLL
  `1097CE40...`; temporary DB backup tables restored and dropped.
- **Optimization (dx11 bounded CPU DDJ payload cache):** new
  `DDJPayloadCache.h/.cpp` (added to `CL_RENDERER` only for dx11) caches
  compressed DDJ records (`nSize` normalized to the bytes actually read,
  `dwResourceType`, DDS bytes) by `(IFileManager*, path, ddj offset)`.
  Lookups run before the loader opens the pack and copy the record into
  the caller's existing scratch buffer, followed by a fresh
  `CD3D11Texture::CreateFromDDS` call per load; GPU textures, mip chains
  and scratch buffers are not shared. The main-thread
  `LoadJmxDdjTextureFromFileSystem` path uses `g_pDDJScratchBuffer`; the
  worker `CTextureLoadingManager::OpenAndCreateRuntimeTexture` path grows
  its scratch to `MaxEntryBytes()` before a lookup and applies `SetLOD`
  on a hit. Entries are inserted only after successful texture creation,
  replaced in place, evicted LRU, capped at 256 KiB per record and
  128 MiB committed, and accounted with `_msize` on owned `malloc`
  payload blocks. A payload stored in `std::vector` data cannot be
  measured with `_msize`: MSVC 14.52 aligns blocks >= 4 KiB and stores
  an interior pointer, and the probe exited `0xC0000374`; the large
  payload test failed the same way before the malloc-backed `Entry`
  fix. The cache is a process-lifetime singleton because the loader
  worker stops during static destruction. Access is serialized by one
  critical section. Profiling was temporary env-gated dx11 code,
  removed before commit.
- **Cache profiling (interleaved fixed routes, temporary instrumentation):**
  MAIN/WORK total ms and hits: off1 9,972 calls 3,737.93 / 99 calls
  122.54 (cold, 0 / 0 hits); on2 10,022 calls 3,413.19 / 96 calls
  116.01 (2,138 / 3 hits); off2 9,974 calls 1,734.62 / 100 calls 54.35;
  on3 9,973 calls 1,689.20 / 96 calls 55.44 (2,089 / 3 hits); off3
  10,020 calls 1,651.51 / 103 calls 58.94; on4 9,991 calls 1,871.59 /
  98 calls 56.76 (2,107 / 3 hits). Final on4 stats: 2,110 hits, 7,979
  misses, 6,343 inserts, 669 evictions, 113 rejections, 5,674 entries,
  134,101,222 of 134,217,728 committed bytes. On that route 4,952 of
  6,436 unique paths were never repeated, so warm cache-on totals
  (1,689-1,872 ms) did not beat warm cache-off totals (1,652-1,735 ms);
  median hit (~0.13-0.15 ms) was about equal to a warm miss, while the
  first cold-ish run measured 0.37 ms median miss versus 0.15 ms hit.
- **Cache tests and clean routes:** standalone `DDJPayloadCacheTest`
  (basic keys, offsets, replacement, copy/move ownership, LRU, budget
  and cap rejection, large 64 KiB + 17 payload, 4-thread access) passed
  with default flags and with `/MT /std:c++20 /D_ITERATOR_DEBUG_LEVEL=1
  /DBS_SHARED_STL`; `D3D11RendererTest`, `D3D11StateTest` and
  `D3D11EffectsTest` exited 0 (EffectsTest 26/26). Clean dx11 build
  `8EC1AD2D...` (DLL `8D122CA2...`) route `ddjc_final_dx11` visited
  spawn Jangan, Hotan, Constantinople, Samarkand, Niya Remains, Lake
  Forest pavilion and back; all saved captures gold 707 (transient
  retries on constantinople, samarkand_pos and niya_remains from 0 to
  707), no new dump and no `dx11_shader_errors.log`. An initial clean
  route (`ddjc_clean_dx11`) stalled on a terrain-only loading frame after
  the probe mistook it for the world HUD; a repeat with the old script
  (`ddjc_clean2_dx11`) completed all stops, and the validation script
  now also requires the bottom HUD's dark pixels before accepting a
  capture (`ddjc_final_dx11`). Clean dx9 build `09B788E9...` (DLL
  `78E71287...`) route `ddjc_final_dx9` completed the same stops with
  all 13 captures gold 707 and no retries; the dx9 binary contains no
  `DDJPayloadCache`, `GetDDJPayloadCache` or `OPENVSRO_DDJ` strings.
  `git diff --check` and `check_reinvention.py` clean; installed client
  restored and verified `DF286212...` / `1097CE40...`, DB restored to
  baseline and temporary backup tables dropped.
- **Optimization (dx11 LOD full-list buffer skip):** the dx11
  `CPrimMesh::BuildLodIndices` / `BuildSkinnedLodIndices` paths filled
  `m_wideVec[0]` with the full triangle list and built each coarser
  level with `out.resize(3 * remainingTris)` (zero-fill) plus either a
  `memcpy` of the full list (when the collapse cut is past the vertex
  list, notably `m_field7C == 0`) or a collapse walk. Full-list levels
  are now left empty: `MeshDataBlock::BuildFaceDataAndLods` already
  copies the previous remapped level when `m_wideVec[nLod]` is empty, and
  `CRTGeometry::BuildMaterialCoverage` derives the count for an empty
  full-list level through the new dx11-only
  `CPrimMesh::LodLevelIsBaseTriangleList` (level 0 always; coarser levels
  when `m_field7C == 0` and the collapse scan is empty, guarded by
  `VertexCount() >=` the active vertex-list size so stale vectors keep
  the old behavior). Both 44- and 52-byte vertex paths are covered; the
  dx9 branches are unchanged.
- **LOD profiling (temporary dx11-only timers, removed before commit):**
  on the same warm fixed route, baselines `lod_base2` / `lod_base3`
  measured 34.596 / 36.652 ms total (44-byte 4,478 / 4,507 calls,
  976,052 / 978,292 tris: `lod0` 5.523 / 4.539, copy 9.445 / 9.683,
  walk 15.050 / 18.129; 52-byte 1,123 / 1,125 calls, 164,187 / 164,209
  tris: `lod0` 0.979 / 0.936, copy 2.112 / 1.998, walk 1.487 / 1.367;
  15.97 MB copied in `lod_base2`). Skipping only the 44-byte full-list
  levels measured 22.462 / 22.587 ms (`lod_cand1` / `lod_cand2`); with
  the same skip on the skinned 52-byte path (`lod_final1` / `lod_final2`)
  totals were 20.381 / 18.333 ms (44-byte 18.447 / 16.459, 52-byte 1.934
  / 1.874; 4,553 / 1,079 and 4,475 / 1,093 calls), 16.271 ms below
  `lod_base3` and 16.263 ms below `lod_base2` respectively (mean 35.62 ->
  19.36 ms, -45.7%). A temporary equivalence probe (`lod_equiv_probe.cpp`,
  12,000 cases, 60,000 levels, 120,000 coverage counts: 10,285 normal,
  1,715 stale vertex-count, 607 empty-triangle and 1,151 negative-corner
  cases) found the old and new remapped LOD arrays and coverage counts
  identical in all cases.
- **LOD tests and clean routes:** after removing `Dx11MeshProf.h` and all
  temporary instrumentation, `D3D11RendererTest`, `D3D11StateTest` and
  `D3D11EffectsTest` exited 0 (EffectsTest 26/26); `git diff --check`
  and `check_reinvention.py` (the three changed files) clean. Clean dx11
  build `88672209...` with DLL `8D122CA2...` route `lod_clean_dx11`
  visited spawn Jangan, Hotan, Constantinople, Samarkand, Niya Remains,
  Lake Forest pavilion and back to Jangan; all 13 saved captures gold
  707 (one transient `samarkand_pos` retry 0 -> 707), no new dump and no
  `dx11_shader_errors.log`. Clean dx9 build `723C7477...` with DLL
  `78E71287...` route `lod_clean_dx9` repeated the same stops with all 13
  captures gold 707 and no retries, no new dump. Installed client
  restored and hash-checked after both routes: exe `DF286212...`, DLL
  `1097CE40...`; DB restored to baseline and temporary `_mh1bak_*`
  backup tables dropped (0 remaining).
- **Optimization (dx11 vertex vector read):** the dx11
  `CPrimMesh::ReadMeshData` 44- and 52-byte vertex branches prefilled the
  whole vector with `resize(vertexCount, fill)` and then overwrote it with
  `ar.ReadRaw`; full reads now use `resize(vertexCount)` and the new
  dx11-only `FillShortVertexReadTail` restores the exact old fill bytes on
  a short read (only bytes past the returned count, and only elements
  appended by this call: the saved `oldCount` keeps existing-element bytes
  identical to the old fill-on-grow behavior). The 44-byte branch still
  runs the recovered `Elem44` constructor; the 80-byte branch and the dx9
  branches are unchanged.
- **Vertex read profiling (temporary dx11-only timers, removed before
  commit):** earlier baseline `mesh_base2` measured 44-byte resize/fill
  36.624 ms / 4,651 calls / 1,699,702 verts (reserve 12.403, read 60.067)
  and 52-byte resize/fill 7.856 ms / 1,092 calls / 321,196 verts (3.704,
  17.111). Three interleaved pairs (`vr_base1` / `vr_cand1`,
  `vr_base2` / `vr_cand2`, `vr_base3` / `vr_cand3`; 44-byte 4,551-4,669
  calls, 52-byte 1,125 calls / 325,985 verts each) measured 44-byte
  resize/fill baseline 34.520-39.476 ms (mean 37.080) vs candidate
  25.580-33.717 ms (mean 28.849), paired deltas -13.896 / -9.992 / -0.802
  ms; 52-byte baseline 7.214-7.309 ms (mean 7.274) vs candidate
  4.144-4.559 ms (mean 4.366), paired deltas -2.655 / -3.165 / -2.903 ms.
  Combined resize/fill pairs were -18.691 / -13.184 / -2.801 ms (mean
  60.816 -> 49.258 ms, -19.0%); combined fill alone mean 44.354 -> 33.216
  ms (-25.1%). Read time varied with OS file-cache state (first baseline
  read 126.884 + 74.714 ms cold vs 17.092 + 16.489 ms in candidate pair
  2), so route totals were not a stable measure of this change. A
  temporary equivalence probe (`vertex_read_equiv_probe.cpp`) compared
  the old and new paths byte for byte over 4,509 cases (Elem44 2,250,
  Elem52 2,259) with full and short reads at element boundaries, random
  offsets and prior vector sizes 0/1/3/11/40; all passed and a no-tail
  variant failed, confirming detection.
- **Vertex read tests and clean routes:** after removing temporary
  instrumentation, `D3D11RendererTest`, `D3D11StateTest` and
  `D3D11EffectsTest` exited 0 (EffectsTest 26/26); `git diff --check` and
  `check_reinvention.py` (changed file) clean. Clean dx11 build
  `D92D947C...` with DLL `8D122CA2...` route `vr_clean_dx11` visited spawn
  Jangan, Hotan, Constantinople, Samarkand, Niya Remains, Lake Forest
  pavilion and back to Jangan; all 13 saved captures gold 707 (one
  transient `niya_remains` HUD-readiness retry, both shots 707), no new
  dump and no `dx11_shader_errors.log`. Clean dx9 build `81A1A496...`
  with DLL `78E71287...` route `vr_clean_dx9` repeated the same stops with
  all 13 captures gold 707 and no retries, no new dump. Installed client
  restored and hash-checked after both routes: exe `DF286212...`, DLL
  `1097CE40...`; DB restored to baseline and temporary `_mh1bak_*`
  backup tables dropped (0 remaining).
- **Phase 2 profile refresh (2027-01-02, temporary dx11-only
  `Dx11Phase2Prof.h` timers, removed before commit):** the fixed route
  (spawn Jangan, Hotan, Constantinople, Samarkand, Niya Remains, Lake
  Forest pavilion, `/GoTown`) ran twice with the built dx11
  `GFXFileManager.dll` `8D122CA2...` (unchanged by profiling) and
  instrumented dx11 clients `0D6261FE...` (`p2a`) and
  `3F45E3D3...` (`p2b`). Each run logged 19 `P2AREA` deltas after login
  plus a `P2PRE` startup row (158 pre-area DDS calls, 46.6 / 52.1 ms; 29
  pre-area mesh loads, 1.3 / 1.0 ms). All 13 final captures were gold
  707 in each run (transient retries included one 0-before-707 shot per
  run: `lake_pavilion_pos` in `p2a`, `constantinople` in `p2b`), with
  no new dump and no `dx11_shader_errors.log`. Installed client was
  restored to exe `DF286212...` / DLL `1097CE40...`; character row was
  restored to the DB baseline (position and `LastLogout`; inventory,
  items and stats unchanged; 0 `_mh1bak_*` tables). `P2AREA` rows are
  deltas between `PrepareRegionArea` completions, so they include work
  between areas; timers nest (LDJ contains DDS and stream reads, mesh
  build contains the texture acquire, `BuildRenderBuffers` contains
  batch/convert/fill phases). All numbers below are post-login route
  totals, A / B:
  - **Texture pipeline:** `LoadJmxDdjTextureFromFileSystem` 1,725.4 /
    1,647.2 ms over 9,683 / 9,644 calls (cache hits 2,077 / 2,038;
    misses 7,606 both), plus worker batches 76.7 / 77.2 ms / 96 loads
    (3 hits, 93 misses). `CreateFromDDS` was 1,384.7 / 1,336.2 ms,
    8,689 / 8,651 calls, 356.7 / 355.4 MB input: GPU create 830.6 /
    774.8 ms (60.0% / 58.0%), `UpdateSubresource` 275.3 / 289.7 ms /
    1,819 calls / 362.6 MB (19.9% / 21.7%), decode 179.0 / 171.7 ms /
    1,656 calls / 87.68M px (12.9% / 12.8%), SRV 46.8 / 43.2, GPU mips
    15.0 / 16.9 ms (1,680), CPU half 8.9 / 11.4, single NPOT path 3.5 /
    2.7 (stretch 3.2 / 2.5), remaining header/palette/loop ~25.7 ms
    both. Direct create-with-data was 6,994 / 6,956 calls / 290.2 /
    288.9 MB (80.5% / 80.4% of calls); 1,695 calls were non-direct both
    runs (1,680 GPU-mip calls plus 15 CPU-built chains supplying the
    other 139 `UpdateSubresource` calls). Outside `CreateFromDDS`:
    archive stream reads 202.9 / 195.6 ms / 6,609 / 6,610 calls / 274.2
    / 274.3 MB, open 45.2 / 41.7 ms, header 39.9 / 36.6 ms, cache lookup
    32.9 / 34.2 ms.
  - **Static buffers:** `CD3D11Buffer::Realize` was 490.8 / 482.8 ms
    (`CreateBuffer` 487.7 / 479.6) over 5,325 / 5,310 calls / 51.1 /
    51.0 MB in the inter-area deltas (rows 11-19, first binds after
    teleports). Staging churn: 29,403 / 29,375 static creates (28.1 /
    26.5 ms) and 24,794 / 24,763 releases (21.0 / 28.6 ms);
    `AllocStaticBytes` 22,156 / 22,123 pool hits (4.3 / 4.0 ms, 148.0 /
    147.8 MB) vs 7,247 / 7,252 misses (16.7 / 15.9 ms, 105.0 / 104.3 MB
    incl. 272-275 big); `FreeStaticBytes` 24,159-24,187 cached vs
    604-607 uncached (uncached 3.8 / 12.7 ms variance); staging cache
    peak 33,554,432 B; static lock 0.9 / 1.1 ms, unlock 21.9 / 8.8 ms
    (156 / 175 uploads, 19.3 / 6.3 ms; 32,078-32,130 no-ops before
    realize).
  - **Mesh load:** `CPrimMesh::OnQueryName` 575.2 / 543.4 ms over 5,753
    / 5,700 calls, of which 301.0 / 282.6 ms is nested
    `EnsureVertexBuffer` texture acquire (`AcquirePrimitive(4, ...)`,
    1,125 calls both), leaving 274.2 / 260.9 ms pure mesh load: open
    35.5 / 34.3, header 58.7 / 56.8, `ReadMeshData` 152.9 / 145.2
    (vertex read 128.8 / 122.8: 44-byte read 59.0 / 56.3 ms over 4,628
    / 4,575 calls / 1.70M / 1.67M verts / 74.8 / 73.6 MB; 52-byte read
    17.2 / 17.3 ms over 1,125 calls / 325,985 verts / 17.0 MB; reserve
    15.8 / 14.5 + fill 33.2 / 31.2; skin 3.1 / 2.8; triangles 12.7 /
    11.8; cloth 1.1 / 1.0), nav 0.1-0.2, close 1.8 / 1.6, build outside
    texture acquire 20.3 / 18.5 (LOD 17.3 / 15.4, skinned LOD 1.9 / 1.9,
    cloth 0.2 / 0.3); the listed parts leave ~4.4-4.9 ms base overhead.
  - **Render-buffer build:** `BuildRenderBuffers` 151.0 / 144.4 ms over
    13,515 / 13,509 calls but 1,450 / 1,441 real builds (29 pre-area):
    mesh batches 93.7 / 88.1 (loop/AddMesh 62.4 / 59.2), lightmap
    batches 24.3 / 23.0, index buffers 14.0 / 14.7, batch teardown 13.6
    / 13.0. `AddMesh` 72.9 / 68.9 includes `BuildFaceDataAndLods` 60.9 /
    57.5: LOD remap 36.3 / 34.6 ms for only 144 calls (~250 us/call),
    non-LOD convert 17.8 / 16.6 ms over 5,565 / 5,512 calls. Vertex
    fills: template 7.6 / 7.7 ms (305 calls, 380,283 verts, 15.2 MB),
    direct 29.9 / 27.4 ms (975 / 966 calls, 52.8 / 52.0 MB), copy phase
    30.3 / 27.9 ms.
  - **Refreshed ranked Phase 2 targets:** (1) texture create/upload/
    decode (1.34-1.38 s per route; GPU create and `UpdateSubresource`
    dominate, with 1,680 GPU-mip and 1,695 non-direct calls); (2)
    static-buffer GPU realization (483-491 ms) plus staging churn
    (combined create/release/lock/unlock 65-72 ms; cache at its 32 MiB
    cap with 604-607 uncached frees); (3) pure mesh load 261-274 ms
    (open+header 91-94, `ReadMeshData` 145-153, vertex read 123-129);
    (4) `BuildRenderBuffers` 144-151 ms, concentrated in the 144-call
    LOD remap (34.6-36.3 ms) and direct vertex fill (27-30 ms).
  - **Cleanup validation:** after removing `Dx11Phase2Prof.h` and all
    temporary timers, clean dx11 rebuild `A12DDB22...` (DLL
    `8D122CA2...`, no `P2AREA`/`P2PRE` string) and standalone
    renderer-test rebuilds passed `D3D11RendererTest`, `D3D11StateTest`,
    `D3D11EffectsTest` (26/26) and `DDJPayloadCacheTest`; no production
    source changed.
- **Loader/render thread-safety audit (2027-01-02, read-only):** full map
  and scoped plan in `docs/D3D11_THREAD_SAFETY_AUDIT.md`. Threads: main,
  texture loading worker (`CTextureLoadingManager.cpp:35`), FTP download
  worker (`AsyncTextureList.cpp:147`), music thread (no renderer state).
  Confirmed gaps: (1) worker DDJ cache-miss path calls
  `CreateTextureFromDDJStream` through the global 4 MiB
  `g_pDDJScratchBuffer` (`CTextureLoadingManager.cpp:456, 468`,
  `DDJTexture.cpp:37-64`), racing main sync DDJ loads (`SBlockCache.cpp:387`,
  `SWorld.cpp:232, 6566`, `CGame.cpp:797, 804`, `CNIFWorldMap.cpp:3287`,
  `EFGlobal.cpp:58`); (2) `CGame::Shutdown` releases loader packs
  (`CGame.cpp:446-459`) and engine/device (`:480-481`) before
  `~CTextureLoadingManager` joins the worker, with no device epoch or
  in-flight pinning; (3) `CTextureRuntime::SetLoadedTexture`/`ResetTexture`
  publish/reset interleavings can leak textures or leave `TEX_READY` with
  no texture, and `ClearQueuedTextures` leaves dropped loads stuck in
  `TEX_LOADING` (`CGame.cpp:587, 648`); (4) `CD3D11Texture::SetLOD`/`View`/
  `Lock`/`Unlock` mutate per-texture fields without locks, safe only by
  strict pre-publish ownership; (5) FTP thread is never joined and reads
  `g_RStateMgr.m_pDevice` unpinned; (6) async scene textures are blocked by
  `CPrimTexture` metadata not refreshed (`CPrimTexture.cpp:86-109`),
  `CRTGeometry::BuildRuntimeGeometry` latching `pTexture` once
  (`CRTGeometry.cpp:256-261`), and undefined null-texture fallback.
  Containers in this rebuild use MSVC `std::allocator` (CRT heap;
  `allocator_nonthread.h:17`, `targets.py:746`), so per-thread container
  allocation is safe; `CTextureCache`, `g_gfxStates`, `ResourceMgr` pools,
  `CAllocPool`/`CMemPool`, `SWorld`/`SBlockCache` state must stay on main.
  Scoped plan M1-M6: worker-owned DDJ scratch → shutdown/join before pack or
  device release → runtime state machine/cancellation → device epoch →
  scene texture readiness contract → incremental async enablement. Zero
  production edits in this audit.
- **Optimization (dx11 shared main-thread GPU textures):**
  `CD3D11Texture::CreateFromDDS` takes an optional
  `CD3D11TextureShareKey` (`IFileManager*` owner, archive path, DDJ offset)
  and returns a cache hit when the same record is loaded again. The
  main-thread `LoadJmxDdjTextureFromFileSystem` payload-cache-hit and
  stream paths pass a key; `CreateTextureFromDDJStream` and the worker
  `CTextureLoadingManager` path stay uncached (thread-safety audit
  M1-M5). The process-lifetime cache has a 128 MiB committed budget and
  128 KiB maximum entry, a transparent `std::map` key comparison (no
  temporary string per lookup), an intrusive LRU list, and one critical
  section. Keys include the `ID3D11Device*`, owner, path, offset and
  `fullMipChain`/`allowGpuMips` flags. Wrappers keep per-wrapper SRVs so
  `SetLOD` stays independent; `Lock`/`Unlock` copies to a private texture
  (`DetachShared`) before writing; `GfxDevice::DestroyDevice` clears the
  cache. A 64 MiB / 256 KiB prototype thrashed (712 hits, 6,151 evictions,
  ~55 ms unaccounted overhead); the 128 MiB / 128 KiB policy simulated a
  110.8-112.6 MiB route working set with zero evictions.
- **Shared-texture profiling (interleaved fixed routes, temporary
  dx11-only instrumentation, removed before commit):** baseline `a1`
  1,494.5 ms / `a2` 1,413.2 ms vs candidate `c2` 1,216.3 ms / `c3`
  1,229.3 ms (one truncated call line skipped); mean 1,453.9 -> 1,222.8 ms
  (~231 ms, ~15.9%). Candidate hits 1,766 / 1,782 in 5.7 / 5.5 ms,
  cutting `CreateFromDDS` DIRECT calls from 6,992 / 6,990 to 5,666 /
  5,667 and GPU_MIP from 1,776 to 1,332; worker paths unchanged (81
  DIRECT, 15-19 CPU_CHAIN). Gross simulated repeat-hit savings ~253 ms
  minus ~28 ms cache overhead (candidate unaccounted ~28 ms vs baseline
  ~2 ms).
- **Shared-texture tests and clean routes:** `D3D11StateTest`
  `CheckSharedTextures` covers shared identity, distinct path/offset/
  flags, copy-on-write detach in both directions, cache clear with live
  wrappers, over-cap non-sharing and per-wrapper `SetLOD`; a temporary
  standalone eviction harness (2,048 x 64 KiB entries + 1, LRU touch)
  passed. Standalone `D3D11StateTest`, `D3D11RendererTest`,
  `D3D11EffectsTest` (26/26) and `DDJPayloadCacheTest` passed. Clean dx11
  build `2B3255C8...` (DLL `8D122CA2...`) route `texfin2_11` visited all
  stops with 13 final captures gold 707 (retries on constantinople_pos
  and samarkand_pos) and no new dump or `dx11_shader_errors.log`; clean
  dx9 build `CA08414A...` (DLL `78E71287...`) route `texfin2_9` completed
  the same stops with all 13 gold 707 and no retries. Installed client
  restored and verified `DF286212...` / `1097CE40...`; DB restored to
  baseline and temporary backup tables dropped. `git diff --check` and
  `check_reinvention.py` clean.
- **Superseded Phase 2 targets (round-19/25 measurements, kept for
  history; see the 2027-01-02 refresh above):** route DDS path
  round-19 split was `CreateFromDDS` 639.64 ms / 2,447 calls (create
  297.07 incl. 1,572 direct uploads, 875 GPU-mip top-level uploads
  169.78 ms / 250,937,344 bytes, DXT decode 141.31 ms / 863 decodes /
  62.0M px, SRV 15.92, `GenerateMips` 8.14, scratch/parse gap 7.42);
  round 24 `b858dbfa` cut decode 21.9% on its own route, leaving
  create/upload/SRV/`GenerateMips` and archive record reads 676.47 ms in
  the earlier split; mesh payload is mostly the shared `GFXFileManager.dll`
  read path
  (`meshprof20f`: `pm hdr` 34.70 ms with read 32.79; `pm data` 122.48 ms
  with dll 82.19 / 48.3 MB, jar 83.62, own 1.45; `.d resAdd` 17.77 ms /
  395, split in round 21 at 23.63 ms / 397 instrumented with `tCreate`
  13.29 and `tFx` 7.79; on that route `963d14cf` cut `.d` conversion
  from mean 4.64 to 3.11 ms, leaving vertex-buffer fill 2.6-3.0, index
  buffers 0.8-1.0, batch free 0.8-0.9 and the `tFx` palette/modifier
  initialization as the remaining parts of `.d` build); `ensure` 135.63
  ms / 466 on the round-19 DDS path (remaining client-owned DDS cost after
  round 24);
  `LoadCompoundArchive` `.d` loads (`545A` 162.83 ms /
  16); object `BuildRenderBuffers` remaining: plain `mesh` block-vector
  copy was removed on the direct path by `005416a8` (round 22
  direct-capable `BuildMeshBatches` mean 60.92 -> 38.41 ms, non-fill
  AddMesh work 39.02 -> 15.37 ms; staging fill itself unchanged at
  ~3.5 ms `.d` and ~18-20 ms `o`, page-fault dominated), `idx` 7.10 ms,
  skinned conversion and weighted remap still
  on the old path and the round-20 skinned loop 1.53 ms / 22,795 verts
  with weighted remap 2.27 ms / 30 calls; static-buffer copies now
  recycle small blocks (`0ebe01d5`: `C` + `R` + `L` mean 123.69 -> 86.86
  ms on the round-23 route; 7,335-7,404 / 507 new allocations and
  uncached frees per run remain, cache capped at 32 MB);
  `PrepareRegionArea` non-texture work (block reads, mesh
  reads, terrain atlas fill); round-25 `a65517d7` cut shared DLL bulk
  reads on the route (body reads -272 ms), `5b89a30c` fixed its
  small-read cache regression (+17 ms header); cell
  rasterize/acquire (~15 ms),
  steady render 3D ~46 ms and 2D ~13 ms per frame.
- **Optimization (dx11 static GPU buffer reuse):** realized non-dynamic
  `CD3D11Buffer` resources now come from a process-lifetime GPU pool keyed by
  `(ID3D11DeviceContext*, bindFlags, length)` with exact-length matching,
  entries up to 64 KiB, a 32 MiB committed cap, an intrusive LRU list and one
  critical section. Reuse uploads the full system-memory copy with
  `UpdateSubresource(buffer, 0, NULL, ...)`; dynamic buffers still release
  directly. `CD3D11Buffer::ClearGpuPool` releases pooled references from
  `GfxDevice::DestroyDevice`. Realized-buffer `Unlock` uploads the complete
  `m_bytes` copy instead of a boxed range (the copy is always current and the
  driver full-buffer upload is cheaper); `m_lockedOffset` is gone.
- **Static-buffer profiling (interleaved fixed routes, temporary dx11-only
  instrumentation removed before commit):** the microbenchmark showed
  `CreateBuffer`+`Release` ~50 us for 144-6936 B versus 0.4-3.0 us for
  `UpdateSubresource`. On the fixed route (spawn + 6 stops + `/GoTown`),
  baseline `bufp_b1`/`bufp_b2` realized `5,322`/`5,339` buffers in
  `456.1`/`472.6 ms` (`create` `454.6`/`471.0 ms`, ~85-88 us each); candidate
  `bufp_c1`/`bufp_c2` realized `5,350`/`5,309` in `300.6`/`295.6 ms`, with
  `2,611`/`2,583` pool hits in `31.2`/`30.7 ms` (~11.9 us each) and
  `2,739`/`2,726` misses (~96 us each). Mean realize time `464.4 -> 298.1 ms`
  (-166.3 ms, ~35.8%), while total route creates stayed `30,864-30,919`,
  staging pool peak stayed 32 MiB, GPU pool peaked at the 32 MiB cap and ended
  at ~16.6-16.8 MB; unlock uploads were 147-258 per run. All four profiling
  runs completed the route with gold 707 captures and restored hashes.
- **Static-buffer tests and clean routes:** `D3D11StateTest` adds
  `CheckStaticPartialUpload` (partial write on a realized buffer preserves
  bytes outside the locked range) and `CheckGpuBufferReuse` (same-kind/length
  resource reuse, full-content overwrite, no sharing with live buffers,
  vertex/index separation, `ClearGpuPool` with a live wrapper). Standalone
  `D3D11StateTest`, `D3D11RendererTest` and `D3D11EffectsTest` (26 cases, 0
  failures) passed. Clean dx11 build `70B7A272...` (DLL `8D122CA2...`
  unchanged) route `buf_clean_11` completed all 13 captures at gold 707 (one
  retry on `niya_remains`) with no new dump or `dx11_shader_errors.log`; clean
  dx9 build `CA08414A...` (DLL `78E71287...`, unchanged from Step 2) route
  `buf_clean_9` completed all 13 captures at gold 707 with no retries.
  Installed client restored and verified `DF286212...` / `1097CE40...`; DB
  restored to baseline (CharID 1, HP/MP 4323, level 77, inventory 109, items
  28) and `_mh1bak_*` backup tables dropped. `git diff --check` and
  `check_reinvention.py` clean.

## 8. Explicitly untouched

Phase 1 BSLib MemPool (`JMX_Library/EngineCommon/MemPool.h`, `CMemPool`/`CAllocPool`/
`CMemPoolManager`, E-16) was not read for editing and not modified; `git status` was clean before
and after discovery except this document. No source file was edited, no patch was applied, and the
IDA session used a temp copy of the exe (closed unsaved, E-11).

**STOP — awaiting approval before any Phase A work.**

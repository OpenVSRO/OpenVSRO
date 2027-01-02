# Loader / render thread-safety audit

Read-only audit at `f02e209f` (2027-01-02), before enabling async scene texture
loading or parallelizing scene preparation. No production file was edited for
this audit.

## Threads

| Thread | Entry point | What it touches |
| --- | --- | --- |
| Main / render | WinMain idle loop (`CGFXMainFrame`, `CD3DApplication::Run`, `CGame`) | All render state, scene/resource caches, geometry build, pack files (main FMs), synchronous DDJ loads, GPU draws and immediate-context state commands. |
| Texture loading worker | `TextureLoadingThreadProc` (`CTextureLoadingManager.cpp:35`), created in `CTextureLoadingManager::StartTextureLoadingWorker` (`:58`) | Snapshots queued loads, reads loader-pack FMs, creates DDS textures and SRVs, calls `SetLOD` before publishing (`OpenAndCreateRuntimeTexture` `:428-485`, `CTextureRuntime::SetLoadedTexture` `CTextureRuntime.cpp:90-95`), releases disposed textures (`ProcessTextureWorkBatch` `:291-292`). |
| FTP download worker | `AsyncTextureDownloadThread` (`AsyncTextureList.cpp:147`), created on first remote texture request (`:124-128`) | Reads `g_RStateMgr.m_pDevice` and creates/locks/uploads a texture through `gfx::CreateTextureFromBitmapFile` (`:200`), publishes through `CFTPRuntimeTexture` base runtime (`:201`). |
| Music playback | `CStreamingMusicPlayer` (`CreateThread` `CStreamingMusicPlayer.cpp:74`) | Audio buffers only; no renderer, loader or pack state. Excluded from the map. |

Only these threads exist in the client (`git grep CreateThread` under
`SilkroadOnline/Client`).

## Safety map

| Shared state | Access | Current protection | Verdict |
| --- | --- | --- | --- |
| `ID3D11Device` / immediate context | Every thread creates resources and uploads on the shared immediate context. Main also binds/draws state. | `CreateDevice` enables `ID3D10Multithread::SetMultithreadProtected(TRUE)` (`GfxDevice.cpp:47-54`) for the dx11 backend; dx9 creates its device with `D3DCREATE_MULTITHREADED` (`CD3DApplication.cpp:863`). | Context calls are serialized by the runtime. This does not protect per-object fields, game caches or lifetimes. |
| `CD3D11StateMgr` (`m_texture[]`, `m_layouts`, cached render/sampler states, RT/DS state) | Main thread only. `SetTexture` calls `texture->View()` → `Realize()` and `Assign` AddRef/Releases the old SRV (`CD3D11StateMgr.cpp:447-455, 979-987`). | None; single-thread ownership. | Keep main-only. Worker must never call `g_RStateMgr`/`g_gfxStates`. |
| `CD3D11Texture` object fields (`m_view`, `m_lod`, `m_texture`, `m_bits`, `m_locked`) | Created on worker or main. Worker calls `SetLOD` (recreates SRV, writes `m_view`/`m_lod`, `CD3D11Texture.cpp:913-941`) before publishing the pointer. Main calls `SetLOD`, `Lock`, `Unlock`, `Realize`/`View`. | None inside the class. Publish order currently keeps worker mutation before main visibility. | Not thread-safe as an object. Safe today only by strict "one owner at a time" discipline; any concurrent `SetLOD`/`View`/`Lock`/`Release` on one texture is a race. |
| `CTextureRuntime` (`m_nState`, `m_pTexture`, `m_pLoadedTexture`, request fields) | Main queues/resets/sets LOD; worker publishes. | Request fields under `m_cs`. `m_nState` is `volatile LONG` but read with plain `==` (`IsLoaded`/`IsLoading`, `CTextureRuntime.cpp:62-63`) while written with `InterlockedExchange`; `m_pTexture` is written plain in `ResetTexture`/sync loads; `GetTexture` lazily promotes `m_pLoadedTexture` (`:54-59`). | Partially synchronized. Race interleavings exist (see R3). |
| `CTextureLoadingManager` (`m_mapWork`, `m_setRegistry`, `m_pDevice`, `m_apFileManager[]`) | Queue/registry/work list shared by main and worker. `SetDevice`/`SetFileManagerByIndex` are called from `CGame` (`CGame.cpp:555, 910`). | `m_csWork` for work map (`:179-243, 274-289`), `m_csRegistry` for registry + publish recheck, and runtime `m_cs` during snapshots. Device and FM slots are interlocked pointer exchanges with no lifetime pinning. | Locks protect the containers but not the pointed-to device/FM lifetimes (R2, R4). |
| `g_pDDJScratchBuffer` (4 MiB, `CGlobalObj.cpp:69`, `CGlobalObj.h:30`) | Main sync loaders write/read it (`DDJTexture.cpp:37-64, 105-147`; also `SBlockCache.cpp:387`, `SWorld.cpp:232, 6566`, `CGame.cpp:797, 804`, `CNIFWorldMap.cpp:3287`, `EFGlobal.cpp:58`). Worker also uses it on payload-cache miss: `OpenAndCreateRuntimeTexture` calls `CreateTextureFromDDJStream` (`CTextureLoadingManager.cpp:456, 468`), which uses the global scratch. | None. The worker's own `m_pScratchBuffer` is only used for payload-cache `Copy`/`Insert` (`:434-436, 475-481`). | Live data race when the worker misses the cache while main does any sync DDJ load (R1). |
| `CDDJPayloadCache` | Main and worker `Copy`/`Insert`. | Internal `CRITICAL_SECTION` (`DDJPayloadCache.cpp:39, 49-57`), process-lifetime instance (`:293-301`), values copied into owned allocations. | Thread-safe container. Producer buffer safety still depends on R1 for the main global scratch; keys include the FM pointer so loader-pack and main-pack entries do not alias. |
| `CPrimTexture` cached surface metadata (`m_width`, `m_height`, `m_format`, `m_blockSize`, `m_mipLevels`) | Written in `OnQueryName` only when `m_runtime.GetTexture()` is non-null (`CPrimTexture.cpp:86-109`); `LoadFromParams` writes them on main. | None; main only. Async mode leaves them zero/default and never refreshes on completion. | Contract gap, not a data race. |
| `CPrimMtrl` / `CRTGeometry` texture binding | `CPrimMtrl::IsTextureReady` reads runtime `IsLoaded` (`CPrimMtrl.cpp:123-128`). Only `CCompoundObj::AreAllGeometryBuffersReady` calls it (UI icon paths). `CRTGeometry::BuildRuntimeGeometry` latches `material->GetTexture()` into `SCRTGeometryBatchElem::pTexture` once (`CRTGeometry.cpp:256-261`); `GetMaterialTexture` (`:350-368`) and `SCRTGeometryRangeElem::GetLightmapTexture` (`:700-705`) query the runtime per use. | None; main only. | Batch texture is a snapshot: a pending async load latches NULL permanently unless the batch is rebuilt. |
| `CTextureCache` (`m_mediaTextures`, `m_particleTextures`) | `Acquire`/`Release`/`DrainParked` and `CGame::LoadMediaTexture`/`LoadParticleTexture` (`CGame.cpp:795-820`). | None (`CTextureCache.h:51-57` uses pooled-looking `LMap`/`LList`, but in this rebuild those use `std::allocator` → CRT heap; container access itself is unlocked). All observed callers are main thread. | Main-only. Do not call from worker without a lock. |
| `CAllocPool` / `CMemPool` pools (meshes, materials, batches, region/block/LOD pools) | Main thread geometry/resource build and teardown. | Unlocked; `Grow`/`PushFree`/`FreeAll` mutate shared free lists (`AllocPool.cpp`). | Main-only; workers must not allocate or destroy scene objects. |
| `L*` containers and STL containers | Various, per instance. | Allocator calls are multithread-safe: `allocator_nonthread.h:17` aliases `std::allocator`, and the client build does not define `BS_CONTAINER_ALLOCATOR_HEADER` (`targets.py:746, 764-782`), so allocations go to the CRT heap. Container objects themselves are not thread-safe. | Separate container instances are safe to allocate on different threads; shared instances need a lock. `CPoolAlloc<false>`/`CPoolAlloc<true>` are not on the client's STL path in this rebuild. |
| Pack files (`IFileManager` / `CPFileManager`) | Main FMs (`m_pMediaFM`, `m_pMapFM`, `m_pDataFM`, `m_pMusicFM`, `m_pParticlesFM`) on main. Loader packs `m_apLoaderPackFM[0..4]` created separately for the loader (`CGame.cpp:890-912`) and used by worker I/O. | No locks inside `CPFileManager`/`CPageCache` (`m_openFiles`, `m_pages`/`m_lru`, `m_qwIoPos`, `m_cache`); one instance per thread is required. | Safe only while the loader packs stay worker-owned. Main releases them in `CGame::Shutdown` before the worker is joined (R2). |
| `CFTPRuntimeTexture` / `g_setAsyncTextures` / `g_asyncRequestQueue` | Main adds/erases/updates set and request timeouts (`AsyncTextureList.cpp:34-61, 135-144`); FTP thread pops and publishes. | Queue and `g_csDownloadThread` for queue handoff; `m_lRefCount` interlocked; `g_setAsyncTextures` and `g_strDownloadDir`/`g_strFtpUrl` unlocked. | FTP thread never touches the set, but thread lifetime and device lifetime are not synchronized (R5). |
| `SWorld` / `SBlockCache` / `SRegionCache` region & tile state | Main thread (visible prep, block/tile caches, `m_mapTileTextureRefs`, `m_apTerrainTexture[]`, visible slots, environment textures). `SBlockCache` tile loads call `LoadJmxDdjTextureFromFileSystem` synchronously on main (`SBlockCache.cpp:387-391`). | None; single-thread ownership. | Keep main-only. Shared render states are reset/restored only via `SWorld::OnDevice*` on main. |

## Concrete races and gaps

### R1 — Global DDJ scratch buffer is shared with the loading worker
`CTextureLoadingManager::OpenAndCreateRuntimeTexture` falls back to
`CreateTextureFromDDJStream` on a payload-cache miss (both the offset and the
JMXV path, `CTextureLoadingManager.cpp:448-470`). That function reads the DDJ
record into `g_pDDJScratchBuffer` (`DDJTexture.cpp:37-64`). Main thread calls
`LoadJmxDdjTextureFromFileSystem` (global scratch for copy and parse) from
terrain tile loading (`SBlockCache.cpp:387`), environment/water textures
(`SWorld.cpp:232, 6566`), media/particles (`CGame.cpp:797, 804`), world map
`CNIFWorldMap.cpp:3287` and effects (`EFGlobal.cpp:58`). Concurrent worker
miss + main sync load overwrites the record header/payload in either direction.
For main, the window also spans `CreateFromDDS` and the following cache
`Insert` (`DDJTexture.cpp:116-144`), so the payload cache can be fed a corrupted
record. The worker's `m_pScratchBuffer` does not cover this path.

### R2 — Shutdown destroys FMs and the device before the worker is joined
`CGame::Shutdown` releases the six main FMs and every loader pack
(`CGame.cpp:446-459`), then calls `ReleaseEngineDC()` and
`CGFXMainFrame::Shutdown()` (`:480-481`). The loader worker is only stopped and
waited for in `~CTextureLoadingManager` (`CTextureLoadingManager.cpp:89-114`),
which runs later as a `CGame` member destructor (`CGame.h:257`). Between those
points the worker can still hold raw `pReq->pFileManager` and snapshot `pDev`
(`ProcessTextureWorkBatch` `:296`, `OpenAndCreateRuntimeTexture` `:448-471`)
and dereference freed pack objects or a destroyed device. `SetFileManagerByIndex`
only exchanges the new pointer; it does not retire or wait for in-flight work.
The same absence of a pause/drain barrier applies to `SetDevice` and dx11
`DestroyDevice`/`ResetDevice` (`GfxDevice.cpp:68-84`).

### R3 — Runtime publish/reset state machine
`SetLoadedTexture` stores `m_pLoadedTexture` then `TEX_READY` without taking
`m_cs` (`CTextureRuntime.cpp:90-95`). `ResetTexture` reads `GetTexture()` (which
can lazily promote the worker's pointer), queues disposal, clears `m_pTexture`
and `m_pLoadedTexture` without `m_cs`, then sets `TEX_EMPTY`
(`:120-129`). Interleavings:
- worker stores pointer and is preempted before READY; main resets, clears both
  pointers and sets EMPTY; worker then sets READY → runtime reports loaded with
  no texture, and the published texture was never disposed (leak);
- main queues disposal of the old texture and clears; worker publishes a new
  pointer before main clears `m_pLoadedTexture` → the new pointer is discarded
  and its texture leaked;
- `QueueTextureDisposal` calls `pRT->GetTexture()` outside `m_csWork`
  (`CTextureLoadingManager.cpp:204`).
`ClearQueuedTextures` (`:231-243`) erases queued load entries without moving
their runtimes out of `TEX_LOADING`. `RequestLoad` then returns early forever
(`CTextureRuntime.cpp:100-101`): after a device-lost invalidation
(`CGame.cpp:587` or `:648`), those textures stay permanently "loading" with no
texture and no retry. Publish after `UnregisterRuntimeTexture` is guarded by
the registry recheck (`CTextureLoadingManager.cpp:307-328`), but a runtime
reset between snapshot and publish still relies on request equality only.

### R4 — Device invalidation/restore is not coordinated with the worker
dx11 reset only releases/recreates swap-chain targets and resets state caches
(`GfxDevice.cpp:68-77`); the device object survives. `CGame::OnGraphicsMessage`
0x801 clears queued loads (`CGame.cpp:587`) while an in-flight batch keeps its
own `pDev` snapshot and can call `CreateFromDDS` after the invalidation. 0x800
recreates the device only when `CreateDevice` runs (which begins with
`DestroyDevice`, `GfxDevice.cpp:41-43`); the worker is not paused around it.
Any future parallel scene work must also stay off `g_gfxStates` until the
device epoch is restored.

### R5 — FTP thread lifetime and device pointer
`ShutdownAsyncObjects` clears the waiting set and request queue, posts the NULL
sentinel and does an enter/leave barrier on `g_csDownloadThread`
(`AsyncTextureList.cpp:64-82`), but never waits for thread exit, closes the
handle or clears `g_hDownloadThread`. The thread reads `g_RStateMgr.m_pDevice`
(`:200`, dx11 `GfxDevice*`) without a device pin. If `CGame::Shutdown` destroys
the device (`CGame.cpp:480-481`) while a download/create is still running, the
thread uses a stale device pointer. The thread also reads `g_strDownloadDir`,
`g_strFtpUrl` and `g_Game.m_settings` strings without locks; those are
initialized on main before the thread starts and treated as immutable later.
`UpdateAsyncObjects`/`ReleaseRequestObject` run on main only.

### R6 — Async scene-texture contract is not ready
- `CPrimTexture::OnQueryName` queues a load when `g_GlobalObj.GetOption1B4()`
  is 0 (`CPrimTexture.cpp:74-83`) and only fills surface metadata if
  `GetTexture()` is non-null synchronously (`:86-109`). Async completions never
  update the cached dimensions/format; `m_mipLevels` is hard-set to 1.
- `CPrimMtrl::GetTexture` returns the runtime pointer or NULL (`CPrimMtrl.cpp:115-119`);
  `IsTextureReady` reports `IsLoaded()` (`:123-128`) but only the UI
  icon-geometry readiness check uses it.
- `CRTGeometry::BuildRuntimeGeometry` captures `pTexture` once per material
  batch (`CRTGeometry.cpp:256-261`). A NULL latched while a texture is pending
  does not refresh when the worker publishes. Per-draw `GetMaterialTexture`
  (`:350-368`) and lightmap `GetLightmapTexture` (`:700-705`, pointer set in
  `CResObject.cpp:1389`) are dynamic and would observe the texture later.
- Renderer null handling for an unbound material/lightmap texture has not been
  proven equivalent to the synchronous path; this must be defined before scene
  textures can load asynchronously.

### R7 — Per-texture object mutation discipline
Any published `CD3D11Texture` is mutated without its own lock: `SetLOD`
recreates the SRV and overwrites `m_view`/`m_lod`
(`CD3D11Texture.cpp:913-941`), `View()` calls `Realize()` (`:1081-1085`), and
`Lock`/`Unlock`/`EnsureBits` mutate `m_bits`, `m_locked`, `m_texture` and
issue immediate-context copies/uploads (`:964-1095`). Today the worker only
mutates a texture before publishing it (`SetLOD` before the pointer store), and
`CD3D11Texture::CreateFromDDS` CPU scratch (`DecodeBuffer`) is `thread_local`
(`:359-376`). Disposal `Release()` on the worker (`CTextureLoadingManager.cpp:291-292`)
is safe against an SRV held by the state manager (SRV keeps the resource
alive), but it is not safe against a concurrent main-side `SetLOD`/`View` on
the same texture object. Main-side state manager always calls `View()`, which
may `Realize()` a deferred texture; worker must never see a deferred or
main-locked texture.

### R8 — FM/thread ownership assumptions
`CPFileManager` and `CPageCache` have no internal locks; their mutable state
(`m_openFiles`, `m_pages`, `m_lru`, `m_qwIoPos`, `m_cache`) requires one
instance per thread (`CPageCache.h` member layout, `CPFileManager.h:267-293`).
Loader packs are separate instances (`CGame.cpp:900-911`) with dx11 fast-read
enabled (`SetConfig(4, 1)`, `:905-907`). Main must never read loader packs, and
the worker must never read main packs. `DDJPayloadCache` keys include the FM
pointer, so main-pack and loader-pack entries are distinct.

## Invariants for async scene texture work

1. **One owner per texture object.** A `CD3D11Texture` is mutated (`SetLOD`,
   `Lock`, `Unlock`, `Realize`, `Release`) only by its owner. The worker builds
   and configures a texture completely before publishing it; after publish only
   main touches it. Disposal is queued to a single drain point that runs when
   no main-side call can hold the object.
2. **No global scratch across threads.** Each thread that reads DDJ records
   owns its buffer (worker uses `m_pScratchBuffer` for `CreateTextureFromDDJStream`
   too, or an overload takes `BYTE*, int`). Main keeps the existing global
   scratch behavior.
3. **Lifetime outlives work.** Stop and join the loader worker and FTP worker
   before releasing loader packs, main packs, or the device. No in-flight batch
   may hold a raw `GfxDevice*` or `IFileManager*` across shutdown, device
   swap or `DestroyDevice`.
4. **Runtime state transitions are atomic and cancellable.** Publish, reset,
   cancel and set-LOD are serialized per runtime (state CAS or the runtime lock
   plus an ordered store); a cancelled load returns to EMPTY (or a defined
   retry state), never a permanent LOADING. Queued disposals are snapshotted
   under the same lock as the pointer swap.
5. **Scene data stays main-thread.** `g_gfxStates`/`g_RStateMgr`, `CTextureCache`,
   `ResourceMgr` pools, `CAllocPool`/`CMemPool` pools, `SWorld`/`SBlockCache`/
   `SRegionCache` state and geometry build batches never run on a worker.
6. **Null texture is an explicit contract.** Every consumer either waits for
   `IsTextureReady`/`IsLoaded` before building a latch, or resolves the texture
   dynamically each bind with a defined fallback. Latching a NULL texture is a
   bug once async scene loading is enabled.
7. **Device epoch.** After `SetDevice`, device loss/restore, or device destroy,
   no worker uses the previous device pointer and no queued load is silently
   dropped without resetting its runtime state.

## Scoped implementation plan

All steps are dx11-only behind `OPENVSRO_CLIENT_RENDERER_DX11`; dx9 stays
unchanged. Each step is its own code + docs commit pair with standalone tests
and route validation; temporary diagnostics must be removed before commit.

### M1 — Thread-local DDJ record handling (prerequisite)
- Give `CreateTextureFromDDJStream` a buffer/size parameter (or worker-only
  overload) and pass the manager's `m_pScratchBuffer` from
  `OpenAndCreateRuntimeTexture`; main wrapper keeps `g_pDDJScratchBuffer`.
- Ensure the main path's payload-cache `Insert` copies the record before any
  other main DDJ call can reuse the global scratch (already true within one
  call; verify no call-back/reentrancy during `CreateFromDDS`).
- Test: standalone DDJ load test covering payload-cache hit/miss and the
  short-read `nSize` trimming (`DDJTexture.cpp:52-57`) with the exact record
  tail semantics; run `DDJPayloadCacheTest` and renderer tests. No behavior
  change expected on single-thread runs.

### M2 — Ordered shutdown and worker quiesce
- Add an explicit `CTextureLoadingManager` shutdown/join entry called from
  `CGame::Shutdown` before releasing `m_apLoaderPackFM` and before
  `ReleaseEngineDC()`/`CGFXMainFrame::Shutdown()`; make `~CTextureLoadingManager`
  idempotent. Keep the original `~CGame` ordering valid for static teardown.
- Make `ShutdownAsyncObjects` wait for the FTP thread (join with timeout and
  handle close) and clear the device pointer before the device is destroyed.
- Test: repeated startup/shutdown or a standalone lifecycle test that queues a
  load and shuts down with a pack/device sentinel; verify no worker access after
  release (assert counters/log in test only).

### M3 — Runtime state machine and cancellation
- Serialize `SetLoadedTexture`, `ResetTexture`, `ReplaceTexture`, `SetLOD` and
  snapshotting against the runtime lock (or state CAS with release/acquire);
  make `QueueTextureDisposal` read the pointer under the work lock; make
  `ClearQueuedTextures` transition dropped-load runtimes back to EMPTY/cancelled
  and resolve in-flight publishes after cancellation so no texture leaks and no
  runtime sticks in LOADING.
- Test: standalone runtime/manager test with a fake device/worker injecting
  publish-vs-reset interleavings (including reset after publish and clear
  during loading); assert reference counts and final states.

### M4 — Device epoch and invalidation protocol
- Add a manager pause/resume (or generation counter checked before/after
  `OpenAndCreateRuntimeTexture` and before publish) used by 0x800/0x801/0x802
  and `DestroyDevice`/`ResetDevice`; in-flight loads on invalidation either
  finish safely against the still-alive device or are retried after restore,
  never left LOADING.
- Test: dx11 route with resolution change/device-state message path if
  reproducible; at minimum unit-test generation rejection on a simulated
  device swap, then in-world dx11/dx9 route validation.

### M5 — Scene texture readiness contract
- Refresh `CPrimTexture` metadata from the runtime on completion (or parse the
  DDS header at query time without creating the GPU texture); define
  `m_mipLevels` semantics matching the synchronous path.
- Eliminate NULL-latched batches: resolve `GetMaterialTexture` at bind time, or
  gate `BuildRuntimeGeometry` on `IsTextureReady` and rebuild when the runtime
  publishes; define null fallback behavior for unbound texture stages and
  verify lightmap/tile paths. Keep `option1B4` behavior unchanged until a
  separate opt-in flag exists.
- Test: standalone renderer tests for null/unready texture bind and batch
  rebuild; in-world dx11 route with forced async on a test map before enabling
  generally.

### M6 — Enable async scene loading incrementally (only after M1-M5)
- Move one scene texture class at a time (e.g. terrain/material/lightmap) to
  async, behind a dx11-only option, with interleaved fixed-route profiling
  (worker time vs main stall time) and dx11/dx9 route checks after each slice.
- Keep the dx9 default path synchronous and unchanged.

## Not verified in this audit
- No debugger/race detector run was performed; races above come from code-path
  inspection and existing single-threaded route runs.
- Exact frequency of the R1 race in the current route (worker cache miss +
  concurrent main sync load) was not measured.
- FTP thread and music thread were inspected for shared state only; neither was
  exercised in a live run for this audit.
- Device-lost/restore messages were inspected by code path only; no live device
  loss was triggered.

# Remaster roadmap — plan only, no code

Status: **awaiting approval.** Nothing in this document is implemented yet.
Baseline: local `master` @ `2384281e` (dx11 parity series; PR #112 open, unmerged).

## Standing rules (apply to every phase)

- New effects are **dx11-only**, behind **Video Options** toggles. The dx9 build's
  behavior and pixels must not change.
- A successful link is not verification. Every renderer change needs an
  **in-world run of both builds before committing**.
- Comparisons are at the **same spot, camera, and time of day**; otherwise the
  item is marked **not tested**.
- **Profile before and after** any performance change; no speedup claim without
  numbers from the same scene.
- No cause is called proven without evidence. Temporary diagnostics are removed
  before committing. Separate commits per item; no push/PR update without approval.
- Stop and ask before large refactors.

## Audit: what dx11 already has (verified in source, 2026-12-31)

**Present and parity-verified** (see `docs/D3D11_PLAN.md` §9): D3D11 backend behind
`CLIENT_RENDERER=dx11` (dx9 default); fixed-function pipeline rebuilt in HLSL
(3 texture stages; SELECTARG/MODULATE/ADD/SUBTRACT + alpha blends; alpha test;
table + vertex fog; projected/camera-space texgen; specular; bump-env; 1 clip
plane; point size; fans); mesh vertex-shader permutations (technique × light ×
texcoord × fog, two-bone skinning); loud shader/layout failure logging
(`CD3D11FailureLog.h`); Phase C loose-file override (opt-in); dx11 shadow-slot
direct rendering. Parity sweep passed for lighting/fog, particles, transparency,
inventory, resize (matched pairs) and cloth/water/shadows (manual check).

**Present but stock (LDR, dx9-era algorithms):**

- **Glow/bloom**: `SWorld::ApplyGlow` — screen capture → 512×512 `A8R8G8B8` RT →
  brightness modulate → threshold subtract → 2-tap blur ×2 → additive composite.
  Also drives the stock "wash" (`OPTION_GLOW` light scale 0.8 vs 0.6).
- **Shadows**: decal/projected system — `OPTION_SHADOW` 1 = round blob
  (`skybox\shadowsphere.ddj`); 2 = 10 shadow slots fed by a 96×96 shadow map
  (dx11 renders straight into 32×32 slot textures), projected decals with
  distance fade (`GatherShadowSlotTriangles`, radius 100). Footstep decals on
  sand/snow already exist (`CICharactorStates`, `SDecalObj2` pool of 500).
- **Water**: stock planar reflection — 512×512 `A8R8G8B8` RT, mirrored camera,
  clip plane 0, bump-env luminance (rotating `waterbump3` V8U8), type-0
  depth-alpha / type-1 texture-blend quads, underwater tint quad. A known
  wide-aspect seam was already fixed in the reflection projection.
- **Sky/fog**: `SAtmosphere` (dome, clouds, stars, sun/moon/lens flare) driven by
  environment-record tracks (fog start/end/color, terrain/object colors, time of
  day). Outdoor = table fog; dungeon = vertex fog. Mesh-shader height-fog
  constants exist (`VSC_HEIGHT_FOG`, linear/exp-height modes) but are driven
  with strength 0 by default and **not** applied to fixed-function terrain.
- **Textures**: `MapFormat` covers A8/X8, A1R5G5B5, A4R4G4B4, V8U8, DXT1–5→BC1–3.
  Render targets: 8-bit UNORM only, `SampleDesc.Count = 1` (no MSAA anywhere).
  `CreateFromDDS` rounds NPOT up to power-of-two with a bilinear stretch.
- **Swapchain**: `R8G8B8A8_UNORM`, 2 buffers, `DISCARD`, occluded-present drop.
- **Options**: Video page edits `SDisplayQuality` entries 1–15 (shadow detail,
  water reflection/detail, metal detail, light effect, sight ranges, filtering,
  lens flare, texture detail, bloom effect, dynamic animation, effect quality,
  optimize cloth). Entries 0 and 14 are spare (untouched by presets). The seven
  new Remaster options do **not** exist yet.

**Missing entirely:** HDR pipeline/tonemapping, MSAA or post AA, SSAO/AO,
cascaded sun shadows, sun shafts, height fog on terrain, dynamic skill-light
pool, PBR/normal-map terrain, BC6H/BC7 textures, frame-time instrumentation.

**Known open parity items** (from `D3D11_PLAN.md`): fullscreen-revert UI check
(harness limit), Shadow→Nothing UI quirk (shared with dx9), `points 2` GS star
brightness (night only), one vanishing-frame capture (observed once, not
reproduced, cause unconfirmed).

---

## Phase 1 — Finish dx9/dx11 parity

- **Scope:** close the harness-limited items above; re-verify water/cloth/shadow
  at matched time of day (earlier pairs drifted); vanishing-frame watch protocol
  (paired captures during camera moves; escalate only on recurrence).
- **Files:** `docs/D3D11_PLAN.md`, `client/renderer/CD3D11StateMgr.cpp` (GS
  points), `client/CIFOption_Game.cpp` (window-mode row),
  `client/CIFOption_Video.cpp` (shadow row — shared UI: fix affects dx9 too, needs approval).
- **Dependencies:** none (baseline for all later phases).
- **Risks:** pixel-exact pairing across sessions is impossible (animation phase,
  time-of-day drift) — structural comparison + back-to-back runs only.
- **Art assets:** none.
- **Verify in-world:** matched spot/camera/time-of-day captures: login, Jangan,
  Grassland, dungeon, inventory, resize/fullscreen round-trip; failure log empty.

## Phase 2 — Frame pacing, loading hitches, profiling

- **Scope:** frame-time instrumentation (QPC ring buffer + optional overlay/log);
  town-entry hitch hunt in `PrepareVisibleBlocks` (blocking `LoadTerrainTexture`,
  `BuildTerrainLayer`, `PrepareObjects`, `BuildAlphaTexture`); spread GPU uploads
  (per-frame budget) across frames; audit distant-object culling and per-block
  state-change counts; reflection/bloom cost controls. No threading without the
  loader thread-safety audit first.
- **Files:** `client/renderer/CD3D11Backend.cpp/.h` (Present/timing),
  `Landscape/MapEngine/SWorld.cpp` (`PrepareVisibleBlocks`,
  `CollectVisibleWorldBlocks`), `SBlockCache.cpp`, `SRegionCache.cpp`,
  `client/CVBStatic.cpp`/`CIBStaticW.cpp`, `client/renderer/CD3D11Buffer.cpp`,
  `CD3D11Texture.cpp`.
- **Dependencies:** Phase 1.
- **Risks:** pacing changes must not alter simulation dt; spreading loads can
  cause pop-in; hitch fixes may change load order.
- **Art assets:** none.
- **Verify in-world:** profile before/after on the same route (login → town entry
  → field run): avg + p95 frame ms, count of >50 ms frames; dx9 sanity run.

## Phase 3 — HDR, bloom, removing the color wash

- **Scope:** (a) neutral color pipeline — stock glow wash becomes opt-in/reduced,
  optional filmic grade; (b) 16-bit float HDR scene target
  (`R16G16B16A16_FLOAT`), threshold bloom replacing the 512² LDR glow chain,
  tonemap + grade, sRGB output; UI stays LDR. Stock LDR path remains the fallback.
- **Files:** `client/renderer/CD3D11Texture.cpp` (HDR RT formats),
  `CD3D11Backend.cpp` (swapchain/HDR chain), `CD3D11StateMgr.cpp` (PS if needed),
  `Landscape/MapEngine/SWorld.cpp` (`ApplyGlow`/`BeginGlowCapture`/`OPTION_GLOW`),
  `client/CIFOption_Video.cpp`, settings storage (Phase 7).
- **Dependencies:** Phase 2 (bloom cost budget); Phase 7 settings slots.
- **Risks:** known failure class — missing terrain when HDR RT/format binding is
  wrong (explicit checklist item); over/under-exposure vs stock colors; GPU cost.
- **Art assets:** none required; optional filmic LUT.
- **Verify in-world:** same spot/camera/time, bloom+grade on/off A/B; sun/skill
  highlights don't clip; **no missing terrain** with HDR on; dx9 unchanged.

## Phase 4 — Sun shadows: two cascades, outdoor fade, animated characters

- **Scope:** opt-in directional shadow maps (2 cascades) aligned to the stock sun
  (`m_vLightDirection`/`m_vSunPosition`); distance fade so shadows no longer sweep
  in on a hard line; per-frame updates for animated characters/monsters (wing/cape
  dark-flash fixes, incl. Roc-scale creatures); PCF filtering + normal-offset bias
  against foliage breakup/flicker. Stock decal shadows remain the fallback.
- **Files:** `Landscape/MapEngine/SWorld.cpp` (new CSM pass alongside
  `RenderObjectShadowTargets`/`RenderObjectShadowDecals`), `SShadowSlot.h`,
  `client/renderer/CD3D11Texture.cpp` (depth formats, PCF sampling),
  `CD3D11StateMgr.cpp` (fixed-PS shadow sampling), `client/CObjRendererVS.cpp`
  (mesh shadow sampling), `SAtmosphere` (sun direction), options.
- **Dependencies:** Phase 3 (HDR pipeline); Phase 7 "soft shadows" toggle.
- **Risks:** acne/peter-panning, cascade swimming, skinned-cast cost, large-creature
  frustum fit, shadow leaks onto water (Phase 5 coordination).
- **Art assets:** none (existing meshes); procedural PCF kernels.
- **Verify in-world:** camera move through town/forest (no hard fade line);
  close-up winged mount + running character sequence (no flashes); foliage ground
  while moving (no breakup); dawn/noon/dusk sun angles; dx9 unchanged.

## Phase 5 — Water and reflections

- **Scope:** reflection stability — updates every frame, camera/motion sync fixes
  (trees/buildings/characters must not disappear or slice on camera tilt; audit
  clip-plane + camera-space projection edges); remastered water — remove vertical
  dark streaks and misplaced sun shadows, layered ripples (two scrolling bump
  layers), tighter sun glints replacing the white-dot grid.
- **Files:** `Landscape/MapEngine/SWorld.cpp` (`DrawWaterSurfaces`,
  `DrawReflectionTexture`, `InitializeWaterBumpTexture`), `SBlockCache.cpp`
  (alpha texture), `client/renderer/CD3D11StateMgr.cpp` (bump-env/camera-space
  texgen already supported), `CD3D11Texture.cpp` (reflection RT size/format),
  options ("HD water").
- **Dependencies:** Phase 3 (HDR water), Phase 4 (shadow exclusion/glints).
- **Risks:** full-scene reflection re-render cost; wide-aspect seams; underwater
  branch regressions; ice/water type mixups.
- **Art assets:** seamless layered ripple bump/normal tiles; reuse
  `skybox\waterbump3.ddj` as base; optional foam-edge texture.
- **Verify in-world:** lake/river edge; tilt camera while moving (no slicing);
  animated monster wading (reflection sync); sun-glint angle sweep; underwater
  view; dx9 stock water as reference capture.

## Phase 6 — Foliage and equipment transparency

- **Scope:** fix thin dark edges around leaves (premultiplied-alpha/alpha-erosion
  audit, DXT2/4 handling); restore animated flames and additive glows; transparent
  equipment effects must not be washed out or darkened by remaster lighting
  (blend/factor audit in the fixed PS); stable transparency sorting.
- **Files:** `client/renderer/CD3D11StateMgr.cpp` (PS alpha/blend),
  `CD3D11Texture.cpp` (premultiplied formats), `client/CObjRendererVS.cpp`
  (equipment/effect passes), particle/effect draw paths, `SWorld.cpp` decals.
- **Dependencies:** Phase 3 (tonemap must not crush additive), Phase 7 (optional
  alpha-to-coverage with MSAA).
- **Risks:** halo-vs-fringe tradeoff; sorting pops; additive over-bloom.
- **Art assets:** verify existing flame/glow sprites first (reuse if present);
  re-authored foliage alpha cards only if needed.
- **Verify in-world:** leaves against sky at sun angle; burning/glowing equipment
  close-up in town and field; orbit sorting test; dx9 reference unchanged.

## Phase 7 — Anti-aliasing, AO, filtering, video options

- **Scope:** the seven new Remaster video options (anti-aliasing, ambient
  occlusion, HD bloom + filmic grading, anisotropic filtering, armor/rim sheen,
  HD water + soft shadows, dynamic skill lights) — UI, persistence, and wiring;
  MSAA (swapchain `SampleDesc`) vs post-AA decision; SSAO at half resolution;
  max anisotropic filtering; cleaner edges/less shimmer on stairs, gates, distant
  buildings while moving.
- **Files:** `client/CIFOption_Video.cpp/.h`, `client/CIFOption.h`,
  `client/SDisplaySettings.h`/`SDisplayConfig.h`/`SDisplayQuality.h` (storage
  design: spare entries 0/14 vs new persisted fields — decide before coding),
  ClientOptions persistence, `resinfo\ifoption_video.txt`,
  `client/renderer/CD3D11Backend.cpp` (MSAA swapchain), `CD3D11StateMgr.cpp`
  (samplers), new AO pass.
- **Dependencies:** toggles for Phases 3–6 & 8 land with their phases (storage
  first); UI polish here. Needs Phase 3 HDR (MSAA+HDR resolve cost).
- **Risks:** persistence breaking old configs; MSAA cost; AO halos; UI layout overflow.
- **Art assets:** UI row textures/text strings (+localization keys); icons optional.
- **Verify in-world:** Options page captures (all rows reachable); each toggle
  on/off at the same spot; moving shimmer test on stairs/gate/distant buildings;
  save/reload persistence check; dx9 options unchanged.

## Phase 8 — Height fog, sun shafts, skill lights

- **Scope:** atmospheric height fog (drive existing mesh height-fog constants;
  extend fixed-function terrain PS beyond table fog); sun shafts (upgrade stock
  `DrawSunFlare` sprites toward a light-scattering pass, HDR-aware); dynamic skill
  lights — pooled point lights with elemental cues (fire warms ground, lightning
  flashes crisply, glints without hiding targets in party fights), capped count.
- **Files:** `client/renderer/CD3D11StateMgr.cpp` (PS fog), `CD3D11VertexShader.cpp`
  (height-fog modes exist), `client/CObjRenderer.cpp`/`CObjRendererVS.cpp`
  (`SetFog`/`SetHeightFog`, point-light slots), `Landscape/MapEngine/SWorld.cpp`
  (fog setup, sun flare, atmosphere), skill/effect light call sites, options.
- **Dependencies:** Phase 3 (HDR/bloom interaction), Phase 7 (dynamic-lights toggle).
- **Risks:** fog washing out distant terrain (missing-terrain class bug); shaft
  banding; light-count perf in party fights; additive stacking hiding targets.
- **Art assets:** none required; optional shaft noise texture.
- **Verify in-world:** dawn/dusk valley (fog layering); looking into sun through
  trees (shafts); single + party skill casts (ground pooling, readability);
  fog/shafts/lights on/off A/B; dx9 unchanged.

## Phase 9 — PBR, normal maps, new textures and models

- **Scope:** PBR materials (metalness/roughness) in mesh shaders; terrain normal
  maps alongside/augmenting the alpha-atlas lighting pass; HD DDS textures (fix
  NPOT→PoT stretch quality loss in `CreateFromDDS`; BC6H/BC7 support); modern
  equipment/weapon/monster/avatar models with enhancement glow; model/ifo pipeline
  compatibility (two-bone skinning limit noted).
- **Files:** `client/renderer/CD3D11Texture.cpp` (formats/DDS loader),
  `CD3D11VertexShader.cpp` + `client/CObjRendererVS.cpp` (PBR permutations),
  `Landscape/MapEngine/SWorld.cpp`/`SBlockCache.cpp` (terrain normals),
  resource loaders (`CResObject`, DDJ path), `targets.py` (asset notes).
- **Dependencies:** Phase 3 (HDR), Phase 6 (transparency), Phase 7 (AF).
- **Risks:** VRAM/loading blow-up (dx11 WS already ~986 MB vs dx9 ~665 MB);
  rig/animation incompatibility; enhancement-glow look; asset size.
- **Art assets (largest dependency):** HD diffuse+normal (+rough/metal) sets,
  terrain normal tiles, new models/rigs/animations, glow LUTs. Phase can start
  with placeholder test assets.
- **Verify in-world:** terrain close-up normal detail; paperdoll + in-world model
  swap test (stock vs new); enhancement levels glow sweep; VRAM + load-time
  numbers before/after; dx9 unchanged.

## Phase 10 — Night and snow with footprints (Remastered Sky)

- **Scope:** Night — dark dynamic city lighting, weapon/clothes glow, skill lights
  pooling on the ground (joins Phase 8). Snow — snow-covered environment/textures
  (coverage/tint pass over terrain + objects via the modulation/environment
  system), falling snow (existing `weather\snow*.ddj` slots), footprints in snow
  (extend the existing footstep-decal system: `CICharactorStates` footsteps +
  `SDecalObj2` pool, with fade-out). Weather driver (environment record vs client
  option) is a design decision — flag before coding.
- **Files:** `Landscape/MapEngine/SAtmosphere.cpp` (sky colors, snow/rain),
  `SWorld.cpp` (environment tracks, terrain modulation, `UpdateEnvironment`),
  `client/CICharactorStates.cpp` (footsteps), `SDecalObj2.h`/`SDecalProjector`
  (footprint decals), `client/CObjRendererVS.cpp` (weapon/cloth glow uniforms),
  options.
- **Dependencies:** Phase 3 (HDR night), Phase 8 (skill lights, height fog),
  Phase 6 (decal transparency).
- **Risks:** decal pool exhaustion (500 pool, fade lifetimes); snow everywhere vs
  per-region records; falling-snow particle cost; footprint z-fighting on slopes.
- **Art assets:** snow ground-cover tiles, footprint sprites, night sky variants;
  falling snow may reuse existing weather textures.
- **Verify in-world:** night in Jangan (city lights, glowing weapon/clothes);
  snow region walk (footprint trail + fade); mounted-creature footprints; heavy
  snow with skill-light pooling; dx9 unchanged.

---

**STOP — awaiting approval before any Phase 1 work.**

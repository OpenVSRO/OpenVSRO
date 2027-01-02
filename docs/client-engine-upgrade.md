# Client renderer upgrade: Direct3D 9 to Direct3D 11

## Goal

Move the client renderer to Direct3D 11 while keeping Silkroad's game logic, packet handling,
interface behavior, and Media.pk2 formats. Direct3D 9 remains the fallback until the new renderer
can load into a character and render the world, effects, and interface with visual parity.

## Current renderer boundaries

- `CD3DApplication` owns Direct3D 9 adapter selection, device creation, presentation parameters,
  and reset handling. It creates the device with `Direct3DCreate9`.
- `CRStateMgr` is the central state cache, but it exposes `IDirect3DDevice9*` and D3D9 state,
  texture, FVF, and shader types. Renderer code also calls the device directly.
- The client has 447 references to concrete D3D9 interfaces across 148 source files. D3DX types
  and functions occur across 2,095 lines in 288 files, including the world/map engine.
- Rendering uses both fixed-function state/FVF paths and shader-backed object rendering. DDJ texture
  loading and the effect pipeline also depend on the existing graphics stack.
- Core objects are layout-sensitive. For example, `CGFXMainFrame` is asserted at 0x490 bytes with
  fixed member offsets. The renderer migration must not add fields or alter vtables in those classes.
- The client is currently built as x86 and links the August 2009 DirectX SDK.

## Migration approach

Keep the current game-facing classes and their layouts stable. Put new renderer state in a separate
backend object, and keep the D3D9 path available behind the build selection until the D3D11 path
reaches parity.

1. **Device lifecycle:** add D3D11 device, DXGI swap-chain, resize, present, and device-loss handling
   behind a renderer boundary. Keep the existing window and game loop.
2. **2D renderer:** implement textured quads, clipping, blend modes, and fonts. This gives the
   interface a small, testable rendering surface before porting the world.
3. **Resource/state translation:** replace D3D9 device calls, FVF declarations, fixed-function
   transforms, and render-state combinations with D3D11 resources, input layouts, constant buffers,
   and shaders. Preserve DDJ and Media.pk2 loading at the resource boundary.
4. **World rendering:** port terrain, static meshes, characters, animation, and effects in separate
   slices while leaving their gameplay and network data unchanged.
5. **Parity and cutover:** compare the same scenes on both backends, retain D3D9 as a fallback until
   the new path is stable, then remove the DirectX 9 build dependency.

## Guardrails

- Do not change the size, field offsets, or vtables of layout-asserted game classes to store renderer
  state.
- Keep the renderer choice explicit in the build; a D3D11 migration failure must not silently change
  the default D3D9 client.
- Preserve the existing packet formats, game rules, Media.pk2 paths, and client-side feature defines.
- Migrate one rendering slice at a time; D3D9-only state must not leak into the D3D11 backend API.

## Initial implementation boundary

The first code milestone adds `CLIENT_RENDERER=dx9|dx11` to the build. `dx9` remains the default.
`dx11` builds an isolated D3D11/DXGI backend outside the layout-pinned client classes. It now owns
device/swap-chain lifecycle and has a basic alpha blended 2D textured-quad path. It is not yet
connected to the live game loop or the client's DDJ texture resources, so this remains groundwork,
not a playable DX11 client. The next step is to bridge the interface texture resource loader and
route interface draw batches through this backend before switching live presentation.

Build examples:

```bat
build.cmd FAST=1 CLIENT_RENDERER=dx9 client
build.cmd FAST=1 CLIENT_RENDERER=dx11 client
```

The DX11 backend uses the installed Windows SDK (`d3d11.h`, `d3d11.lib`, `dxgi.lib`, and
`d3dcompiler.lib`). This
does not remove the existing DirectX 9 SDK requirement yet: legacy D3DX9 and D3D9 code remain in
the client until their migration is complete.

## Progress: textures

The port is direct (no Direct3D 9 wrapper): each kind of resource moves behind a small `gfx` layer,
then gets its D3D11 implementation, then the types switch in the dx11 build.

- `renderer/GfxTexture.h`: texture create, size/format query and top-level lock. The game's plain 2D
  texture sites go through it; in both builds it forwards to Direct3D 9.
- `renderer/CD3D11Texture`: the D3D11 implementation of the same operations, not yet used by the
  game. `renderer/test/D3D11RendererTest.cpp` checks it and the 2D backend against a real device.
- `CD3D11Texture::CreateFromDDS` replaces D3DX for 2D DDS images (the payload of a DDJ record). The
  test takes DDJ paths as arguments; on 2026-12-14 all 122 loose DDJ files (A8R8G8B8, X8R8G8B8, DXT3,
  one level each) matched texel for texel. Not covered: cube and volume textures, and generating the
  mip chain that `D3DXCreateTextureFromFileInMemory` adds (the client's `bFlag` path).

## Progress: draw and render state

`renderer/CD3D11StateMgr` is the D3D11 counterpart of `CRStateMgr`: the same calls with D3D9 state
names, and the fixed-function pipeline in one vertex and one pixel shader (its header lists what is
covered). `renderer/test/D3D11StateTest.cpp` checks it by reading pixels back. The game does not use it
yet: its vertex and index buffers, textures, render targets and device are still D3D9 objects, and one
draw cannot mix the two.

Buffers: the client's buffer create and lock sites go through `renderer/GfxBuffer.h`, and streams and
index buffers are bound through `g_RStateMgr`. `renderer/CD3D11Buffer` is the D3D11 side; the manager
takes it on two streams, with an FVF or a vertex declaration. Still direct D3D9: the
`SetVertexDeclaration` calls and declaration objects, and the discarded `GetDesc` in `CIBDynamic`.

Render targets and textures: the game's target creation, saving, binding and surface copies go
through `GfxTexture.h` and `g_RStateMgr`. `CD3D11Surface`, `CD3D11Texture` (render targets, cube maps,
volumes, mip generation) and the manager's `CopySurface` are the D3D11 side. Still direct D3D9: the
level-of-detail copy in `CDDJFile`, the back buffer and capability checks at device setup, and the
mouse cursor (`DXUtil`; D3D11 needs a Win32 cursor).

Mesh shaders: `CD3D11VertexShader` is `shader\vss0.c` / `vss2.c` of Data.pk2 (the only shaders the
client loads) in HLSL, all 195 permutations of `CObjRendererVS`, with two-bone skinning.
`renderer/test/D3D11VertexShaderTest.cpp` draws each with the original assembly on D3D9 and with the
HLSL on D3D11 and compares the pixels. The dx11 client will not read the shader files of the data
pack, so changes a server made to them do not apply there. The game's declaration and constant calls
go through `CRStateMgr`; `CVertexShader` still creates the D3D9 objects.

Smaller effects: specular, bump environment mapping (water and the object modifier), projected and
camera-space coordinates, the other texture operations, the reflection pass's clip plane, point size
(a geometry shader, for the stars), DXT2/4 textures (689 lightmaps) and mip chains for single-level
DXT textures. `renderer/test/D3D11EffectsTest.cpp` compares each with D3D9. Nothing to do for the
stencil (the client only switches it off) or cube and volume textures (the data packs have none).

## Progress: the cut-over

The dx11 client has no Direct3D 9 device. `renderer/GfxTypes.h` names the device and resource types of
each build, `CRStateMgr` sends every state and draw to `g_gfxStates` (`CD3D11StateMgr`), the device and
swap chain are in `renderer/GfxDevice`, the application's create / reset / present calls in
`renderer/GfxApp.h`, declarations and occlusion queries in `renderer/GfxShader.h`. `IDirect3D9` is still
created for adapter and mode enumeration and the caps. DDJ textures load through
`CD3D11Texture::CreateFromDDS` (with D3DX's rounding up to power-of-two sizes), and the Windows cursor
replaces the device cursor.

Seen running: character selection and the world in Jangan (terrain, water, models, monsters, effects,
interface, minimap, text).

Not checked yet: fullscreen, resizing and Alt+Tab, reflection / glow / shadow options, the screenshot
key, guild marks, a long session, and a side-by-side comparison with DX9. A clear with a viewport set
clears the whole target (Direct3D 9 clears the viewport only).

Client builds enable every `FEATURE_*` option of `targets.py`.
While porting, only `CLIENT_RENDERER=dx11` is built. DX9 is retested at the end.

# Water reflection: cleared each frame, its own depth surface, the window's aspect ratio

## Symptom and cause

With the water reflection option on, the reflecting water and ice (for example the ice of
Karakoram) showed earlier frames repeated over each other as the camera moved, and on a wide
window two vertical seams near its left and right edges, where the reflection was cut. The same
happens with the original client on current hardware.

Three things in the original client cause it:

- `SWorld::DrawReflectionTexture` (0xA2DC20) clears only the depth of the 512x512 reflection
  target (`Clear(0, NULL, D3DCLEAR_ZBUFFER, ...)` at 0xA2DCE8). What the pass does not draw again
  keeps the earlier frames.
- `SWorld::SetOption` for the water reflection (0xA194A0) makes the reflection depth surface with
  the screen's multisample type and quality 1 (0xA19A89 - 0xA19AA2). Without antialiasing that
  quality is invalid, the surface is not made and the pass runs with no depth surface, so its
  depth clear clears nothing either.
- The texture projection of the reflection uses a fixed horizontal scale of 0.65, the value for a
  4:3 window at the camera's 60 degrees. On a wider window the sides read past the reflection
  texture; its sampler wraps, which makes the two seams.

## Changes

- The reflection pass clears the colour too, to the fog colour, and the depth when there is a
  depth surface.
- The reflection depth surface is made without multisampling and with quality 0, like the
  512x512 target it is used with; a failure is written to the debug output.
- The horizontal scale of the reflection projection is half the camera projection's `_11`,
  which is 0.65 on a 4:3 window as in the original.

## Preserved behavior and limits

On a 4:3 window the projection is the original's. The vertical scale and offsets (0.8 / -0.52,
and the mirrored values below the water) are unchanged. The water without the reflection option
is not affected.

## Changed source files

- `SilkroadOnline/Client/Landscape/MapEngine/SWorld.cpp`

## Validation

On the ice of Karakoram, at high quality with the water reflection on, on a 1610x933 window:
before the change the earlier frames stayed in the reflection and two vertical seams cut it near
the edges; after it the reflection is drawn once per frame across the whole window.

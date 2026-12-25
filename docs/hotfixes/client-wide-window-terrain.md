# Terrain on a wide window: visible cells and the view pyramid

## Symptom and cause

On a window wider than 16:9 (for example 2560x1080) the ground disappears while the camera turns: in some
directions only a strip along each side of the view keeps its terrain and the rest shows the fog colour. The
trees and buildings of the missing blocks disappear too. The rewrite does what the original does here.

The visible terrain blocks are the cells under the four faces of the view pyramid
(`SWorld::CollectVisibleWorldBlocks`, 0xA2B370). Two things in the original client cause it:

- `RasterizeExpandedTriangleKeys` (0xA40FE0) fills each face row by row between its long edge and its two
  short ones. It takes the long edge as the left side when the top corner's x is less than the middle
  corner's (0xA41418), instead of comparing the middle corner with the long edge. The vertical field of view is
  60 degrees, so the horizontal one is 75 degrees at 4:3, 91 at 16:9 and 108 at 2560x1080. Over 90 degrees there
  are ranges of camera directions (around 135 and 225 degrees of yaw) where the sides of the two large faces come
  out swapped and most of their rows are empty.
- The far corners are all put at the same distance from the eye, the view distance over the squared cosine of
  the half field of view (0xA2B51E, 0xA2B526), so the pyramid gets shorter as the window gets wider: its depth
  is 0.96 of the view distance at 4:3, 0.74 at 2560x1080 and 0.57 at 32:9.

## Changes

- Every row takes the whole x range the triangle covers in it.
- The far corners are at the depth of the far plane.
- The four visible-block buffers hold 4096 blocks instead of 2048, as a wide window sees more blocks, and
  `CollectVisibleWorldBlocks` stops at that count; the original had no check.

## Preserved behavior and limits

The faces, their widening by 2 cells, the frustum test, the order by distance and the terrain LOD are the
original's. On a 4:3 window the candidate cells are a few more than the original's; the blocks drawn are
practically the same.

## Changed source files

- `SilkroadOnline/Client/Landscape/MapEngine/SWorld.cpp`
- `SilkroadOnline/Client/Landscape/MapEngine/SWorld.h` (comments)

## Validation

In Jangan on a 2560x1080 window, at the largest view distance, turning the camera in steps of 3 degrees at three
pitches: before the change the terrain blocks drawn fell to 10..33 at the bad angles; after it they are 119 or
more in every direction.

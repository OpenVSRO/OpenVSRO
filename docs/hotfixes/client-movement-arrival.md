# Client movement arrival (dungeon drift at high frame rates)

## Symptom

In dungeons (seen in Qin-Shi Tomb), monsters that walk to a point are drawn there, then a few
seconds later jump 5-50 m on along their path, and jump back when their next move starts. The
own character sometimes does not stop where it was sent and jumps back. It does not happen at
60 FPS, and it is rare in the field.

## Root cause

`SMovementCtl` (client 0x9E0CD0 ...) keeps a server position (`serverPos`) that it walks to the
move destination, and moves the drawn owner after it:

- `StepMovement` (0x9E0E60): `next = serverPos + vServerDir * fStep` every frame; it arrives only
  when one step reaches the remaining straight-line distance (`!(fStep < fRest)`).
- `AdvanceMovement` (0x9E0960): the same for the owner along `vDirection` (`fStep >= fRest`).

Both add a small step to float32 coordinates every frame. Dungeon coordinates are absolute and
large (x/z up to ~20000, float32 resolution 0.001-0.002); the field uses region-local
coordinates (0-1920). At a high frame rate the step is ~0.1 unit, and the rounding of each
addition has the same sign every frame (the step is the same), so the path drifts 0.2-0.5 units
(up to ~1.7 seen) beside the destination. No single step then reaches the remaining distance,
the server position runs on until it hits a wall, and the 3-second check
(`ValidateDestinationDistance`, 5 m) snaps the owner to that wrong place; the next move packet
carries the real position and snaps it back.

Measured on our client (LocalRun, Frida trace of `StepMovement`): uncapped (~250 FPS, 0.12-unit
steps) 19 of 35 moves overshot; capped at 60 FPS (0.5-0.85-unit steps) 0 of 41. A float32
simulation without navmesh reproduces it for dungeon coordinates at 250 FPS and not for field
coordinates or 60 FPS. The original client has the same code, so it has the same bug on fast
machines.

## Fix (not in the original)

- `StepMovement`: a move to a position is computed back from the destination: the destination in
  the server position's region frame (`ComputeRegionDistanceXZ`, fresh every frame) minus what is
  left along `vServerDir` (`fAhead = Dot(dest - pos, vServerDir)`). `next = dest - dir * (fAhead -
  fStep)`, so no error accumulates; when `fStep >= fAhead` (also when the destination is behind)
  it arrives exactly on the destination.
- `AdvanceMovement`: the owner also arrives when a step reaches or passes the destination along
  `vDirection` while it is within 5 units (`kArrivalPassRange`; a steering owner may face away
  from a destination that is still far), and the arrival lands on the destination.

At 60 FPS both behave as the original (the straight-line test fires first).

## Original client

Nothing can be changed there: cap the frame rate at 60 FPS (driver or tool) to avoid it.

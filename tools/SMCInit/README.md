# SMCInit

A standalone helper for the SMC (ServiceManager console). It covers the two
setup gaps the SMC plugins log at start-up:

1. **SR_UserEdit: "SilkRoad Client is not Installed"** — the CharPosition window
   reads `HKLM\SOFTWARE\Joymax\Silkroad\InstallPath` to find
   `<InstallPath>\Setting\gmwpfort.dat`. When the value is missing, SMCInit
   asks for the client folder with a folder picker on start-up.

2. **ServerControl: "ServerControl.cfg is old"** — the architecture view loads
   `<SMC folder>\SMC_ServerControl.cfg` (layout version 2) and ignores it when
   the version or the figure count does not match the figures built from the
   loaded architecture: 1 division figure + one per shard + machine figures
   of 7 machines (`ARCH_MACHINES_PER_FIGURE` in the plugin). The count cannot
   be derived from disk, so the tool asks for the shard and machine counts and
   writes the file with the plugin's own creation defaults (positions, flags).
   A mismatching file is ignored by the plugin and rewritten by it on exit.

The manifest requests the administrator role (`requireAdministrator`), so the
shell shows the UAC prompt on every launch and the `HKLM` write can never be
denied. An existing `SMC_ServerControl.cfg` is kept as
`SMC_ServerControl.cfg.bak` before being replaced.

## Build

```
build.cmd smcinit
```

## Command line (scripted, no window)

```
SMCInit --auto [--elevated] --client <folder> --smc <folder>
         [--shards N] [--machines N] [--noregistry] [--nocfg]
```

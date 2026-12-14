# Upstream review checkpoint: 2026-12-13

Reviewed OpenVSRO/OpenVSRO master through
`2a0c19ed913bd0b3bad81407376251a4d9641213`, relative to
`438cdc709afe55e323c835a49fc3a654b6e18c54`: 288 commits, 444 affected files.
56 files needed explicit conflict resolution against the local AMD64 work.

The integration remains in the local working tree. No merge commit or GitHub push
was created. project/upstream-state.json records the review checkpoint;
Sync-Upstream.cmd reports newer revisions separately from Git ancestry. Original
local file contents and conflict candidates are preserved in the ignored
private/reviews/upstream-2a0c19ed directory.

Included changes cover patch transfer cleanup, ModulePatch plugin creation,
bounded punishment strings, database registration failures, scheduler lifetime,
session-close checks, party/guild state, academy state, quest rewards and resource
input validation. AMD64 adaptations preserve native pointer widths, SQLLEN row
indicators and the original fixed-width certification wire layouts. Partial
certification lists retain upstream cleanup while using CertRecordCodec sizes.

Navigation loaders now open their actual Data folder instead of an empty
container name. Quoted navigation fields are parsed with explicit bounds;
tests cover consecutive fields, empty strings and missing delimiters.
SR_GameServer.exe --nav-data-check <server-root> validates real navigation input
without SQL or server startup. Failures append their stage to Report/NavData.txt.

Validation: complete AMD64 package; native file/network/thread tests, local event
and storage tests, client archive round trips, cluster path/port tests and
gameplay self-tests. Native contract and client record suites also pass on x86.
Certification tests pass; two tests requiring original external binaries remain
ignored. Build success does not establish gameplay or player-load compatibility.
The deployed AMD64 stack completed initialization for all eight GS and all eight
Agents. Verification found 64 established Agent-to-GS connections, eight per
Agent, with no current routing ambiguity, route lookup or overlap errors. The
Agent introduction carries the certified body ID to distinguish same-IP peers.

The issue review included [ModulePatch #24](https://github.com/OpenVSRO/OpenVSRO/issues/24)
and [Character rendering #13](https://github.com/OpenVSRO/OpenVSRO/issues/13).
The supplied reports are symptom descriptions. Including related upstream
changes does not establish that either issue is fully resolved in live use.

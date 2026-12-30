#pragma once

// Optional protection features. Both are disabled by default: the flag is 0, so the guarded
// code paths are compiled out and their sources are left out of the build (targets.py reads
// the same defaults). A build may set XTRAP_ENABLED=1 / IBUV_ENABLED=1 to restore them.
#ifndef XTRAP_ENABLED
#define XTRAP_ENABLED 0
#endif

#ifndef IBUV_ENABLED
#define IBUV_ENABLED 0
#endif

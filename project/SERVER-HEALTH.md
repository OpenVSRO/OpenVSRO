# Native server health indicator

All eight native server modules share the indicator implemented in
`project/server_health.h` and drawn in `project/server_workspace.h`. It runs inside
each original executable and does not change reconstructed object layouts or wire
records.

* Loading: the actual startup stage is still in progress. Opening the process,
  connecting SQL, receiving certification, or opening the listen port alone is
  insufficient for Ready.
* Ready: InitLocalData, OnLocalDataInitialized and monitor setup returned success,
  with no recorded health failure and no lost certification-parent connection.
* Offline: the certification-parent connection is unavailable, or shutdown was
  requested. A restored parent returns an already initialized service to Ready.
* Error: an explicit startup, ODBC connection/query, listener, certification or
  overlap-job failure was reported. The first cause survives later completion
  messages and shutdown. Restarting the process starts a fresh status.

The header also shows the observed database state. Connected means the ODBC
session pool connected successfully; it is not a periodic SQL heartbeat. Not used
yet means no successful database-session opening has been observed. Network-only
modules are not marked Error just because they do not open SQL sessions.

The header and footer show the stage and reason. Detailed startup/packet/SQL logs
remain in the existing report. Connection failure summaries include SQLSTATE and
the native error number when available; health records contain no connection
strings, credentials, raw SQL or packet payloads.

Each process writes `Report/<executable>-<PID>.health`. These bounded INI-format
records are replaced atomically on state changes and retained when startup fails
before the GUI is created or the process exits. Server Manager matches the report
to the exact instance path and PID and displays Loading / Ready / Offline / Error
in its existing status pills. Executables without a native health report, including
SMC and certification, retain a process-level Running status.

The legacy log uses the fatal flag for normal successful messages. The indicator
does not classify arbitrary log severity as Error. Required local-file/database
loader failures are captured by their failed initialization stage; optional file
probes and end-of-data SQL returns are not independently treated as failures.

Validation belongs to `build.ps1 -Target native_tests`: readiness gating, connected
SQL before readiness, offline during completion, reconnect, and sticky first-cause
errors. These tests do not establish gameplay, map or database content correctness.

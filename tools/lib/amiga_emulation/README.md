# amiga_emulation: running scripts in Amiberry

The library `tools/lib/amiga_emulation` (header `amiga_emulation.h`, the
authoritative description of the interface) and the tool
`tools/amiga_run` start AmigaDOS scripts in Amiberry for the emulator
tests. This file is for developers of the library and of the test
runners. What a user sets up locally (Amiberry, ROMs, hardfiles, the slot
limit and how to change it): `AMIGA-EMULATION-SETUP.md` in the repository
root. The test suites that use it: `tests/README.md`.

## Usage

`tools/lib/amiga_emulation` runs AmigaDOS scripts in Amiberry – without a
window, isolated (own working directory, own XDG directories, read-only
hardfile), hence also in parallel: `amiga_emulation_start()`
(configuration = the machine's template plus changes, script, time
limit; machines: `a1200` = `default.uae`, `a500` = `a500.uae` with
Kickstart 1.3, `a500-68010`, `a500-204` = `a500.uae` as an A500+ with
Kickstart 2.04, `a600` = `a600.uae`),
`amiga_emulation_command()` (control socket of Amiberry, e.g.
`SCREENSHOT`, `READ_MEM`), `amiga_emulation_join()`. The script sees its
directory as `TEST:`. By hand with `amiga_run`
([`tools/amiga_run/README.md`](../../amiga_run/README.md)):

```
echo 'Version >TEST:v.txt' | build/amiga/host/tools/amiga_run/amiga_run -
```

`--log` writes Amiberry's own log into `amiberry.log` of the working
directory (e.g. with `--set log_illegal_mem=true`: every access to
unmapped memory as `Illegal bget at ADDRESS PC=...`).

Requirement: Amiberry ≥ 8.6 in `PATH` (checked with `amiberry --version`
at every boot, `amiga_emulation_version_check`; a restored snapshot was
made by the same program), Kickstart ROM and hardfiles in
`amiga-emulation/` (`AMIGA-EMULATION-SETUP.md`).

Amiberry's home directory: every session runs with `AMIBERRY_HOME_DIR`
set to `amiberry-home/` in the slot directory (beside the `slot-K/`
directories, below), one for all sessions, made empty by the first and
kept. Without it Amiberry uses `~/Amiberry` and computes CRC32 and SHA-1
of every file in `~/Amiberry/ROMs` at every start (the fresh XDG
configuration has no `amiberry.conf` that would remember the scan):
about 40 % of a trivial session, measured 2026-12-05 (below). In its
own home Amiberry finds only what it puts there on its first start (its
AROS ROMs, empty folders); the sessions name their ROM and media in the
configuration and need nothing of the user's home. Two first sessions
at the same moment may both write the AROS ROMs; the sessions do not use
them. The snapshots taken with `~/Amiberry` are not restored
(`SNAP_FORMAT` 3, below).

Measured 2026-12-05 (a1200, restored, `Version >TEST:v.txt` by
`amiga_run`, load average about 3): 1.0 to 1.1 s with `~/Amiberry` (61
ROM files), 0.6 s with the own home; six such runs at a time, median 1.4
s and 1.0 s.

## Session states

`amiga_emulation_join()` returns the state of a session
(`enum amiga_emulation_status` in `amiga_emulation.h`):

* `done`: the script ran to its end (`TEST:run.done` was written);
* `timeout`: killed at the time limit;
* `halt`: killed after Amiberry had halted the emulated CPU (a double
  fault, a jump to no memory: it never runs again), before the time
  limit; the supervisor asks for the CPU's registers once a second and
  takes three equal answers with interrupt mask 7 for a halt;
* `exited` (`exited early`): Amiberry ended before the script did;
* `failed`: the run could not be handled (also: Amiberry refused the crash
  check, below);
* `crash`: ended by the crash check, about `params.crash_grace` seconds
  after the job's first crash, before the time limit.

Without an executable `amiberry` in `PATH` (or the program that
`amiberry=` names) `amiga_emulation_start` fails at once with
`amiberry not found in PATH`, before it makes anything, like for a
missing ROM or hardfile: the runners end such a run as skipped (exit
status 77), not as a session that `exited early`.

With `AMIGA_EMULATION_TIMEOUT_STATE=1`, a session that ends by `timeout`,
`halt` or `crash` leaves `timeout.txt` in its working directory (how it
ended, the line `crash:` of a recorded crash, CPU registers, whether the
CPU is halted, its threads) and the machine's
state (`timeout.uss`, `timeout.uae`); `AMIGA_EMULATION_LOG=1` (as
`--log`) writes Amiberry's log into `amiberry.log` there. The test
presets `emulator`, `all` and `bug-orig` set both.

**The hang check** (`params.hang_after`, in seconds, 0 = off; the pass key
`hang_after=` of the corpus runner): for a job that is expected to hang (the
original's bug) the time limit would be the whole wait. In snapshot mode the
supervisor takes a signature of `TEST:` and of the writable mounts once a
second from the start of the job (a hash of path, kind, size and
modification time of every entry), and a job whose signature has not
changed for `hang_after` seconds ends the session like the time limit does:
the machine is paused, then the state `timeout`, the screenshot,
`timeout.txt` (with the line `hang:`) and `amiga_emulation_get_stats(...).hung`.
A hang writes nothing: an endless loop, a wait that never ends, a
dead-end alert (Software Failure) that stays about 10 s before the machine
reboots and runs the job again, so the files are those a run to the limit
leaves (the observation of the original's crashes agrees with the recorded
one). A cold boot is silent, so there is no check without snapshot mode. A
job that writes now and then is not a hang; one that computes for longer
than `hang_after` without writing is: set the time above the longest silence
of the job plus what a loaded host adds (`tests/README.md`, "Recorded
originals", uses 6 s for the original's compile and crash).

**The crash check** (needs Amiberry 8.5; `amiga_emulation.h`, "The crash
check"): the supervisor arms Amiberry's exception mask (`PAUSE`, `MONITOR
exception-mask cfc`: the vectors 2-7, 10 and 11; `RESUME`) before the job
can run: after a restore before it writes `SNAP:job.script`, in a booted
session as soon as Amiberry answers (not in the first-save boot, whose
saved state must not depend on the debugger). Once a second, with the halt
check, it asks `DEBUG_STATUS`; at a stop it reads the exception (`MONITOR
exception`) and the current task's trap code and name (`READ_MEM`) and lets
the CPU go on (`DEBUG_CONTINUE`). A fault in supervisor mode, or one whose
task's trap code is in the Kickstart ROM ($F80000-$FFFFFF: the guru, dos's
"Software Failure" requester), is a crash; a trap code in RAM is the
program's own handler. A stop before the job has started (`SNAP:started`,
or `TEST:run.started`, which the script of a session without `SNAP:`
writes first) is the system's, e.g. the CPU detection of a 68000 boot (one
illegal instruction). The same second it reads exec's `LastAlert`
(ExecBase+$202) and the long at 0 (`HELP` while an alert passes through
the reset, its code at $100) and compares them with their values at the
job's start: a new alert with bit 31 set, or with a code below $100
(Kickstart 1.3 stores the bare vector), is a dead-end alert and a crash; a
recoverable alert (from $100, bit 31 clear) is one only with
`params.end_on_alert`. The first crash is recorded
(`amiga_emulation_get_stats`: `crashed`, `vector` or `alert`, `pc`,
`fault_address` of a bus or address error, `task`, the task's `ln_Name`,
e.g. `Initial CLI` for a program the job's shell runs), the machine runs on for
`params.crash_grace` seconds (default `AMIGA_EMULATION_CRASH_GRACE`, 2), so
that the job's output of the requester is still written, then the session
is paused and ends with the state `crash`, the screenshot and, with
`AMIGA_EMULATION_TIMEOUT_STATE=1`, `timeout.txt` (`end: crash` and the line
`crash: vector 5 at PC 40026782, task "Initial CLI"`). The job's end within
the grace gives `done` with the record kept; the time limit, the hang check
or the halt check within it give `crash`. `snapshot.log` has the record and
the number of stops the session let go on. An Amiberry that refuses the
exception mask ends the session `failed`, naming its reply and Amiberry
8.5. `params.crash_check = 1` turns the check off for a session (no mask,
no poll: the session ends as without it). `AMIGA_EMULATION_CRASH_CHECK`
sets the mode of the others: `on` (ends sessions), `record` (detects and
records, the session ends as without the check: for measuring which
sessions crash, e.g. after an Amiberry update), `off`; unset is
`AMIGA_EMULATION_CRASH_CHECK_DEFAULT` (`on`).

`params.hang_arm` (the pass key `hang_from=run`) starts the check only when
a file exists (a host path in a writable mount) and counts the silence from the
second it appeared: the runners name the file the first program run
creates, so a compile that is silent for long on a loaded host is never a hang.
A file that never appears: no hang check, the time limit.

## Slots: how runners wait

The limit of simultaneous sessions, its file and variable are described
in `AMIGA-EMULATION-SETUP.md`. How the library applies it:


The limit is hard: every session holds a slot, from its start until its
end. The session's supervisor process holds it, not the runner: it is
free again as soon as the session has ended, also while the runner
still waits for an earlier session before it joins this one. A runner
that runs several sessions at once (`parallel=`) waits for a slot only
while it has no session of its own that it has not freed yet (one that
has ended but is not joined counts); if no slot is free for a further
one, it tries again every half second and collects meanwhile those of
its sessions that have ended, so it takes the next slot that any runner
frees. Two runners cannot block each other: every session ends at its
time limit on its own and frees its slot. A runner thus runs as many
sessions at once as it gets slots, at least one, and its sessions may run
one after the other.

## Snapshot mode

A session with a slot does not boot: it starts Amiberry from a savestate
of the booted system, taken when the system waits for its job
(`tools/lib/amiga_emulation`, `amiga_emulation.h`). Measured 2026-11-20
(a short script, the host under load): a cold boot to the end of the
script takes about 3.6 s on the a500, 1.2 s on the a500-204 and 1.4 to
2.5 s on the a1200, a restore from the snapshot 0.8 s on the a500 and the
a500-204 and 1.0 to 1.5 s on the a1200; without a window Amiberry runs
the machine as fast as it can. `AMIGA_EMULATION_SNAPSHOT=0` in the environment
(or `amiga_run --cold`) turns it off: every session boots as before
(so does `AMIGA_EMULATION_MAX=0`: without a limit there are no slots).

* **Per-slot directories** `slot-K/` next to the lock files: Amiberry
  keeps the host paths of the mounted directories in the savestate and
  restores a drive only if the configuration names the same path (since
  8.6.2, after resolving links, so a link does not do). A session thus
  mounts fixed paths of its slot, and on a restore its own directories are
  bind-mounted there: its `TEST:` on `slot-K/test`, its mount I on
  `slot-K/mnt-I` (also the read-only ones). The mounts are in a mount
  namespace of the Amiberry process, without root: no other process sees
  them, and they end with it. This needs Linux with unprivileged user
  namespaces; where they are not allowed every session boots cold
  (`cold: no mounts of its own` in `snapshot.log`). An extra volume `SNAP:` (`slot-K/ctl`) holds the waiter
  and the job. At the end of the session these directories and `SNAP:`
  are removed; only the snapshots `slot-K/snap-OWNER-ID-KEY.uss` stay (about
  0.6 MB on the A1200, 80 KB on the A500), the 24 most recently used per
  slot over all owners (`AMIGA_EMULATION_SNAP_KEEP`; e.g. 12 slots × 24 ×
  0.6 MB is at most about 170 MB). The tests of one build directory ask
  for about a hundred configurations (2026-11-23: 104 ids), most of them
  used by one test only; those get no snapshot (below), so the shared
  ones are not pushed out. The pruning also removes
  the snapshots of build directories that are gone or no longer tested.
* **The first session** of a configuration in a slot boots cold, with
  empty directories at those paths: `TEST:run.script` is a
  fixed prologue (AmigaDOS 1.3 syntax) that writes `SNAP:ready` and runs
  `SNAP:waitjob`, a 68000 program (`tools/lib/amiga_emulation/waitjob.s`,
  dos.library V0, polls `SNAP:job.script` every 40 ms). The session's
  supervisor saves the state then, ends that Amiberry and restores the
  new state like every later session. So the first session per slot and
  configuration takes a cold boot plus about 2 s; with N slots up to N
  sessions per configuration boot – once per build directory, not per
  ctest run (the life cycle below).
* **A configuration used once** gets no snapshot: a session whose slot
  has none saves one only if another session of the same owner and
  configuration id started within the last 10 minutes
  (`AMIGA_EMULATION_SNAP_SHARED_WINDOW`) in any slot. The library keeps
  the time of the last start per owner and id as the modification time
  of an empty file `use-OWNERHASH-ID` in the slot directory
  (`amiga_emulation_snapshot_shared`). Without such a start the session
  boots with the prologue and the job already in `SNAP:`, saves nothing
  and runs the job in the booted machine (`snapshot=single` in the
  statistics; the halt and hang checks work as after a restore). The
  sessions of a shared configuration follow each other closely in a ctest
  run, the configuration of a single test is used once per run: it boots
  every time (a cold boot costs 0.5 to 3 s more than a restore) and never
  pushes the snapshots of the shared ones out of the slots. A test run
  again within 10 minutes counts as shared and gets its snapshot.
* **A session with a graphics card** (a change `gfxcard_size=`, so also
  `amiga_emulation_rtg`) always boots cold: a snapshot does not hold the state of
  the card (after a restore `uaegfx.card` is missing, or the first program that
  ends takes a line F exception in the ROM of the UAE).
* **No clipboard sharing** (`clipboard_sharing=false` in `default.uae`): with
  it a process of the UAE loads `clipboard.device` in the background. When a
  program provokes an expunge of unused libraries at that moment (the original
  blitz2 asks for 256 MB at its exit), Kickstart 3.1's `ramlib` can free the
  device's segments twice: alert 81000005 (#1415).
* **The job** (`SNAP:job.script`) writes a file to `TEST:` and deletes
  it again, then (only if that worked) writes `SNAP:started`, sets the clock
  (`SetClock LOAD`; on the A500 machines a `DATE` line with the host's
  time, `SetClock LOAD` takes 1.8 s there) and executes the test's
  script. During the session `TEST:run.script` is the prologue; at the
  end it is the test's script again, as without snapshot.
* **The key** of a snapshot (`amiga_emulation_snapshot_key`) is a hash
  of everything the booted state is made from:
  * the effective configuration: the machine's template with the
    machine's and the test's changes, without comments, the media by
    their real paths, and the slot's own paths (`TEST:`, the mounts,
    `SNAP:`) replaced by a placeholder, so neither the slot nor the
    session's directories change the key, but every other line does
    (CPU, memory, chipset, ROM, a mount's volume or access);
  * the machine's name;
  * the identity of every medium of the configuration – the Kickstart
    ROM, `kickstart_ext_rom_file`, `cart_file`, `flash_file`,
    `floppyN`, `cdimageN`, the image of every `hardfile2` line – and of
    `rom.key` beside the ROM and of the Amiberry program: real path,
    device, inode, size, modification time. Not a hash of the content:
    the hardfiles have several MB each, which would cost every session more
    time than the restore; a change through the file system changes the
    time, a copy the inode;
  * the prologue, the waiter and a version of the library's way of
    making a state (`SNAP_FORMAT` in `amiga_emulation.c`, counted up when
    a change there makes older states unfit and the rest of the key does
    not show it).

  A new hardfile, ROM, template or Amiberry thus gets new snapshots by
  itself.
* **The configuration id** (`amiga_emulation_snapshot_config_id`) is
  what the session asks for: the machine, the test's changes and the
  mounts' volumes and access (not their directories). The file name has
  both, `snap-OWNERHASH-ID-KEY.uss`; when a session saves a new state, the
  owner's snapshot of the same id with another key in that slot is
  removed (`amiga_emulation_snapshot_drop_stale`, "removed 1 stale
  snapshot" in `snapshot.log`): it was made from inputs that have changed
  since and would never be restored again. So is a snapshot of the
  owner with the older name without id (`snap-OWNERHASH-KEY.uss`).
* **The owner** of a snapshot is the build directory whose tests saved
  it: `AMIGA_EMULATION_OWNER` in the environment, which CMake sets for
  every test that runs the emulator (labels `emulator`, `originals`,
  `oracle`; the top-level build directory, also for the host
  side's emulator tests and the tests of the BASIC test model;
  `cmake/emulation-queue.cmake`). The file name
  has a hash of it, the id and the key, `snap-OWNERHASH-ID-KEY.uss` (16
  hex digits each); a session restores only snapshots of its own owner.
  Without the variable (e.g. `amiga_run` by hand) the owner is "none"
  (hash `0000000000000000`). Snapshots are not shared between build
  directories or worktrees (each builds its own waiter and may have its
  own state of this code).
* **The life cycle:** a snapshot is made by the first session of its
  configuration, owner and key in a slot – right after the cold boot,
  before the job exists and with empty directories at the slot's paths,
  so it holds no state of any test; it is never saved again after a job.
  It is kept across ctest runs and restored by every later session with
  the same owner, configuration and key, in this and later runs (a
  restore touches it). It is discarded when
  * an input of the key changes: the next session of that configuration
    in the slot finds no snapshot with its key, boots, saves and removes
    the stale one (above);
  * a restore of it fails (above);
  * the slot's pruning drops it, the 24 most recently used per slot
    staying;
  * by hand: `amiga_run --purge-snapshots [BUILDDIR]` removes the
    `snap-*`/`save-*` files and the marks (`.nostart`, `use-`) of one owner
    in all slots and nothing else
    (`amiga_emulation_snapshot_purge`; without `BUILDDIR`
    `$AMIGA_EMULATION_OWNER`, unset the snapshots without owner; no slot
    directory yet is not an error), e.g. after a change of this code that
    the key does not see and before `SNAP_FORMAT` has been counted up.
    A session of that owner that runs meanwhile and whose snapshot goes
    away falls back to a cold boot.

  A restored session sees its own `TEST:` and mounts through the slot's
  links, made anew for every session, and `SNAP:` is emptied before
  every start, so nothing of an earlier session reaches it.
* **A restore that fails** (no `SNAP:started` within 15 s, also when
  `TEST:` takes no file, or Amiberry ends) is dropped and the session
  boots cold without snapshot. The state file is removed when Amiberry
  ended or booted instead (it cannot load it). Without a start in time
  (a restore on a busy host can be that slow, but some saved states never
  start: seen 2026-11-23 in two slots, each restore lost 15 s):
  * a state the session has just saved is removed and saved again, from
    a new cold boot; at most `AMIGA_EMULATION_SNAP_SAVES` (2) saves per
    session, then it is removed and the session boots cold;
  * a state an earlier session saved stays the first time, with an empty
    mark `snap-…uss.nostart` beside it, and the next session tries it
    again; if that restore gets no start either, the state and the mark
    are removed and the next session saves anew. A restore that starts
    removes the mark (`amiga_emulation_snapshot_no_start`).

  So no slot keeps a state that always falls back. A state file that does
  not begin as a savestate (`ASF `) is removed before the restore; the
  session saves anew. A test mount called `SNAP` also means a cold boot.
  The library's tests shorten the 15 s with
  `AMIGA_EMULATION_SNAP_RESTORE_GRACE` (seconds) for the restores that
  are to fail.
* **The supervisor:** every session (also without snapshot) is driven by
  a process of its own that the library forks at the start: it starts
  Amiberry, saves and restores, falls back, ends the session at
  `TEST:run.done` or at the time limit. The progress of a session thus
  does not depend on when its runner joins it (a runner joins its
  sessions in start order; before, a first session sat idle at
  `SNAP:ready` while the runner waited for an earlier one and could run
  out of time without its job). The time limit counts from the start of
  the Amiberry that gets the job (boot or restore included); a restart
  (the restore after the save, a fallback) starts it again.
* `snapshot.log` in the work directory tells what the session did
  (restore, cold boot and save, a failed restore) with the seconds since
  its start.

Removing `slot-K/snap-*.uss` (while no tests run) is always safe: the
next session per slot boots and saves again. Snapshots of older names
(`snap-KEY.uss` from before the owner, `snap-OWNERHASH-KEY.uss` from
before the configuration id) are never restored; the pruning removes them
over time, the owner's own ones its next save in the slot.

## Machine a500: what runs there

The files and the configuration of the machines are in
`AMIGA-EMULATION-SETUP.md`; this is what the library and the tests do
under Kickstart 1.x.

* **AmigaDOS 1.3 in scripts:** the redirection must follow the command
  name directly (`Echo >TEST:x "text"`; `Echo "text" >TEST:x` takes
  `>TEST:x` as an argument and asks for the volume `>TEST`, which blocks
  the run); there is no `>>` (append), no local variables (`$RC` stays
  text), only `If WARN`/`ERROR`/`FAIL` for the return code. The end mark
  of `amiga_emulation` is written in this form.
* **What runs there** (checked 2026-10-30): the CD's blitz2 2.10 with
  TED 1.1 starts, and so do the reference blitz2 1.95 and the reference
  TED 1.1 (assembled with `-kick1hunks`: Kickstart 1.x's LoadSeg knows no HUNK_DREL32, vasm's
  default for relocations); programs compiled elsewhere (e.g. by a
  bug-orig run on the A1200) run. The port's `blitz2` starts too since
  #936 (before, it stopped with "utility.library failed to load":
  libnix20's division helpers made its startup open utility.library,
  which Kickstart 1.x lacks; now it is linked with libnix13 and libgcc,
  `cmake/checklink-ks13.cmake`); checked 2026-10-30: compiling an
  executable and COMPILE/RUN give the same log, output and executable as
  the CD's blitz2 2.10. Programs linked with libnix20 (the toolchain's
  default with `-noixemul`) crash at start; libnix13 works.
* **The bug-orig harness** runs there (machine= / `; @machine`, `tests/README.md`,
  "bug-orig"): the session script in 1.3 syntax with `rcput` for the
  `rc=N` lines, tedstub and its edstub frame with Kickstart 1.2
  functions only, reqtrap linked with libnix13, patching only
  AutoRequest and calling the program itself (LoadSeg; only machine code
  programs - the BCPL commands of `C:`, e.g. `C:Version`, crash called
  that way). Not on 1.x: the gate of corpus_req (reqclosetest,
  reqclose: V36), inject and wbrun (`CreateMsgPort`, `CreateIORequest`,
  `CreateNewProcTags`, `RunCommand`, `CacheClearU`, libnix20 with
  utility.library). A command that cannot be loaded ("file is not an
  object module") ends the script on 1.3 despite `FailAt`: the session
  runs into its timeout.

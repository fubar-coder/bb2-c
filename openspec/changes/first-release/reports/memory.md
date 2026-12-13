# The release from floppy on a 1 MB A500 (task 4.3, design D6)

2026-12-13, worktree of `first-release` (the packages of the target
`release-packages` at the state of the emulator tests, work disk 312 and
Extras disk 1177 blocks free). For the coordinator: the user's answer B
depends on it.

## What ran

The session of `release_start_a500` (`tests/release/emulator.cmake`,
MODE start; tasks 4.1, 4.2, 4.6) on the machine `a500` (68000,
Kickstart 1.3, Workbench 1.3.5 hardfile, booted cold; the template's
`cpu_speed=max` and `floppy_speed=100`), the work disk in `DF0:` and the
Extras disk in `DF1:`, `Assign Blitz2: BB2C:`: blitz2 started from the
floppy, the version requester answered, a three-line program typed,
saved to `TEST:`, COMPILE AND RUN (it writes `BB2C release` to a file;
`defaultdbug` is loaded from the floppy at this compile and shows "End of
Program"), a program with a runtime error typed, saved, COMPILE AND RUN
(the window "Blitz Debugger" opens at the error, END), QUIT; then
`BB2C-Extras:blitz2-compiler` compiles a source from `TEST:` and the
program prints `BB2C release`. Two memory configurations, each run once
with `cmake -DMODE=start -DMACHINE=a500 -DSET=... -P
tests/release/emulator.cmake`:

| Configuration | Settings | Result |
|---|---|---|
| 512 KB chip + 512 KB slow (the memory test's) | `chipmem_size=1`, `bogomem_size=2` | passed: every step, both programs' output, the debugger window |
| 1 MB chip only | `chipmem_size=2`, `bogomem_size=0` | passed: the same |

The times (emulated, at the template's `cpu_speed=max`, not at real A500
speed; the limits of design D10 are for real speed): start to the idle editor 48 s, the first
COMPILE AND RUN 12 s, the second to the debugger window 8 s, the editor
session 95 to 96 s, in both configurations.

## Free memory (memdrv samples, bytes, chip + other)

| Point | 512 + 512 KB | 1 MB chip |
|---|---:|---:|
| the version requester of the start (`requester`) | 251,976 | 252,008 |
| the file requester of the first SAVE (`filerequester`) | 239,544 | 239,576 |
| the file requester of the second SAVE, after the first COMPILE AND RUN with `defaultdbug` loaded | 187,392 | 187,448 |
| the lowest point before that sample (`lowtotal`, the first COMPILE AND RUN) | 154,064 | 153,872 |

So the release runs from the floppy on 1 MB in both layouts, with about
150 KB left at its lowest point in this session (small programs, two
drives). Not measured here: large sources and many user libraries (the
memory test `memory_a500` covers a 884-line source on 512 + 512 KB from
the hard disk; #1282's DUNGENPAL needs more than 1 MB in the port and the
original, decisions `tasks/1282-remeasure.md`). The ReadMe's
requirement line (`cmake/release/ReadMe.in`, "Requirements") is written
as answer B (a) words it for this case; the coordinator confirms it with
the user before task 2.3 is ticked.

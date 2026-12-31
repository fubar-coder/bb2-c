# The test for a SetInt routine (task 1.3)

Evidence for D7 of [design.md](../design.md), run on the emulated Amiga on
2026-12-30. It is not the implementation and no test of the build.

**Result:** A7 between `SysStkLower` and `SysStkUpper` recognises a SetInt routine
on every machine run, from the Shell and the Workbench, in Amiga and in Blitz mode.
**One exception:** while the program is in exec's `SuperState()`, interrupts run on
the program's own stack, and the test takes the routine for the main program.

## Running it

It needs a finished build of the preset `amiga` and the emulator data.

```
cmake -DBUILD=build/amiga -DWORK=/tmp/setint -P openspec/changes/archive/2026-12-31-seterr-scope/prototype-setint/run.cmake
```

`-DPROGRAMS=ranges,scenario` and `-DMACHINES=REGEX` select runs. The results are in
`WORK/MACHINE/PROGRAM/test`. The CPU runs at its real speed without JIT.

| Program | Content |
|---|---|
| `ranges.bas.in` | A7 and the stacks, in the program and in routines on three interrupt levels |
| `scenario.bas.in` | the scenario of the task, with the runtime of task 1.1 from `../prototype` |
| `control` | the same source without the test for the system stack |
| `superstate` | the same source, two interrupts per pass in `SuperState()` |
| `flag` | as `superstate`, but a flag set by the routines in place of the range |
| `smallest.bas.in` | the smallest program for the exception |

Each runs with and without runtime error checking, from the Shell and as Workbench
starts a tool (`memdrv`), first in Amiga mode, then in Blitz mode (`smallest`: from
the Shell in Amiga mode only).

## The ranges

"In the routine" is the lowest and highest A7 of all routines and of subroutines
they call by Gosub, over all four runs of a machine and both modes. The A7 of the
program is that of the unchecked run in both modes: Blitz mode changes none of these
values.

| Machine | SysStkLower | SysStkUpper | In the routine | Program, Shell | Task's stack, Shell | Program, Workbench | Task's stack, Workbench |
|---|---|---|---|---|---|---|---|
| Kickstart 1.3, 68000 | 00CFE800 | 00D00000 | 00CFFE6C-00CFFFB0 | 00C2FDE4 | 00C0737C-00C079BC | 00C3A514 | 00C356FC-00C3A51C |
| Kickstart 1.3, 68010 | 00CFE800 | 00D00000 | 00CFFE64-00CFFFAE | 00C2FDFC | 00C0737C-00C079BC | 00C3A52C | 00C35714-00C3A534 |
| Kickstart 2.04, 68000 | 00C00D08 | 00C02508 | 00C02368-00C024B2 | 00C3FFD4 | 00C3B1C0-00C3FFE0 | 00C4A72C | 00C45914-00C4A734 |
| Kickstart 3.1, 68000 | 00C00DA0 | 00C025A0 | 00C023FA-00C0254A | 00C48D44 | 00C43F30-00C48D50 | 00C5349C | 00C4E684-00C534A4 |
| Kickstart 3.1, 68020 | 40000AA8 | 400022A8 | 400020FA-40002250 | 4004A4C4 | 400456B0-4004A4D0 | 40054C1C | 4004FE04-40054C24 |
| Kickstart 3.1, 68030 | 40000AA8 | 400022A8 | 400020FA-40002250 | 4004A4FC | 400456E8-4004A508 | 40054C54 | 4004FE3C-40054C5C |
| Kickstart 3.1, 68040 | 40000AA8 | 400022A8 | 4000211C-40002250 | 400A738C | 400A2578-400A7398 | 400B1AE4 | 400ACCCC-400B1AEC |

- **Size and place:** the system stack has 6144 bytes. On Kickstart 1.3 it lies
  above the program's stack, on 2.04 and 3.1 below it.
- **The task's bounds are no test.** From the Shell of Kickstart 1.3 the program's
  A7 lies outside `tc_SPLower`-`tc_SPUpper`, in the main program already.
- **Supervisor bit:** 0 in the program, 1 in every routine.
- **No master stack:** the M bit was 0 in every routine, also on 68020 to 68040.
- **The ends:** no A7 was equal to one of them. The highest in a routine is 80 bytes
  below `SysStkUpper`: the CPU's frame, exec's registers and the routine's own lie
  above it. A7 = `SysStkUpper` is possible only on an empty system stack, where no
  routine runs. In user mode the supervisor stack is empty: the first frame ends
  exactly at `SysStkUpper`. The program's A7 could equal an end only if its stack
  bordered on the system stack and were full or empty. It does not matter whether
  the ends count.
- **An interrupt in another one:** PORTS (level 2), VERTB (3) and EXTER (6), three
  deep. All are in the range.
- **An interrupt in exec:** in the ROM's code for `AllocMem` and `FreeMem`, inside
  `Supervisor()`, and while the program waits and exec idles in supervisor mode (not
  met on the 68010 and the 68030). All are in the range.

## The exception: SuperState()

`SuperState()` enters supervisor mode on the program's stack, so the CPU puts the
frame of an interrupt there. The routines started in that state were outside the
range, on every machine and in both modes (62,861 of 62,900 calls; the program marks
the state some instructions too long, and the others fall into those). `smallest.bas.in` in short:

```blitzbasic
SetInt 4
  MOVE.l a7,sp
End SetInt
MOVEA.l 4,a6
JSR -150(a6)              ; SuperState
MOVE.w #$8010,$dff09c     ; raise the interrupt
NOP
NOP
JSR -156(a6)              ; UserState
```

It gives, unchecked: Kickstart 1.3, 68000: A7 00C2B4A4 in the routine, system stack
00CFE800-00D00000. Kickstart 3.1, 68020: 40045B84, 40000AA8-400022A8.

**Effect** (`superstate`): the `SetErr` of the routine adds a record to those of the
program. Its Return or `Pop Gosub` removes it again, so the program found `topsp`,
its newest record and its handler unchanged in every pass, and the right handler
took every error. What remains is a written free record. Not shown by a run, but
following from the code: with eight handlers live the `SetErr` calls `AllocMem` in
an interrupt, which exec does not allow.

## The scenario

The main program repeats one pass: `SetErr`; a subroutine with a `SetErr`, a
Gosub and a block with a `SetErr`; a recursion with nine handlers, so that two
blocks of records are in use; an error in a procedure below two Gosubs; `ClrErr`;
the same without a handler outside. A pass has 18 checks of A7, A4, `topsp`, the newest record, its
block and, with checking, the list heads against passes without interrupts, and at
its end all bytes of both blocks. At the end an error must start the handler
registered before the last interrupts.

The routine on VERTB calls a subroutine with three `SetErr`, a block end, a
`ClrErr` and further Gosubs, and one that ends with `Pop Gosub` and `Goto`. In the
middle it raises EXTER, whose routine calls a subroutine with a `SetErr` as well.
The interrupted address is read from the CPU's frame. "In the runtime" counts the
vertical blanks that hit `SetErr`, the removal or `drop` of the main program.

Sum of eight runs per machine (both modes, Shell and Workbench, with and without
checking), 303 vertical blanks each:

| Machine | Passes | Errors taken | In the runtime | Refused operations | Differences | `control` |
|---|---|---|---|---|---|---|
| Kickstart 1.3, 68000 | 5175 | 10358 | 663 of 2424 | 29422 | 0 | 1 run failed, then a hang |
| Kickstart 1.3, 68010 | 5232 | 10472 | 677 of 2424 | 29352 | 0 | the first run hangs |
| Kickstart 2.04, 68000 | 5060 | 10128 | 770 of 2424 | 19392 | 0 | 4 runs failed |
| Kickstart 3.1, 68000 | 5038 | 10084 | 715 of 2424 | 19392 | 0 | 2 runs failed, then a hang |
| Kickstart 3.1, 68020 | 31571 | 63150 | 714 of 2424 | 19392 | 0 | 2 runs failed, then a hang |
| Kickstart 3.1, 68030 | 31563 | 63134 | 688 of 2424 | 19392 | 0 | 2 runs failed, then a hang |
| Kickstart 3.1, 68040 | 352994 | 705996 | 811 of 2424 | 19392 | 0 | 4 runs failed |

The refused operations differ on Kickstart 1.3 because the system stack lies above the
program's there: `drop` then always gets as far as the test.

- **scenario:** no difference anywhere.
- **control:** no run passed. Every mode that ended found a wrong `topsp` or record at
  one of the checks, on Kickstart 1.3 within the first three vertical blanks; the
  other runs hang the machine or the program, and the session's further runs are lost
  with it. The program does not count what only the free records and the routine see,
  so this is damage to the main program.
- **superstate, flag:** passed in all 56 runs each. In `superstate` the records were
  touched only in `SuperState()`, in `flag` never.

## What would close the exception

Decided in design D7: the range stays, `SuperState()` is a documented limit.

- **A flag counted up at the start of a SetInt routine and down at its end.** The
  program `flag` does this and refuses every operation, also in `SuperState()`. In
  checked programs runerrlib already keeps such a count (`supernest`, by `gosuper`
  and `gouser`); unchecked programs have none. The count has to go down behind the
  place where the debugger leaves a routine after an error. It does not see interrupt
  servers a program installs by hand; the range does.
- **Reading SR** works without a trap in user mode only on the 68000; from the 68010
  on it is privileged. It was not tried.

## Not run

- 68060: the emulated machine does not boot with it, not even for one `Echo`.
- Runs behind `RunErrsOff`, a run from the editor, real hardware.
- The value of the master stack pointer (only the M bit was read), and system
  software that moves the supervisor stack or uses a master stack.
- `ErrFail`, `End SetErr` and the hook of D5 in a routine, and a runtime error in a
  routine: the runtime of task 1.1 does not have the first two.
- Interrupt servers installed by hand, and audio or other interrupts that are no
  server chains.

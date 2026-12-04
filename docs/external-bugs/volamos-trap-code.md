# volamos 0.25.0: CPU exceptions are not delivered to `tc_TrapCode` (report)

Draft, not posted. To be posted at https://github.com/sidick/volamos by the
maintainer of this repository; the issue would carry `trap.c` of the
example at its end. Example project: `volamos-trap-code-example/`.

Title:

    fix(exec): deliver CPU exceptions (TRAP #n, divide by zero, ...) to the task's tc_TrapCode

Body:

---

## Summary

On AmigaOS a CPU exception of a task (`TRAP #n`, zero divide, `CHK`,
`TRAPV`, address error, illegal instruction, ...) enters exec's trap
handling, which calls the task's `tc_TrapCode` with the exception number
on the stack. volamos does not: `TRAP #1` ends the run with

    volamos: ...: unexpected CPU stop at 0x...: Trap { trap_num: 1 }

and exit status 98, and a zero divide ends it with "continuation stub
trapped ... with no pending continuation". `userdocs/Supported-Libraries.md`
documents the first ("A `TRAP` instruction is not delivered to
`tc_TrapCode`"); this report is for the request to implement it, and gives
a small reproducer for it.

It matters for programs that use traps as their error path. Blitz Basic 2
(the compiler of [bb2-c](https://github.com/fubar-coder/bb2-c)) compiles
runtime error checking to `TRAP #1` and runtime errors to `TRAP #0`, and
installs its own `tc_TrapCode`; every such program stops at its first
statement under volamos.

## Environment

- volamos 0.25.0 (`volamos-v0.25.0-x86_64-unknown-linux-musl.tar.gz` of
  the release), Linux x86-64
- `volamos --no-config --volumes-dir DIR trap`
- the program built with m68k-amigaos-gcc 16.2-rc27
  (`m68k-amigaos-gcc -noixemul -m68000 -O1 -o trap trap.c`)

## Reproduction

`trap.c` (68000, no libraries but exec and the C library) installs a
handler in `tc_TrapCode` of its own task. The handler is the one the RKM
describes (exec calls it in supervisor mode, the exception number is a
long word on the stack, the handler pops it and ends with `RTE`); it stores
the number and counts. The program then executes `TRAP #1`, and a
`DIVU.W` by zero.

    $ volamos --no-config --volumes-dir sys trap
    volamos: trap: unexpected CPU stop at 0x00003b7c: Trap { trap_num: 1 }
    exit status 98

    $ volamos --no-config --volumes-dir sys trap div     # only the DIVU
    volamos: trap: continuation stub trapped at 0x00000104 with no pending continuation (guest jumped to the trampoline stub directly, or ContinuationStack bookkeeping is out of sync)
    exit status 98

(`volamos.txt` of the example; the addresses depend on the build.)

## Expected

As exec does (RKM Libraries, "Exec Tasks", https://wiki.amigaos.net/wiki/Exec_Tasks,
the section on task traps; `exec/tasks.h`: `tc_TrapCode`): the exception ends in the task's
`tc_TrapCode` handler with the exception number on the stack. exec numbers
the vectors as the 68000 does, a `TRAP #n` is 32 + n. After the handler's
`RTE` the task goes on behind the instruction. Kickstart 3.1 on an A600
(Amiberry, 68000), same binary (`rom.txt` of the example):

    $ trap
    trap #1: count=1 number=33
    divu #0: count=2 number=5

    $ trap div
    divu #0: count=1 number=5

The handler of the reproducer stands for a program that handles its own
traps, as Blitz Basic 2 programs do.

## Actual

Neither exception reaches the handler: the first stops the run with exit
98, the second with the message above. The guest's vector table at address
0 is used for a `TRAP` if the guest wrote a vector there (documented in
`Supported-Libraries.md`), which is the 1.x idiom (`Supervisor()` plus a
vector write), not what a task with a `tc_TrapCode` does.

Address error on the 68000 (an odd word access) was not put into the
reproducer: its handler cannot return with `RTE` (the access would repeat).
In an earlier check a `Poke.w` to an odd address ended the run in
`unexpected CPU stop ... Illegal` (68000) or in the timeout (68010) with no
"Software Failure" requester.

## Impact

Every program with a trap-based error path cannot run: here, 135 of the
test programs of bb2-c (those with runtime error checking) stop at their
first statement, and every test that expects a runtime error (`TRAP #0`).

Nothing else was checked in the trap code of volamos; the lines above are
what was measured with 0.25.0.

# volamos 0.25.0: `exec.library/SuperState` and `UserState` are not implemented (report)

Draft, not posted. To be posted at https://github.com/sidick/volamos by the
maintainer of this repository; the issue would carry `super.c` of the
example at its end. Example project: `volamos-superstate-example/`.

Title:

    feat(exec): SuperState() and UserState()

Body:

---

## Summary

A program that calls `SuperState()` ends at once with

    volamos: super: unhandled library call: opcode 0xa000 at 0x... (candidates: ... exec.library/SuperState (-150) ...)

and exit status 98, on every `--cpu` from 68000 to 68020 (68030 to 68060
not tried). `Supervisor()` is implemented (`userdocs/Supported-Libraries.md`);
`SuperState`/`UserState` are not, and the message names `SuperState` (-150)
as a candidate.

## Environment

- volamos 0.25.0, Linux x86-64
- `volamos --no-config --volumes-dir sys --cpu 68000 super` (also
  `--cpu 68010` and `--cpu 68020`)
- the program built with m68k-amigaos-gcc 16.2-rc27
  (`m68k-amigaos-gcc -noixemul -m68000 -O1 -o super super.c`)

## Reproduction

`super.c`:

    ssp = SuperState();
    asm volatile("move.w %%sr,%0" : "=d"(sr));
    UserState(ssp);
    printf("SuperState returned, SR=%04x S=%d\n", sr, (sr >> 13) & 1);

    $ volamos --no-config --volumes-dir sys --cpu 68010 super
    volamos: super: unhandled library call: opcode 0xa000 at 0x00000e6a (candidates: ...)
    exit status 98

(`volamos.txt` of the example has the three `--cpu` values; `UserState` is
not reached.)

## Expected

autodoc `exec.library/SuperState`
(http://amigadev.elowar.com/read/ADCD_2.1/Includes_and_Autodocs_3._guide/node0241.html):
the call enters supervisor mode and keeps the user stack, and returns the
system stack pointer ("oldSysStack - system stack pointer; save this"; zero
if the system already is in supervisor state); `UserState(sysStack)` goes
back. Kickstart 3.1 (A600, 68000, and A1200, 68020, in Amiberry), the same
binary:

    SuperState returned, SR=2000 S=1

(`rom-68000.txt`, `rom-68020.txt`).

## Actual

The run ends at the call, exit status 98.

## Impact

Any program that enters supervisor state with `SuperState` stops. Found with Blitz Basic 2's
`environlib` (`libs/acidlibs/environlib.c:106` of
[bb2-c](https://github.com/fubar-coder/bb2-c)), which the programs built with runtime
error checking link: with `--cpu 68010` and up such a program
ends at start-up (with `--cpu 68000` it starts, since the library does not
call `SuperState` there).

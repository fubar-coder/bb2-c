# volamos 0.25.0: `SPCmp` condition codes

`spcmp.c` calls `mathffp.library/SPCmp` for seven pairs of FFP numbers and
prints the value in D0 and the condition codes right after the call.

    export PATH=/opt/m68k-amigaos-gcc-16.2-rc27/bin:$PATH
    m68k-amigaos-gcc -noixemul -m68000 -O1 -o spcmp spcmp.c
    volamos --no-config --volumes-dir sys spcmp

`rom.txt`: Kickstart 3.1 (`amiga_run --machine a1200`, `TEST:spcmp`),
expected. `volamos.txt`: volamos 0.25.0. The report is
`../volamos-spcmp-flags.md`.

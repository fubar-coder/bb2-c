# volamos 0.25.0: CPU exceptions are not delivered to `tc_TrapCode`

`trap.c` installs a `tc_TrapCode` handler, takes `TRAP #1` and a `DIVU.W`
by zero, and prints the exception number the handler got.

    export PATH=/opt/m68k-amigaos-gcc-16.2-rc27/bin:$PATH
    m68k-amigaos-gcc -noixemul -m68000 -O1 -o trap trap.c
    volamos --no-config --volumes-dir sys trap
    volamos --no-config --volumes-dir sys trap div

`rom.txt`: Kickstart 3.1, 68000 (`amiga_run --machine a600`, the program
and `TEST:trap`), expected. `volamos.txt`: volamos 0.25.0. The report is
`../volamos-trap-code.md`.

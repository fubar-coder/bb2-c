# volamos 0.27.0: `SuperState()` is not implemented

`super.c` calls `SuperState()`, reads SR and calls `UserState()`.

    export PATH=/opt/m68k-amigaos-gcc-16.2-rc29/bin:$PATH
    m68k-amigaos-gcc -noixemul -m68000 -O1 -o super super.c
    volamos --no-config --volumes-dir sys --cpu 68010 super

`rom-68000.txt` (`amiga_run --machine a600`) and `rom-68020.txt`
(`--machine a1200`): Kickstart 3.1, expected. `volamos.txt`: volamos
0.27.0 with `--cpu 68000`, `68010`, `68020`, `68030`, `68040`, `68060`. The report is `../volamos-superstate.md`.

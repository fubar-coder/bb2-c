# gcc 16.2-rc29: `-mregparm-stack-entry` and arguments in named registers

`named.c` has two functions with the same body: `sum` takes its arguments
in the registers of `-mregparm`, `named` in the registers its declaration
names (d0, d2, a1). `main.c`, compiled without register arguments, calls
both by plain prototypes, as a program that uses the stack convention
does.

    export PATH=/opt/m68k-amigaos-gcc-16.2-rc29/bin:$PATH
    m68k-amigaos-gcc -m68000 -Os -mregparm -mregparm-stack-entry -Wall -Wextra -S -o - named.c
    m68k-amigaos-gcc -m68000 -Os -mregparm -mregparm-stack-entry -c -o named.o named.c
    m68k-amigaos-gcc -m68000 -Os -noixemul -o prog main.c named.o
    volamos --no-config --volumes-dir sys prog

`-S` shows `_sum:` with `movem.l 4(sp),d0/d1/a0` in front of `"@sum":`,
and `_named:` directly on `"_d0d2a1@named":` (no load); no warning. The
run (volamos 0.27.0) prints

    sum   68
    named 8

where `named` should give 68 as well. The report is
`../gcc-rc29-regparm-stack-entry-named.md`.

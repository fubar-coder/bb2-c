# gcc 16.2-rc27: `sym+k` in an address register split in two instructions

`lea.c` has one function, `walk`: a table walked downwards from its end
(the shape of printlib's `makelong`). The loop starts at `tab + 10`, the
address `_tab+40`.

Compile with each toolchain and compare the assembler:

    /opt/m68k-amigaos-gcc-16.2-rc25/bin/m68k-amigaos-gcc -m68000 -Os -freorder-blocks-algorithm=simple -S -o lea25.s lea.c
    /opt/m68k-amigaos-gcc-16.2-rc27/bin/m68k-amigaos-gcc -m68000 -Os -freorder-blocks-algorithm=simple -S -o lea27.s lea.c
    diff lea25.s lea27.s

`-freorder-blocks-algorithm=simple` keeps the block layout of the two
compilers the same (rc27 lays out `-Os` code with STC), so the diff is
only this:

Expected (rc25):

    lea _tab+40,a2

Actual (rc27):

    move.w #40,a2
    add.l #_tab,a2

Without the option the pair is there as well, next to the layout changes.
To see the decision that keeps the pair:

    m68k-amigaos-gcc -m68000 -Os -freorder-blocks-algorithm=simple -S -o /dev/null -fdump-rtl-late_combine2-details lea.c
    grep -n 'original cost' lea.c.*r.late_combine2

The costs and the analysis are in `../gcc-rc27-lea-split.md`.

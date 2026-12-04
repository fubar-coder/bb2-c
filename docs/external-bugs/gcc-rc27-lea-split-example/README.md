# gcc 16.2-rc27: `sym+k` in an address register split in two instructions

`lea.c` has three functions; only `walk` shows the pattern (in the other
two the address is returned and gets `move.l #sym+k,d0` with both
compilers):

* `tab_end`: `tab + 10` returned
* `st_buf`: the address of a member of a static struct returned
* `walk`: a table walked downwards from its end (the shape of printlib's
  `makelong`)

Compile with each toolchain and compare the assembler:

    F="-m68000 -noixemul -Os -freorder-blocks-algorithm=simple -fomit-frame-pointer -ffixed-a3 -ffixed-a4 -ffixed-a5 -fno-toplevel-reorder -ffreestanding -fno-tree-loop-distribute-patterns -fno-strict-aliasing"
    /opt/m68k-amigaos-gcc-16.2-rc25/bin/m68k-amigaos-gcc $F -S -o lea25.s lea.c
    /opt/m68k-amigaos-gcc-16.2-rc27/bin/m68k-amigaos-gcc $F -S -o lea27.s lea.c
    diff lea25.s lea27.s

Expected (rc25), in `walk`:

    lea _tab+40,a2

Actual (rc27):

    move.w #40,a2
    add.l #_tab,a2

The costs are in `../gcc-rc27-lea-split.md`.

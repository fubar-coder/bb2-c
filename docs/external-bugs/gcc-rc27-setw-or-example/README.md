# gcc 16.2-rc27: low word replaced by a word from memory

`setw.c` has four functions (register-based calling convention through
`__asm__("d0")` so that the result is the whole function body):

* `setw_mem`: `(c & 0xffff0000UL) | *p`
* `setw_idx`: the same with an indexed source `p[(short)(c << 2)]`
* `setw_reg`: the same with the word in `d1`
* `setb_mem`: the byte form `(c & 0xffffff00UL) | *p`

Compile with each toolchain and compare the assembler:

    /opt/m68k-amigaos-gcc-16.2-rc25/bin/m68k-amigaos-gcc -m68000 -Os -S -o setw25.s setw.c
    /opt/m68k-amigaos-gcc-16.2-rc27/bin/m68k-amigaos-gcc -m68000 -Os -S -o setw27.s setw.c
    diff setw25.s setw27.s

The same with `-O2`. To see the combine decision:

    m68k-amigaos-gcc -m68000 -Os -S -o /dev/null -fdump-rtl-combine-details setw.c
    grep -n -B3 -A3 'rejecting combination' setw.c.*r.combine

Expected (rc25), `setw_mem`:

    clr.w d0
    or.w (a0),d0

Actual (rc27), `setw_mem`:

    clr.w d0
    moveq #0,d1
    move.w (a0),d1
    or.l d1,d0

`setw_idx`, `setw_reg` and `setb_mem` show the same change; the full
listings are in `../gcc-rc27-setw-or.md`.

`setw_union.c` has the same four functions in the form of the workaround
(the value read first, then written through a union); both toolchains
compile each to one `move.w` or `move.b`:

    /opt/m68k-amigaos-gcc-16.2-rc27/bin/m68k-amigaos-gcc -m68000 -Os -S -o - setw_union.c

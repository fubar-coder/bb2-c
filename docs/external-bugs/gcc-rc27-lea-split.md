# m68k-amigaos-gcc 16.2-rc27: address of a static object plus a constant built with `move.w #k,An` + `add.l #sym,An` instead of `lea` (draft, not posted)

Draft of a report for `AmigaPorts/m68k-amigaos-gcc` (the compiler is built
from `AmigaPorts/gcc`). Not filed. Example project:
`gcc-rc27-lea-split-example/`.

Title:

    gcc: rc27 -Os -m68000 builds `sym+k` in an address register with move.w + add.l instead of lea

Body:

---

## Summary

The address of a static object plus a constant offset that is kept in an
address register (for a loop, for example) was one `lea _sym+k,An` with
16.2-rc25. With 16.2-rc27 at `-Os -m68000` the code has `move.w #k,An` and
`add.l #_sym,An`, two instructions that cost more than the `lea` on a
68000.

## Setup

    $ /opt/m68k-amigaos-gcc-16.2-rc25/bin/m68k-amigaos-gcc --version | head -1
    m68k-amigaos-gcc (AmigaDev 16.2-rc25) 16.2.1b 20261010182711
    $ /opt/m68k-amigaos-gcc-16.2-rc27/bin/m68k-amigaos-gcc --version | head -1
    m68k-amigaos-gcc (AmigaDev 16.2-rc27) 16.2.1b 20261010182711

From the `.manifest` files of the two installations:

    m68k-amigaos-gcc  b9724f01717ed295a056dce1eb554bbf5d14aa4d  tags/v16.2-rc25
    m68k-amigaos-gcc  49b4fced528fdf1412ff10d0ca01be9928bdf5d5  tags/v16.2-rc27

Host: Linux x86-64.

## Symptom

Reproducer (`lea.c`; `walk` is the shape of the loop in the library that
showed it: a table walked downwards from its end):

    static const unsigned long tab[10] = { 1, 10, 100, /* ... */ 1000000000 };

    unsigned long walk(unsigned long v __asm__("d0"))
    {
        const unsigned long *p = tab + 10;
        unsigned long n = 0;

        while (--p >= tab) {
            while (v >= *p) {
                v -= *p;
                n++;
            }
        }
        return n;
    }

    m68k-amigaos-gcc -m68000 -noixemul -Os -freorder-blocks-algorithm=simple \
        -fomit-frame-pointer -ffixed-a3 -ffixed-a4 -ffixed-a5 \
        -fno-toplevel-reorder -ffreestanding -fno-tree-loop-distribute-patterns \
        -fno-strict-aliasing -S lea.c

The output of the two compilers for `walk` differs in one place:

    rc25                          rc27
    	lea _tab+40,a2            	move.w #40,a2
                                  	add.l #_tab,a2

(the rest of `walk` is identical). The same appears with plain
`-m68000 -Os` and with `-freorder-blocks-algorithm=stc`. It does not appear
with `-O1`, `-O2` or `-m68020` in this example; the reproducer was not
searched further for the conditions of the pattern.

In `acidlibs` of this repository (built with the options above, the three
places are in `libs/acidlibs/`): `printlib` `makelong` (the end of
`divisors[]`, `move.w #40,a2` / `add.l #divisors,a2`) and `_doprint`
(`PL_NUMBUFF` after `makelong`, `move.w #32,a0` / `add.l #pl+42,a0`),
`trackerlib` `mt_music` (`move.w #124,a2` / `add.l #...,a2`). rc25 has no
such pair in any of the libraries.

## Cost on a 68000

Cycles from the 68000 instruction timings (MC68000 User's Manual,
"Instruction Execution Times"): `lea (xxx).l,An` 12 cycles, 6 bytes;
`lea (d16,PC),An` 8 cycles, 4 bytes (an assembler may turn the absolute
form into this one for an object in the text section; the compiler
writes the absolute one); `movea.w #imm,An` 8 cycles, 4 bytes;
`adda.l #imm,An` 16 cycles, 6 bytes.

| form | cycles | bytes |
|---|---|---|
| rc25 `lea _tab+40,a2` | 12 (8 pc-relative) | 6 (4) |
| rc27 `move.w #40,a2` + `add.l #_tab,a2` | 8 + 16 = 24 | 4 + 6 = 10 |

Per execution: +12 against the absolute `lea`, +16 against the
pc-relative one. In the library benchmark of this repository
`bgfx.printnum` (`Print` of a Long) it is the +28 cycles of the two
places in `printlib`; `mt_music` runs once per frame of a playing module.

## Analysis

Not analysed in the compiler. The change is between the two tags; the
m68k cost computation was moved to tables in that range
(`AmigaPorts/gcc@fc80b92ea` to `AmigaPorts/gcc@3c75f97c5`), which is a
guess only, not bisected. The result looks like `lea sym+k` is no longer
chosen for a constant that fits in 16 bits and a symbol, and the two parts
are loaded separately.

## Expected

`lea _tab+40,a2` as in rc25: one instruction, cheaper and shorter by the
timings above.

## Workaround

None known that is better than the source of the library having a form
that makes the compiler emit the `lea` (for example another way to write
the address, to be tried; not done yet).

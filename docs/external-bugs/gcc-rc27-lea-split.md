# m68k-amigaos-gcc 16.2-rc27: `sym+k` with two instructions instead of `lea` (report)

Filed as https://github.com/AmigaPorts/m68k-amigaos-gcc/issues/465 (the
compiler is built from `AmigaPorts/gcc`); the issue carries `lea.c` of the
example at its end. Example project: `gcc-rc27-lea-split-example/`.

Title:

    gcc: rc27 -Os uses move.w + add.l instead of lea for sym+k

Body:

---

## Summary

With `-m68000 -Os`, rc25 loads the address of a static table plus a
constant into an address register with one instruction:

    lea _tab+40,a2

rc27 uses two:

    move.w #40,a2
    add.l #_tab,a2

The two instructions are slower and longer than the `lea`.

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

    unsigned long walk(unsigned long v)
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

    m68k-amigaos-gcc -m68000 -Os -freorder-blocks-algorithm=simple -S lea.c

The output of the two compilers differs in one place:

    rc25                          rc27
    	lea _tab+40,a2            	move.w #40,a2
                                  	add.l #_tab,a2

(the rest of `walk` is identical). `-freorder-blocks-algorithm=simple`
only keeps the block layout of the two the same (rc27 lays out `-Os`
code with STC); the pair is there with plain `-m68000 -Os` and with
`-freorder-blocks-algorithm=stc` too. It does not appear with `-O1`,
`-O2` or `-m68020` in this example; the reproducer was not searched
further for the conditions of the pattern. Where the address is only
returned (`return tab + 10;`), both compilers give one
`move.l #_tab+40,d0`.

In `acidlibs` of [bb2-c](https://github.com/fubar-coder/bb2-c) (built with the library options
`-m68000 -Os -freorder-blocks-algorithm=simple -fomit-frame-pointer
-ffixed-a3 -ffixed-a4 -ffixed-a5 -fno-toplevel-reorder -ffreestanding
-fno-tree-loop-distribute-patterns -fno-strict-aliasing`; the three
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
pc-relative one. In the library benchmark of bb2-c
`bgfx.printnum` (`Print` of a Long) it is the +28 cycles of the two
places in `printlib`; `mt_music` runs once per frame of a playing module.

## Analysis

Not bisected. Found by comparing the RTL dumps of the two compilers
(`-fdump-rtl-all`, `-fdump-rtl-late_combine2-details`) for `walk`, with
the command line above.

**Up to register allocation both compilers do the same.** IVOPTS starts
the pointer at `(sizetype) &tab + 40` (`-fdump-tree-optimized`), and
expand makes it

    (set (reg:SI 33 [ivtmp.32])
         (plus:SI (symbol_ref:SI ("tab")) (const_int 40)))

with a `REG_EQUAL` note `(const:SI (plus:SI (symbol_ref:SI ("tab"))
(const_int 40)))`. The insn stays like this until IRA in both. LRA
(`reload` dump) then splits it in both into `a2 = 40` (`*movsi_m68k2`) and
`a2 = a2 + tab` (`*addsi3_internal`), the two instructions above.

**The difference is in `late_combine2`.** It tries to put the two back
together into `a2 = tab+40`, which is the `lea`. It decides by the
costs of the insns:

    rc25: original cost = 20 + 6, replacement cost = 12; keeping replacement
    rc27: original cost = 4 + 22, replacement cost = 36; rejecting replacement

rc27 prices the single `lea` (36) higher than the two instructions
(4 + 22 = 26). On the 68000 it is the other way round: 12 cycles and 6
bytes against 24 cycles and 10 bytes (table above).

**Where the numbers come from** (`gcc/config/m68k/m68k_costs.cc`, the
table model that came between the two tags with `AmigaPorts/gcc@fc80b92ea`;
16 commits change that file between `m68k-amigaos-gcc-v16.2-rc25` and
`-rc27`). In `m68k_costs_engine`:

- `(const (plus (symbol_ref) (const_int)))` is the `CONST` case: the cost
  of a symbol, `IDX_SYMBOL`, 36 in the 68000 tables;
- `(plus (reg a2) (symbol_ref))` reaches the branch of `PLUS` for a
  `SYMBOL_REF` operand: `IDX_PLUS_OTHER + 4`, 18 + 4 = 22;
- `(const_int 40)` costs 4 in the log; not traced further.

The 68000's speed and size tables have the same values for
`IDX_SYMBOL` and `IDX_PLUS_OTHER`, so the comparison comes out the same
for both. Not checked why `-O2` has no such pair in this example: the
split is made by LRA, and the pair only stays when `late_combine2` sees
it.

**Still at the head of `AmigaPorts/gcc` `amiga16.2`** (08ece30462c,
2026-12-04, a `cc1` built from it; 0e70abc07e5 the same): the same pair
in `walk` (in `a1` instead of `a2`) and the same decision,
`original cost = 4 + 22, replacement cost = 36; rejecting replacement`.

A likely place for a fix is the relation of these two prices: a symbol
plus a constant as one operand should not cost more than adding the
symbol to a register.

## Expected

`lea _tab+40,a2` as in rc25: one instruction, cheaper and shorter by the
timings above.

## Workaround

None known that is better than the source of the library having a form
that makes the compiler emit the `lea` (for example another way to write
the address, to be tried; not done yet).

Note (not part of the filed report, AmigaPorts/m68k-amigaos-gcc#465):
bb2-c now has source forms that get the `lea` back at the two printlib
places (#1255), each checked by the disassembly:

* printlib `makelong`: the divisor table stored from the highest value
  down and walked from its start (`lea _divisors,a2`, `move.l (a2)+`).
* printlib `_doprint`: the cause there was not the address form. The
  loop-invariant pass moved `pl+42` out of the argument loop into a
  register, cse2 built the number buffer as that register + 32, and LRA
  split it (`-fno-move-loop-invariants` confirms it). `prtype1` now
  outputs the formatted text itself, which gives `lea _pl+74,a0`.
* trackerlib `mt_music`: the loop over the voices in frames without a
  new row gets the `lea` only when it runs from voice 3 down; upwards,
  every counter form either kept the split or replaced the counter by a
  `cmp.l #imm,An`. bb2-c keeps the original's order and the split: the
  `lea` would save 12 cycles per frame.

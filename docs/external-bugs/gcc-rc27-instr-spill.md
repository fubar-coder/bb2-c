# m68k-amigaos-gcc 16.2-rc27: pointer of an innermost byte-compare loop spilled to the stack with four address registers fixed (report)

Filed as https://github.com/AmigaPorts/m68k-amigaos-gcc/issues/461 (the
compiler is built from `AmigaPorts/gcc`); the issue carries `instr.c` of
the example at its end. Example project:
`gcc-rc27-instr-spill-example/`.

Title:

    gcc: rc27 -O2 spills an inner-loop pointer with a3-a6 fixed

Body:

---

## Summary

In a substring search with a byte-compare inner loop, compiled with
`-m68000 -O2 -fomit-frame-pointer -ffixed-a3 -ffixed-a4 -ffixed-a5
-ffixed-a6`, 16.2-rc27 loads one of the two loop pointers from the stack
and stores it back in every iteration. 16.2-rc25 kept both pointers in
address registers. With a6 left free both versions are fine.

## Setup

    $ /opt/m68k-amigaos-gcc-16.2-rc25/bin/m68k-amigaos-gcc --version | head -1
    m68k-amigaos-gcc (AmigaDev 16.2-rc25) 16.2.1b 20261010182711
    $ /opt/m68k-amigaos-gcc-16.2-rc27/bin/m68k-amigaos-gcc --version | head -1
    m68k-amigaos-gcc (AmigaDev 16.2-rc27) 16.2.1b 20261010182711

From the `.manifest` files of the two installations:

    m68k-amigaos-gcc  b9724f01717ed295a056dce1eb554bbf5d14aa4d  tags/v16.2-rc25
    m68k-amigaos-gcc  49b4fced528fdf1412ff10d0ca01be9928bdf5d5  tags/v16.2-rc27
    gcc (rc27)        cb2239b774322066ed3e164fada098f4e7da8600  tags/m68k-amigaos-gcc-v16.2-rc27

Host: Linux x86-64.

## Symptom

Reproducer: `instr.c` in the example directory (a function `instr` with a
case-sensitive and a case-insensitive search; the register arguments are
fixed with `__asm__("d0")`, `("d1")`, `("a2")`).

    m68k-amigaos-gcc -m68000 -O2 -fomit-frame-pointer \
        -ffixed-a3 -ffixed-a4 -ffixed-a5 -ffixed-a6 -S instr.c

The inner loop of the case-sensitive branch (label `L8` in both listings),
rc25:

    L8:
    	move.b (a2)+,d7
    	move.b (a0)+,d1
    	cmp.b d7,d1
    	dbne d0,L8

rc27:

    L8:
    	move.l 28(sp),a1
    	move.b (a1)+,d4
    	move.l a1,28(sp)
    	move.b (a2)+,d3
    	cmp.b d4,d3
    	dbne d7,L8

rc27 sets `28(sp)` before the loop (`move.l a0,28(sp)`) and keeps the
second pointer in `a2`. The case-insensitive loop (`L17`) is compiled
without a spill in both versions.

With `-ffixed-a3 -ffixed-a4 -ffixed-a5` only, the same loop is, in both
versions, `move.b (a2)+,dX` / `move.b (a6)+,dY` / `cmp.b` / `dbne`.

Which options matter (rc27; rc25 has no spill with any of them):

| Options (with `-m68000 instr.c`) | Spill |
|---|---|
| `-O2 -fomit-frame-pointer -ffixed-a3 -ffixed-a4 -ffixed-a5 -ffixed-a6` | yes |
| the same without `-fomit-frame-pointer` | yes |
| the same with `-m68020` in place of `-m68000` | yes |
| the same plus `-fno-toplevel-reorder -ffreestanding -fno-tree-loop-distribute-patterns -fno-strict-aliasing` | yes |
| the same plus `-fno-ira-share-spill-slots` or `-fira-region=one` | yes |
| `-O1`, `-Os` or `-O3` in place of `-O2` | no |
| `-O2` with only `-ffixed-a4 -ffixed-a5 -ffixed-a6` (a3 free) | no |
| `-O2` plus `-fno-ivopts` | no (the loop takes another shape) |

So it needs `-O2` and all four of a3 to a6 fixed.

## Cost on a 68000

Cycles from the 68000 instruction timings: `move.l d16(An),An` 16,
`move.l An,d16(An)` 16, `move.b (An)+,Dn` 8 (the register-only
instructions are the same on both sides).

The rc27 loop has two more instructions per iteration, `move.l 28(sp),a1`
and `move.l a1,28(sp)`: 16 + 16 = 32 cycles more per iteration and 8 bytes more code.

## Analysis

With four address registers fixed, fewer registers are available than the
function would like to keep in the loop; rc27 spills the pointer that is
used and updated in every iteration of the innermost loop, rc25 did not.
With a6 free there is a register for it. I do not know which change
causes this; the cost model changes between the two tags
(`AmigaPorts/gcc@fc80b92ea` to `AmigaPorts/gcc@3c75f97c5`) are a guess
only. Not bisected.

## Expected

Both loop pointers in address registers as in rc25, or, if one has to be
spilled, a value that is not touched in the inner loop.

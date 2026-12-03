# m68k-amigaos-gcc 16.2-rc27: `(x & 0xffff0000) | (unsigned short)y` no longer becomes `clr.w` + `or.w` (report)

Filed as https://github.com/AmigaPorts/m68k-amigaos-gcc/issues/459 (the
compiler is built from `AmigaPorts/gcc`); the issue carries `setw.c` and
`setw_union.c` of the example at its end. Example project:
`gcc-rc27-setw-or-example/`.

Title:

    gcc: rc27 cost model rejects `or.w` into the low word of a register

Body:

---

## Summary

Replacing the low word (or byte) of a register by a value from memory or
from another register, written as `(c & 0xffff0000UL) | v`, compiled to
`clr.w d0` + `or.w <src>,d0` with 16.2-rc25. With 16.2-rc27 the combine pass
rejects the `or.w` form with a `zero_extend` source and the code gets a
`moveq #0` / `and.l #65535` / `or.l` sequence that is longer and slower on
a 68000. The byte form `(c & 0xffffff00UL) | *p` is affected the same way.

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

Reproducer (`setw.c`, the other functions are in the example directory):

    unsigned long setw_mem(unsigned long c __asm__("d0"),
                           const unsigned short *p __asm__("a0"))
    {
        return (c & 0xffff0000UL) | *p;
    }

    m68k-amigaos-gcc -m68000 -Os -S setw.c      (the same with -O2)

The options do not matter: rc27 gives the longer code at `-O1`, `-O2`,
`-Os` and `-O3`, with `-m68020` as with `-m68000`, and with the options
code with reserved address registers uses (`-fomit-frame-pointer -ffixed-a3 -ffixed-a4 -ffixed-a5
-fno-toplevel-reorder -ffreestanding`); rc25 gives `clr.w` + `or.w` with
all of them.

rc25:

    _setw_mem:
    	clr.w d0
    	or.w (a0),d0
    	rts

rc27:

    _setw_mem:
    	clr.w d0
    	moveq #0,d1
    	move.w (a0),d1
    	or.l d1,d0
    	rts

With an indexed source (`p[(short)(c << 2)]`, `setw_idx`; only the tail
after the index computation, which is identical in both versions, is shown):

    rc25                          rc27
    	clr.w d0                  	move.w (a0,d1.l),d1
    	or.w (a0,d1.l),d0         	and.l #65535,d1
                                  	clr.w d0
                                  	or.l d1,d0

With the word in a register (`setw_reg`, `unsigned short v` in `d1`):

    rc25                          rc27
    	clr.w d0                  	clr.w d0
    	or.w d1,d0                	and.l #65535,d1
                                  	or.l d1,d0

The byte form (`setb_mem`, `(c & 0xffffff00UL) | *p`, `-Os`): rc25 ends in
`or.b (a0),d0`, rc27 in `moveq #0,d1` / `move.b (a0),d1` / `or.l d1,d0`
(the code that builds the mask in front of it is the same).

## Cost on a 68000

Cycles from the 68000 instruction timings (MC68000 User's Manual, "Instruction Execution Times"):
`clr.w Dn` 4, `moveq` 4, `or.w <ea>,Dn` 4 + `<ea>` time, `or.l Dn,Dn` 8,
`and.l #imm,Dn` 16, `move.w (An),Dn` 8, `move.w (d8,An,Xn),Dn` 14,
`or.w (d8,An,Xn),Dn` 14.

| function | rc25 | rc27 |
|---|---|---|
| `setw_mem` | 4 + 8 = 12 cycles, 4 bytes | 4 + 4 + 8 + 8 = 24 cycles, 8 bytes |
| `setw_idx` (tail) | 4 + 14 = 18 cycles, 6 bytes | 14 + 16 + 4 + 8 = 42 cycles, 14 bytes |
| `setw_reg` | 4 + 4 = 8 cycles, 4 bytes | 4 + 16 + 8 = 28 cycles, 8 bytes |
| `setb_mem` (the `or` part) | 8 cycles | 4 + 8 + 8 = 20 cycles |

## Analysis

`-fdump-rtl-combine-details` (`-m68000 -Os`, `setw_mem`): both versions try
to combine the zero-extending load (insn 8) with the `ior` (insn 9) into
`(set (reg:SI) (ior:SI (zero_extend:SI (mem:HI ...)) (reg:SI)))`. The pattern
matches in both. rc25:

    allowing combination of insns 8 and 9
    original costs 4 + 4 = 8
    replacement cost 4

rc27:

    rejecting combination of insns 8 and 9
    original costs 11 + 4 = 15
    replacement cost 23

(the costs differ a little with the other functions of the file and the
options; the replacement is always costed higher than the two insns it
replaces in rc27). The zero-extending load is not combined, so the `ior` is
done in `SImode` with `or.l`.

I suspect the series of commits that moved the m68k cost computation to
tables (`AmigaPorts/gcc@fc80b92ea` to `AmigaPorts/gcc@3c75f97c5`), since
the insn costs are what changed between the two tags. I have not bisected;
this is a guess from the dump only.

## Expected

`clr.w d0` + `or.w (a0),d0` (and `or.w d1,d0`, `or.w (a0,d1.l),d0`,
`or.b (a0),d0` for the other forms), as in rc25. The combined form is shorter and, by the 68000 timings above, faster.

## Workaround

Read the value first and write it as the low word (or byte) of the
register through a union. No `(x & mask) | zero_extend (y)` is formed, so
the cost decision does not come up (`setw_union.c` in the example). The
reproducer `setw_mem` in this form:

```c
union w { unsigned long l; unsigned short w[2]; };

unsigned long setw_mem(unsigned long c __asm__("d0"),
                       const unsigned short *p __asm__("a0"))
{
    unsigned short v = *p;
    union w u;

    u.l = c;
    u.w[1] = v;         /* the low word: big-endian, so the second one */
    return u.l;
}
```

rc25 and rc27 both compile it to one `move.w`, shorter than rc25's
`clr.w` + `or.w`:

```
_setw_mem:
	move.w (a0),d0
	rts
```

The other functions of the example in the same form, rc25 and rc27 alike
(for `setw_idx` only the tail after the index computation, as above):

| Function | Original form, rc25 | Original form, rc27 | Workaround, rc25 and rc27 |
|---|---|---|---|
| `setw_mem` | `clr.w d0` / `or.w (a0),d0` | `clr.w d0` / `moveq #0,d1` / `move.w (a0),d1` / `or.l d1,d0` | `move.w (a0),d0` |
| `setw_idx` | `clr.w d0` / `or.w (a0,d1.l),d0` | `move.w (a0,d1.l),d1` / `and.l #65535,d1` / `clr.w d0` / `or.l d1,d0` | `move.w (a0,d1.l),d0` |
| `setw_reg` | `clr.w d0` / `or.w d1,d0` | `clr.w d0` / `and.l #65535,d1` / `or.l d1,d0` | `move.w d1,d0` |
| `setb_mem` | `or.b (a0),d0` (after the mask) | `moveq #0,d1` / `move.b (a0),d1` / `or.l d1,d0` (after the mask) | `move.b (a0),d0` |

The value has to be read before the union is set from `c`. Written as
`u.l = c; u.w[1] = p[(short)(c << 2)];`, rc27 keeps `c` in `d2` for the
index and saves and restores `d2` around the load.

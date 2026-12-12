# m68k-amigaos-gcc 16.2-rc28: `-mpcrel` on the 68000 has no `jsr f(pc)` and no `d8(PC,Xn)` (report)

Draft, not filed yet (target: https://github.com/AmigaPorts/m68k-amigaos-gcc/issues). Example project: `gcc-rc28-pcrel-68000-example/`.

Title:

    gcc: -mpcrel -m68000 calls via lea f(pc),An + jsr (An) and jump tables via lea; no jsr f(pc), no d8(PC,Xn)

Body:

---

## Summary

On the 68000, `-mpcrel` turns every direct call into

    lea (_f:w,pc),a0
    jsr (a0)

instead of `jsr f(pc)` (`bsr`), and a jump table's index read
`move.w L(pc,d0.l),d0` (`d8(PC,Xn)`) into `lea (L:w,pc),a0` plus
`move.w (a0,d0.l),d0`. Both forms exist on the 68000; they cost cycles,
bytes and an address register. With `-m68020 -mpcrel` the compiler does
emit `bsr.l`.

## Setup

    $ m68k-amigaos-gcc --version | head -1
    m68k-amigaos-gcc (AmigaDev 16.2-rc28) 16.2.1b 20261010182711

    m68k-amigaos-gcc  e25e3fa31a7d08693ca1e6b087f60ef77732b86a  tags/v16.2-rc28

Host: Linux x86-64.

## Reproducer

`pcrel.c` (three functions and a switch with a jump table; 16 lines):

    int n;
    __attribute__((noinline)) void a(void) { n++; }
    __attribute__((noinline)) void b(void) { n += 2; }
    __attribute__((noinline)) void c(void) { n += 3; }

    int sw(int x)
    {
        switch (x) {
        case 0: a(); return 1;
        case 1: b(); return 2;
        case 2: c(); return 3;
        case 3: a(); b(); return 4;
        case 4: c(); a(); return 5;
        }
        return 0;
    }

    m68k-amigaos-gcc -m68000 -Os -c -o plain.o pcrel.c
    m68k-amigaos-gcc -m68000 -Os -mpcrel -c -o pcrel.o pcrel.c
    m68k-amigaos-objdump -dr plain.o | sed -n '/<_sw>/,$p'
    m68k-amigaos-objdump -dr pcrel.o | sed -n '/<_sw>/,$p'

Without `-mpcrel`:

    24:	303b 0806      	movew %pc@(2c <_sw+0x14>,d0:l),d0
    28:	4efb 0002      	jmp %pc@(2c <_sw+0x14>,d0:w)
    ...
    36:	4eba ffc8      	jsr %pc@(0 <_a>)

(`-S` shows `jsr _a`, which the assembler makes PC-relative inside the
object.) With `-mpcrel`:

    24:	41fa 000a      	lea %pc@(30 <_sw+0x18>),a0
    28:	3030 0800      	movew a0@(0,d0:l),d0
    2c:	4efb 0002      	jmp %pc@(30 <_sw+0x18>,d0:w)
    ...
    44:	41fa ffc2      	lea %pc@(8 <_b>),a0
    48:	4e90           	jsr a0@

(`-S`: `lea (_b:w,pc),a0` / `jsr (a0)`.)

Expected with `-mpcrel`: the form of the first listing, i.e. `jsr
%pc@(f)` / `bsr` for a call to a function in the same section, and
`move.w L(pc,d0.l),d0` for the table.

## Cost on a 68000

MC68000 User's Manual, instruction execution times (no wait states):

| form | cycles | bytes |
|---|---|---|
| `jsr d16(PC)` | 18 | 4 |
| `lea d16(PC),An` + `jsr (An)` | 8 + 16 = 24 | 4 + 2 = 6 |
| `move.w d8(PC,Dn.l),Dn` | 14 | 4 |
| `lea d16(PC),An` + `move.w (An,Dn.l),Dn` | 8 + 14 = 22 | 4 + 4 = 8 |

So +6 cycles, +2 bytes and one address register per call, +8 cycles,
+4 bytes and a register per table read. A caller that makes several calls
may keep the `lea` in a register; that costs the register for the whole
function.

## Analysis

From reading `gcc/config/m68k/m68k.cc`: the symbolic call forms
(`m68k_symbolic_call`, `m68k_symbolic_jump`) for `-mpcrel` are set only
in the branch for 68020 and up (`bsr.l`/`jsr %pc`); on the 68000 they
stay NULL and the calls go through the `*non_symbolic_call` patterns with
the address in a register. Not tested whether `jsr d16(PC)` is wanted
for every target the branch excludes. For the jump table, the 68000 form
`d8(PC,Xn)` is in the output without `-mpcrel` (`L7(pc,d0.l)`) but
`-mpcrel` routes the address through a register.

In the libraries of bb2-c (compiled `-m68000 -Os`) `-mpcrel` turns
about 1,200 direct calls into the `lea`/`jsr (An)` pair; 17 of the
library benchmarks get slower, mostly through the calls and the address
registers they hold.

### Consequence: "unable to find a register to spill"

With an address register per call, a function whose address registers are
all taken has no register for the call target. `spill.c` (9 lines):

    extern void callee(char *a, char *b, char *c);

    void entry(char *a __asm("a0"), char *b __asm("a1"), char *c __asm("a2"))
    {
        register long k6 __asm("a6");
        __asm__ volatile("" : "=a"(k6));
        callee(a, b, c);
        __asm__ volatile("" : : "a"(k6));
    }

    m68k-amigaos-gcc -m68000 -Os -mregparm=3 -mpcrel -ffixed-a3 -ffixed-a4 -ffixed-a5 -S -o /dev/null spill.c

    spill.c: In function 'entry':
    spill.c:9:1: error: unable to find a register to spill

`a0`..`a2` carry the three pointer arguments, `a3`..`a5` are fixed, `a6`
is held by the asm, `a7` is the stack pointer: no register is left for
`lea _callee(pc),An`. This is code that has no free address register by
construction; it is only reported here because a direct `jsr callee(pc)`
(see above) would need none. It compiles without `-mpcrel`, with
`-mregparm=2`, and without the `-ffixed` options. (bb2-c sees it in
`2dlib` `b_floodfill2_c` with `-mregparm=3 -mpcrel` and in
`rilvcallhooklib` with `-mregparm=2 -mpcrel`; the second was not
reduced.)

## Workaround

Not using `-mpcrel` on the 68000 (or `-mno-pcrel` per file).

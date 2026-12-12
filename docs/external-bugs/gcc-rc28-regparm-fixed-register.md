# m68k-amigaos-gcc 16.2-rc28: `-mregparm=4` passes an argument in a fixed register (report)

Draft, not filed yet (target: https://github.com/AmigaPorts/m68k-amigaos-gcc/issues). Example project: `gcc-rc28-regparm-fixed-register-example/`.

Title:

    gcc: -mregparm=4 assigns the 4th pointer argument to a3 although -ffixed-a3

Body:

---

## Summary

`-mregparm=4` puts the fourth pointer argument of a call into `a3`
without looking at `-ffixed-a3`. The caller loads `a3` for the call and
does not restore it, so a global register variable in `a3` (or any use of
the fixed register) is clobbered: wrong code. `-mregparm=3` never reaches
`a3`.

## Setup

    $ m68k-amigaos-gcc --version | head -1
    m68k-amigaos-gcc (AmigaDev 16.2-rc28) 16.2.1b 20261010182711

From the `.manifest` of the installation:

    m68k-amigaos-gcc  e25e3fa31a7d08693ca1e6b087f60ef77732b86a  tags/v16.2-rc28

Host: Linux x86-64.

## Reproducer

`regparm.c`:

    register char *keep asm("a3");

    extern void f(const char *a, const char *b, const char *c, const char *d);

    char g(const char *p)
    {
        f(p, p + 1, p + 2, p + 3);
        return *keep;
    }

    m68k-amigaos-gcc -m68000 -Os -ffixed-a3 -mregparm=4 -S -o - regparm.c

Actual:

    _g:
    	move.l a2,-(sp)
    	lea (3,a0),a3
    	lea (2,a0),a2
    	lea (1,a0),a1
    	jsr _f
    	move.b (a3),d0
    	move.l (sp)+,a2
    	rts

`a3` gets `p + 3` (the fourth argument) and `*keep` is read from it
after the call. `a2` is saved, `a3` is not. The code is the same without `-ffixed-a3`; the register assignment does
not look at `fixed_regs[]`.

Expected: an argument register that is fixed is skipped (the fourth pointer
goes to `d0`, as with `-mregparm=3`, or to the stack), or the combination
is refused.

## Analysis

By reading `gcc/config/m68k/m68k2.cc` (`m68k_init_arg_regs`,
`m68k_arg_regno`) of the AmigaPorts tree: a pointer argument takes the
first free of `a0`..`a(N-1)`; with N = 4 that includes `a3`; there is no
test of `fixed_regs[]`. Not tested against a bisected tree.

Where it matters: bb2-c (a C port of Blitz Basic 2) compiles its libraries
with `-ffixed-a3 -ffixed-a4 -ffixed-a5` (a3 is the Blitz string pointer, a
global register variable). With `-mregparm=4` 33 functions of the
libraries get an argument in `a3`; `-mregparm=2` and `-mregparm=3`
never do (a4 and a5 are out of reach of any N <= 4).

## Workaround

Do not use `-mregparm=4` with a fixed `a3`.

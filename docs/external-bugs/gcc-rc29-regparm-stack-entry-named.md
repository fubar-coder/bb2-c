# m68k-amigaos-gcc 16.2-rc29: `-mregparm-stack-entry` gives a function with arguments in named registers a stack entry that loads nothing (report)

Draft, not filed yet (target: https://github.com/AmigaPorts/m68k-amigaos-gcc/issues). Example project: `gcc-rc29-regparm-stack-entry-named-example/`.

Title:

    doc: -mregparm-stack-entry doesn't load arguments in named registers; the manual says the stack entry loads the registers, and gcc doesn't warn

Body:

---

## Summary

With `-mregparm-stack-entry`, a function whose arguments are all in named
registers (`__asm("d0")`) gets the plain name `_f` as a second label on
its register entry: the "stack entry" loads nothing. A caller that passes
the arguments on the stack, as the option is for, runs the function on
whatever the registers hold. gcc gives no warning. `doc/abi.md`
("Functions with both conventions") says that the second entry point
"loads the registers from the stack" and lists the functions that get
none, with a warning; this case is not among them.

AmigaPorts/gcc#330 says it is intended: "Arguments in named registers
(`__asm("d2")`) stay there, since both kinds of callers pass them that
way". A caller compiled without register arguments does pass them in
their registers, if it has the declaration with the register names. So
this report is about the manual and the missing diagnostic, not the code.

## Setup

    $ m68k-amigaos-gcc --version | head -1
    m68k-amigaos-gcc (AmigaDev 16.2-rc29) 16.2.1b 20261010182711

From the `.manifest` of the installation:

    m68k-amigaos-gcc  ee99aa5dc74636e88d5d6eb60006e05ef10f17bd  tags/v16.2-rc29

Host: Linux x86-64; the program run on volamos 0.27.0.

## Reproducer

`named.c`:

    long sum(long a, long b, char *p) { return a + b + *p; }
    long named(long a __asm("d0"), long b __asm("d2"), char *p __asm("a1")) { return a + b + *p; }

    m68k-amigaos-gcc -m68000 -Os -mregparm -mregparm-stack-entry -Wall -Wextra -S -o - named.c

Actual (no diagnostic):

    	.globl	"@sum"
    	.globl	_sum
    _sum:
    	movem.l 4(sp),d0/d1/a0
    "@sum":
    	...
    	.globl	"_d0d2a1@named"
    	.globl	_named
    _named:
    "_d0d2a1@named":
    	add.l d2,d0
    	move.b (a1),d1
    	...

`sum` gets a stack entry that loads d0, d1 and a0. `_named` is the same
address as `"_d0d2a1@named"`.

`main.c`, compiled without register arguments, calls both by the
prototypes a stack caller has (`long named(long a, long b, char *p);`):

    m68k-amigaos-gcc -m68000 -Os -mregparm -mregparm-stack-entry -c -o named.o named.c
    m68k-amigaos-gcc -m68000 -Os -noixemul -o prog main.c named.o
    volamos --no-config --volumes-dir sys prog

    sum   68
    named 8

`named` should give 68 (1 + 2 + 'A') as `sum` does. A caller compiled
without register arguments that has the declaration with the register
names (`long named(long a __asm("d0"), long b __asm("d2"), char *p
__asm("a1"));`) loads d0, d2 and a1 and calls `_named`, which is right.

## Expected

The manual says it: an argument in a named register is passed in that
register by every caller, also by one compiled without register
arguments, so the stack entry doesn't load it, and a function whose
arguments are all in named registers has no stack entry in fact. A caller
needs the declaration with the register names.

And, as for the other functions that can't have a stack entry, a warning
when `-mregparm-stack-entry` gives a function with arguments a stack entry
that loads none of them.

Loading the named registers in the stack entry, or leaving out `_named`,
is no fix: callers compiled without register arguments call `_named` with
the arguments in their registers today and would break.

## Analysis

`m68k_get_stack_entry()` in `gcc/config/m68k/m68k2.cc` skips an argument
whose declaration names a register (`m68k_asmreg_param_regno() != -1`):
no load and no stack slot. The function's comment says so ("The caller
has passed every argument on the stack, but for those whose declaration
names a register"). Its warnings cover a register a function must
preserve, `__saveallregs` and interrupt functions, not an entry without
loads.

Where it matters: bb2-c (a C port of Blitz Basic 2) has library functions
whose every argument is in a named register (the Blitz calling
convention). A C link library made from the same objects for callers with
stack arguments would get no working stack entry for them, without a
warning.

## Workaround

Give the C callers the declaration with the register names, or write a
stack wrapper by hand for each such function.

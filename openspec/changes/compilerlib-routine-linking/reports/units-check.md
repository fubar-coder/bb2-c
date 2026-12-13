# Checks of the units (tasks 2.3, 3.1, 4.5)

## The test library's closures (task 3.1)

`blitzlib units --report` on `libs/tests/unitlib` (the build of the
change's commit of group 3; the table it writes is the build's
`unitlib.lunits` byte for byte). Each entry's closure is the one design D7
names: a call (`UnitA` -> `unit_b`), a chain of three, a helper shared by
`UnitH1` and `UnitH2`, a cycle (`UnitCyc` <-> `cyc_odd`), a data unit
shared by `UnitCount` and `UnitGet`, the table of `UnitTab` with the
pointer to its end (`unit_table_end` holds the offset behind
`unit_table`, which is the start of `unit_table_end`'s own section: the
target comes from the relocation's section, not from the value), a unit
without references, and the error check of `UnitDiv` that brings the
normal helper `unit_divzero`.

```
$D640 code: 2 units, 24 bytes: .text.unit_b .text.UnitA
$D641 code: 3 units, 32 bytes: .text.chain_c .text.chain_b .text.UnitChain
$D642 code: 2 units, 20 bytes: .text.helper .text.UnitH1
$D643 code: 2 units, 24 bytes: .text.helper .text.UnitH2
$D644 code: 2 units, 40 bytes: .text.UnitCyc .text.cyc_odd
$D645 code: 2 units, 20 bytes: .text.UnitCount .data.counter
$D646 code: 2 units, 12 bytes: .text.UnitGet .data.counter
$D647 code: 3 units, 56 bytes: .text.UnitTab .rodata.unit_table .rodata.unit_table_end
$D648 code: 1 units, 16 bytes: .text.bl_asm_unitleaf
$D649 code: 1 units, 52 bytes: .text.UnitDiv
$D649 error checks: 2 units, 16 bytes: .text.unit_divzero .blitzlib.errchk.unitdivchk
```

compilerlib's closures (the same tool, its build): every entry is one
unit, no unit references another.

```
$D600 code: 1 units, 260 bytes: .text.bl_asm_mixmult
$D601 code: 1 units, 260 bytes: .text.bl_asm_mixmult
$D602 code: 1 units, 136 bytes: .text.bl_asm_lqdivide
$D602 error checks: 1 units, 8 bytes: .blitzlib.errchk.lqdivchk
$D603 code: 1 units, 12 bytes: .text.bl_asm_q48add
$D604 code: 1 units, 12 bytes: .text.bl_asm_q48add
$D605 code: 1 units, 268 bytes: .text.bl_asm_q48mul
$D606 code: 1 units, 616 bytes: .text.bl_asm_q48div
$D606 error checks: 1 units, 12 bytes: .blitzlib.errchk.q48divchk
$D607 code: 1 units, 616 bytes: .text.bl_asm_q48div
$D607 error checks: 1 units, 12 bytes: .blitzlib.errchk.q48divchk
$D608 code: 1 units, 616 bytes: .text.bl_asm_q48div
$D608 error checks: 1 units, 12 bytes: .blitzlib.errchk.q48divchk
$D609 code: 1 units, 616 bytes: .text.bl_asm_q48div
$D609 error checks: 1 units, 12 bytes: .blitzlib.errchk.q48divchk
$D60A code: 1 units, 616 bytes: .text.bl_asm_q48div
$D60B code: 1 units, 44 bytes: .text.bl_asm_q48casts
$D60C code: 1 units, 44 bytes: .text.bl_asm_q48casts
$D60D code: 1 units, 44 bytes: .text.bl_asm_q48casts
$D60E code: 1 units, 44 bytes: .text.bl_asm_q48casts
$D60F code: 1 units, 112 bytes: .text.bl_asm_q16mod
$D610 code: 1 units, 108 bytes: .text.bl_asm_q48mull
$D611 code: 1 units, 268 bytes: .text.bl_asm_q48mul
$D612 code: 1 units, 44 bytes: .text.bl_asm_q48sat
$D613 code: 1 units, 64 bytes: .text.bl_asm_f2l
$D614 code: 1 units, 64 bytes: .text.bl_asm_f2q
$D615 code: 1 units, 204 bytes: .text.bl_asm_qmx
$D616 code: 1 units, 120 bytes: .text.bl_asm_qmw
$D617 code: 1 units, 188 bytes: .text.bl_asm_qmxns
$D618 code: 1 units, 108 bytes: .text.bl_asm_qmwns
$D619 code: 1 units, 116 bytes: .text.bl_asm_qqmultns
$D61A code: 1 units, 104 bytes: .text.bl_asm_q16modns
$D61B code: 1 units, 132 bytes: .text.bl_asm_q48tof
```

## A program that calls only q48divq (task 2.3)

A scratch compile with `blitz2-compiler` under volamos of

```
a.q=7.5
b.q=2.25
c.q=a/b
NPrint c
```

by this build and by the prev build (main 3d04aa69f). The units found
in the executable: each unit's bytes (compilerlib's code has no
relocation) searched in the file.

| Compile | prev | this build | units in it |
|---|---:|---:|---|
| `-r` (no runtime error checking) | 7,772 | 5,704 | the 48.16 divisions (616 bytes) |
| runtime error checking | 11,316 | 9,240 | the 48.16 divisions and `q48divchk` (628 bytes) |

A program without a compilerlib call (`c.l=a/b` of two Longs) is byte
for byte the prev build's, with and without runtime error checking.

## The tests of group 4 (tasks 4.1 to 4.5)

The executables of the tests' comparisons with the prev build
(`blitz2_units_*_prev`, compiled under volamos; the size in bytes, this
build against prev), the units found in them and the entries called
(every long of the code hunk that holds an entry's address in its unit):

| Test | this build | prev | units | entries called |
|---|---:|---:|---|---|
| units-mixmult | 11,948 | 14,372 | mixmult (260) | mixmult, qqmult |
| units-q48mul | 12,044 | 14,456 | q48mul (268) | q48mulf (runs q48mul's code) |
| units-q48div | 13,292 | 15,356 | q48div (616) | q48div, q48divq, q48divw, q48divb, q48mod |
| units-q16mod | 11,976 | 14,548 | q16mod (112) | q16mod |
| units-q16modns | 11,632 | 14,208 | q16modns (104) | q16modns |
| units-q48mull | 11,724 | 14,300 | q48mull (108) | q48mull |
| units-f2l | 11,552 | 14,168 | f2l (64) | f2l |
| units-f2q | 11,496 | 14,116 | f2q (64) | f2q |
| units-q48tof | 11,840 | 14,392 | q48tof (132) | q48tof |
| units-qmx | 12,084 | 14,564 | qmx (204) | qmx |
| units-qmw | 11,896 | 14,456 | qmw (120) | qmw |
| units-qmxns | 11,880 | 14,372 | qmxns (188) | qmxns |
| units-qmwns | 11,616 | 14,188 | qmwns (108) | qmwns |
| units-qqmultns | 12,144 | 14,708 | qqmultns (116) | qqmultns |
| units-q48div-nocheck | 12,496 | 14,564 | q48div (616), no check unit | q48divq, q48divw |
| units-q48div-check (runtime errors) | 15,440 | 17,516 | q48div, q48divchk (628) | q48divq, q48divw, q48divchk |
| units-smallest-order | 12,996 | 14,708 | q48div, f2l, qmxns, q16modns (972) | q48divq, f2l, qmxns, q16modns |
| units-directmode-linked (runtime errors) | 24,668 | 26,740 | q48div, q48divchk (628) | q48divq, q48divchk |
| units-directmode-none (runtime errors) | same | same | none | none (byte-identical to prev) |

Each executable holds only the unit of its test (and its error check
with runtime error checking); every case passes on the side port, the
size check of "make smallest code" (`BLITZ2_SIZECHECK`) included
(units-smallest-order: four units first called in the order division,
Float conversion, the product inside the first Function, the Mod inside
the second). The two direct-mode tests pass with this build and with the
prev build's compiler (`corpusrun case` with a scratch environment whose
`blitz2` is `build/amiga/prev/blitz2/blitz2`).

### Each entry and its test (task 4.5)

| Token | Entry | Test (alone: its unit is the program's only compilerlib unit) |
|---|---|---|
| $D600 | mixmult | units-mixmult |
| $D601 | qqmult | units-mixmult (deep in a call, d5) |
| $D602 | lqdiv | not called by compiled code (below); direct mode only: units-directmode-linked (from the resident copy, also by 0 with lqdivchk) |
| $D603 | q48add | not called by compiled code, kept until #1373 (written inline) |
| $D604 | q48sub | not called by compiled code, kept until #1373 (inline) |
| $D605 | q48mul | runs inside q48mulf (`bsr.s`, one unit): units-q48mul |
| $D606 | q48div | units-q48div |
| $D607 | q48divq | units-q48div, units-q48div-nocheck, units-q48div-check |
| $D608 | q48divw | units-q48div, units-q48div-nocheck, units-q48div-check |
| $D609 | q48divb | units-q48div |
| $D60A | q48mod | units-q48div (case modulo) |
| $D60B-$D60E | l2q48, q2q48, q48floor, q48trunc | not called by compiled code, kept until #1373 (the casts are inline) |
| $D60F | q16mod | units-q16mod |
| $D610 | q48mull | units-q48mull |
| $D611 | q48mulf | units-q48mul |
| $D612 | q48sat | not called by compiled code, kept until #1373 (inline) |
| $D613 | f2l | units-f2l |
| $D614 | f2q | units-f2q |
| $D615 | qmx | units-qmx |
| $D616 | qmw | units-qmw |
| $D617 | qmxns | units-qmxns |
| $D618 | qmwns | units-qmwns |
| $D619 | qqmultns | units-qqmultns |
| $D61A | q16modns | units-q16modns |
| $D61B | q48tof | units-q48tof |
| error check | lqdivchk | units-directmode-linked (direct mode, resident) |
| error check | q48divchk | units-q48div-check |

The seven entries q48add, q48sub, l2q48, q2q48, q48floor, q48trunc and
q48sat are not reachable from any program the compiler writes (eval.c:
"q48add $D603 and q48sub $D604 are written inline"; the casts and q48sat
likewise). A program can still call them with `SysJsr` in inline
assembler, which places their unit like any other: the benchmark
`tests/perf/bench/bcompilerlib.bas` does so for q48add, l2q48, q2q48,
q48floor, q48trunc and q48sat (not q48sub) and runs within its budgets
under this build (`measurements.md`, perf); it measures cycles, not
values. Their values are tested by `libs_emulator` (`libtest_q48`) on
the whole library. The user's decision (2026-12-13, through the coordinator):
they stay in compilerlib until #1373 reworks it; task 4.5 is complete on
that basis.

lqdiv ($D602) is not reached by compiled code either. The compile paths
that name it, `mixedop` (`programs/blitz2/src/eval.c:2133`) and the
preparations (`eval.c:1547`, `eval.c:7699`), take an operation of the path
`ETY_MIXED`/`ETP_MIXED`. In a compiled expression a `/` with an operand of
Quick class is itself of Quick class (`exprtyping.c:2762-2763`), so
`q48_class` holds (`exprtyping.c:1037-1040`) and `typed` gives it to
`frac_operand`, the 48.16 division (`exprtyping.c:1926-1936`), before
`typed_bin` could record `ETY_MIXED` (`exprtyping.c:1765`); the tree
optimisation that sets `ETY_MIXED` afterwards (`p5mixset`,
`eval.c:8714`) is for + - * only (`eval.c:8732-8738`). The remaining
producer, `exprtype_binop`'s `ETP_MIXED` (`exprtype.c:175-181`), is the
evaluator path a direct-mode line takes (design, "Findings of the
implementation", direct mode). Checked by compiling (blitz2-compiler under
volamos, with and without runtime error checking, this build): `n.l=k/x`,
`NPrint k/x`, `n.l=k/x+1`, `Poke.l ?n,k/x`, `z=k/x` with DEFTYPE.l,
`n=k/x`, `n.w=k/x`, a Long Function returning `a/b` of a Long and a Quick
parameter, `If k/x>2`, `n.l=k/2.5`, a Quick array element, a Quick
Function result, a NEWTYPE field, `7/x`, `k/Peek.q(&x)`, a Word divided by
a Quick, `Int(k/x)`, `Str$(k/x)`, `k/-x`: every one holds the 48.16
divisions' unit and not lqdiv's; no executable of the corpus (74 sources,
both modes) and none of the 129 CD executables that changed holds it
(`prev-intended.md`, the analysis). A unit test of group 4 for lqdiv in a compiled
program therefore cannot be written; its direct-mode use is covered by
units-directmode-linked.

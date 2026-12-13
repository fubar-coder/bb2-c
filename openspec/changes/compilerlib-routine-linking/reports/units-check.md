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

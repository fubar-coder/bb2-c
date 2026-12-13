# Task 1.2: compilerlib's blocks re-cut (design D2)

The blocks that hold entries sharing no code are split, with the same
instructions: `qmx` | `qmw`, `qmxns` | `qmwns` | `qqmultns` | `q16modns`,
`q48sat` | `f2l` | `f2q`; the two error checks each in a section of
their own (`.blitzlib.errchk.NAME`, `BLITZ_ERRCHK_ASM` with
`BLITZLIB_UNITS`; `libs/blitzlib.ld` takes `.blitzlib.errchk.*` into the
error check area). Kept together as D2 plans: `mixmult`+`qqmult`,
`q48add`+`q48sub`, `q48mulf`+`q48mul`, the four divisions with `q48mod`,
the four casts. (`q48add`/`q48sub` and `l2q48`/`q2q48` of the casts share
no code either; D2 does not list them, so they stay as planned.)

## Check

Old: `compilerlib.linked` of main 3d04aa69f (before group 1). New: the
build of this commit. For every section of the new map (a unit), its
bytes were compared with the old library's bytes at the same offset from
the unit's first entry (scratch script: `nm` for the entries, `objcopy -O
binary` for the code; compilerlib's code has no relocation, its branches
are PC-relative inside a block, so equal bytes are equal instructions,
and `objdump -d` of each entry gives the same instructions). Every entry
keeps its offset inside its unit (asserted). The only bytes that differ
are the 2 zero bytes of alignment padding at the end of some sections
(behind the last `rts`; in the old file the next block began there).

| Unit (section) | start+size | entries | bytes equal | rest |
|---|---|---|---:|---|
| `.text.bl_asm_mixmult` | $268+$104 | _mixmult _qqmult | 258 of 260 | 2 zero bytes |
| `.text.bl_asm_lqdivide` | $36c+$88 | _lqdivide | 134 of 136 | 2 zero bytes |
| `.text.bl_asm_q48add` | $3f4+$c | _q48add _q48sub | 12 of 12 |  |
| `.text.bl_asm_q48mul` | $400+$10c | _q48mulf _q48mul | 266 of 268 | 2 zero bytes |
| `.text.bl_asm_q48div` | $50c+$268 | _q48divb _q48divw _q48divq _q48div _q48mod | 614 of 616 | 2 zero bytes |
| `.text.bl_asm_q48casts` | $774+$2c | _l2q48 _q2q48 _q48trunc _q48floor | 42 of 44 | 2 zero bytes |
| `.text.bl_asm_q16mod` | $7a0+$70 | _q16mod | 112 of 112 |  |
| `.text.bl_asm_q48mull` | $810+$6c | _q48mull | 108 of 108 |  |
| `.text.bl_asm_q48sat` | $87c+$2c | _q48sat | 42 of 44 | 2 zero bytes |
| `.text.bl_asm_f2l` | $8a8+$40 | _f2l | 62 of 64 | 2 zero bytes |
| `.text.bl_asm_f2q` | $8e8+$40 | _f2q | 64 of 64 |  |
| `.text.bl_asm_q48tof` | $928+$84 | _q48tof | 130 of 132 | 2 zero bytes |
| `.text.bl_asm_qmx` | $9ac+$cc | _qmx | 202 of 204 | 2 zero bytes |
| `.text.bl_asm_qmw` | $a78+$78 | _qmw | 120 of 120 |  |
| `.text.bl_asm_qmxns` | $af0+$bc | _qmxns | 186 of 188 | 2 zero bytes |
| `.text.bl_asm_qmwns` | $bac+$6c | _qmwns | 108 of 108 |  |
| `.text.bl_asm_qqmultns` | $c18+$74 | _qqmultns | 114 of 116 | 2 zero bytes |
| `.text.bl_asm_q16modns` | $c8c+$68 | _q16modns | 104 of 104 |  |
| `.blitzlib.errchk.lqdivchk` | $cf4+$8 | _lqdivchk | 8 of 8 |  |
| `.blitzlib.errchk.q48divchk` | $cfc+$c | _q48divchk | 12 of 12 |  |

The library file grows from 3,504 to 3,524 bytes (sections aligned to 4).

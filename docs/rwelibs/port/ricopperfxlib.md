# ricopperfxlib (CopperFX, library 11)

**What it does:** custom copper lists for the Blitz mode display
library (displaylib 143). `CopperReset coplist#,startline[,ccoffset]`
takes the custom copper space of a coplist (the long at coplist+28),
then `DoColSplit` writes an AGA colour gradient (24 bit, one colour
register, per line a WAIT, BPLCON3 bank/high nibbles, colour, BPLCON3
low nibbles, colour), `RedoColSplit` rewrites the colours of such a
split in place, `CopperMove`/`CopperWait`/`CopperSkip`/`CopperCommand`/
`CopperAGACol`/`CopperEnd` append single instructions. `CopperResetAdr`
takes a custom space address directly, `CopperInfoBlock` returns the
address of the state block, `GetCCOffset` the current offset in
instructions, `ColSplitBplcon3` the low byte of BPLCON3 for the splits
(border blanking).

**Source and reference:** `rwelibsrc/Copperlib/CopperFX3.bb`
(Reflective Images, 8/3/95), reference BSS2 `RICOPPERFXLIB.OBJ`
(1856 bytes) = the blitz2 2.10 build of the source. The C build has the
same declarations (`rwe_declarations_ricopperfxlib`) but for the error
check area of #589 (the header's error field and the checks of
`DoColSplit` and `RedoColSplit`, listed in
`ricopperfxlib.declarations-intended.txt`); the code is not
byte-identical.

**C and assembler** (`libs/userlibs/rwe/ricopperfxlib.c`). The routines
only write copper instructions into memory, nothing touches the custom
chips. The word arithmetic of the original
(`ASR.w`, `ROL.b`, `ADD.w`, `DBRA` on the low word, `ADDQ.b` of the line
counter) is kept with `UWORD`/`UBYTE` operands, `DIVS`/`MULS` through
`bl_divs_w`/`bl_muls_w` (a divisor of 0 raises the divide-by-zero
exception like the original). The state block keeps the original's
layout (20 bytes; `CopperInfoBlock` hands out its address), including
`lo_bplcon3` as the first byte of a word (`MOVE.b d0,lo_bplcon3` on a
`Dc.w`). Most entries are thunks that keep those of d0/d1/a0/a1 that are
not the result (the original keeps a1 nearly always and d0/d1 in several
statements); the original's changes of d2/d6/d7/a0/a2 are not
reproduced. For speed (`tests/perf/bench/bcopfx.bas`; a program builds
its copper list per frame) three kinds of entries differ:

* `DoColSplit` and `RedoColSplit` are C entries without a thunk
  (`BLITZ_ENTRYPOINT`): they keep a3-a6, the original changes
  d0-d7/a0-a2. The colour values are kept 4 times larger than the
  original's (start << 16 and the steps << 2, modulo 2^32), so the colour
  of a line is the upper word (`SWAP`) instead of two `ASR.l` (14 bits);
  bits 16-31 of the sum are bits 14-29 of the original's, the same colour
  also where the values wrap. The nibbles of both BPLCON3 halves come
  from r << 8 | b and g, `DoColSplit` counts the line in a register and
  stores it at the end.
* `CopperWait`, `CopperSkip`, `CopperMove` and `CopperCommand` are one
  assembler block in the original's form (Wait, Skip and Move go on in
  Command); Command loads the custom space pointer once instead of
  `_getcustom`'s `TST.l`, `MOVE.l` and the caller's `CMP.l #0,a0`. They
  change d6 and a0 (the original also d7) and d0/d1 as the original
  (`CopperMove` d0, `CopperWait`/`CopperSkip` d0 and d1).

Before -> after, cycles per call (the original's in brackets):
`DoColSplit` of 50 lines with its `CopperReset` 46234 -> 21410 (32253),
`RedoColSplit` of 50 lines 31458 -> 13389 (25432), `CopperMove` 402 ->
167 (280).

**Fixed:**

* `CopperAGACol` (a command with a long result) returns -1 when it wrote
  the colour, 0 without a custom space: the original returned 1234
  without a custom space, otherwise its `col#` argument (#590; decision
  W6 Q3).
* `DoColSplit` (a command with a word result) returns -1 when it wrote
  the split, 0 without a custom space: the original left the red step in
  d0 (its `cols_adr` argument without a custom space) (#592; decision W6
  Q3).
* With runtime error checking `DoColSplit` and `RedoColSplit` refuse
  numlines below 1: "Colour split needs at least one line" (`colsplitchk`;
  the original has no error check area). The release code is unchanged:
  0 divides by zero (DIVS), a negative value runs the DBRA counter as a
  word, up to 65536 lines (#589; an invalid argument, D-005). Kept: the
  step `(1<<14)/numlines` is a word quotient.
* `DoColSplit` writes the `$FFE1FFFE` wait (line 256) before a line
  whose low byte is 0 only when the line is not 0: the original tested
  the low byte alone, so a split from line 0 started with the wait and
  showed at line 256 (#588).
* `RedoColSplit` shifts the whole long ccoffset argument (`ASL.l #2`):
  the original's `ASL.w #2` shifted only the low word and added the upper
  word unchanged, so from $4000 instructions on the colours were written
  64 KB steps off (#594).
* `CopperWait` masks the x position again after the +6: the original's
  `((x >> 1) & $FE) + 6` as a word carried into the line byte for x from
  500 on (#591).
* `GetCCOffset` tests the custom space, as every other command: the
  original tests the coplist pointer, so after `CopperResetAdr` (coplist
  0) it returned -1 although the commands worked (#593).
* init clears the state block (the original's init is an RTS): a second
  run from the editor with the library still loaded wrote into the custom
  space of the run before with every command before its `CopperReset`,
  and its `ColSplitBplcon3` byte stayed in effect (#1126).

**Test** (`libs/tests/rwe/ricopperfxlib.c`, snitch case "rwe
ricopperfxlib"): each run loads one library set (the C build or the CD
original); the scenario writes its observations as cases, compared with
the expected data `libs/tests/expected/rwe_ricopperfxlib.txt` recorded
from the original. Every command (both forms of `CopperReset`) is called
with markers in the other registers and garbage in the upper words of
word arguments; observed are d0 of the functions, the whole custom space
(an 8 KB pattern-filled buffer), the state block (pointers relative to
the buffer and coplist) and the kept registers. Cases: before any reset (nothing written), after
`CopperReset` with and without ccoffset, splits across line 256 and from
line 0, falling, rising and out-of-range colour values, `ColSplitBplcon3`,
40 random splits with `RedoColSplit` over them, `CopperResetAdr` with
`GetCCOffset` (the original's -1), init/finit, a second run (init, the commands
before `CopperReset`, the `ColSplitBplcon3` byte of the run before). Not covered: the lists running in the
copper (nothing is displayed), numlines 0 or negative, a ccoffset of
$4000 and above for `RedoColSplit` (the bug-orig test
`ricopperfxlib-redocolsplit-ccoffset-word` has it).

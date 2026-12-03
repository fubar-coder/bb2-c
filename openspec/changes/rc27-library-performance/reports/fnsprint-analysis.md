# FNSPrint against the original (#1251): analysis of 2026-12-04

Analyst report (static: disassembly and hand-counted 68000 timings, no
emulator run), reconciled with the measured totals. Port 205964 cycles per
`FNSPrint 0,8,100,t$` (rc27, -Os, STC), original 125974.

## Facts

- The built-in font PERSONAL.FNS has 8 rows (header `464e532e 0008 0010
  0007 0010`: height 8, width 16, underpos 7, multi 16): per call 32
  characters x 8 rows x 3 planes = 256 rows, 768 plane writes. (#1251 said
  16 rows; corrected in the issue.)
- Original source: `archive/aminet/amibl2src/rwelibsrc/FNSLib/fns-library11.bb`
  (tokenised; `bbdetok --unknown --blitz2 build/amiga/blitz2/blitz2`). Its
  `.dloop` is the CD binary's hot path, code offset 0x7e8-0x838 of
  `archive/cd/ultimate-blitz-basic-2.1/BSS2/REDBLITZLIBS/LIBRARIES/USERLIBS/RIFNSLIB.OBJ`
  (minus the 32-byte hunk header).
- Port: `libs/userlibs/rwe/rifnslib.c`, drawchar :469-545, print's
  character loop :623-675, line setup :574-600; object `_drawchar`
  0x5a-0x20c. A hand compile with the flags of compile_commands.json
  reproduces the built code.

## Reconciliation

| | original | port |
|---|---|---|
| per row (16-pixel path, ink 5) | 376 + 2s | 640 + 2(16-s) |
| per character outside the rows | 536 | 850 |
| character part per call | 117632 | 195174 |
| per-call part | 3826 | ~3400 |
| model total | 121458 | ~198600 |
| measured | 125974 | 205964 |

Model difference of the character part 77542 x 1.037 (measured/model of
the original) = 80400 against the measured 79990.

## Where the +264 cycles per row go

Row overhead, +154 per row:

| cause | diff | class |
|---|---|---|
| glyph pointer g in a stack slot (spill, reload, extra bra.w) | +46 | compiler |
| width test 32/48/64 inside the row loop (rifnslib.c:478) | +42 | structural (#1252) |
| shift count 16-s recomputed per row from the stack argument | +28 | compiler |
| row offset advance through the argument slot | +18 | compiler |
| row counter on the stack instead of dbf | +16 | compiler |
| andi.l #65535 instead of moveq #0 before the load | +12 | compiler |
| colour/depth/bitstack loads | +4 | - |
| clip test ymin/ymax per row (both do it) | -8 | - |
| lsl against ror+swap | -4 | - |

Plane loop, +110 per row (port 108/100/112 per plane, original 68/70/72):
rowoff from the stack (+10 per plane), read-modify-write through a register
with the store merged instead of `or.l d3,(a4)` (+12), `btst`+`lsr`
instead of `lsr`+`bcs` (+10), branch layout (+8/-2); all compiler. The
merged store only goes away with -fno-code-hoisting -fno-tree-sink
-fno-ssa-phiopt -fno-if-conversion -fno-if-conversion2 -fno-crossjumping
together; no C form found that avoids it.

Per character +314: the drawchar call and frame about 396 (pushes, jsr,
movem of 8 registers, epilogue; gcc does not inline the static one-call
drawchar), structural (interface); the rest of print's loop is 82 faster
than the original.

## The port's fixes need no hot-path work

#656 is per line, #1128 a branch condition, #657 one compare per character;
bold/underline/shadow/prefs are outside the row loop in both. The per-row
clip test (48 per row, ~12300 per call) can move to the line: print clamps
the top once per line already and can clamp the bottom (rows = min(glrows,
ymax - gly - 1)). Open: the test mixes a signed ymin compare with an
unsigned ymax compare; with ymin >= 0 (FNSClip's check, #664) equivalent;
negative ymin with error checks off (bug-orig `rifnslib-negative-clip`) to
check or declare.

## Scratch experiments (compile only)

- V1: 16-pixel function, clip hoisted, fields copied to locals: 430 + 2sh
  per row (rowoff and mask spilled).
- V2: same, fields read from memory per row as the original, noinline:
  364 + 2sh per row (plane loop 254 against 210).
- V3: register arguments, planes from the top, statics: mask spilled again;
  the C form is fragile.

## Fix proposals (estimates, not measured)

| # | proposal | kind | est. cycles per call | vs original |
|---|---|---|---|---|
| 1 | assembler row loop for the 16-pixel font, inline in print's character loop, clip hoisted to the line | structural + assembler | 95000-100000 | ~0.77 |
| 2 | C only: clip hoisted, noinline 16-pixel function (V2 form), width dispatch once per line, register arguments | structural + C form | 127000-130000 | ~1.00-1.03 |
| 3 | clip hoist alone | structural | ~193000 | 1.53 |
| 4 | #1252 prototype as posted | structural | 176927 (measured) | 1.40 |
| 5 | add-on to 1: plane pointers sorted into set/clear per line, two dbf loops | data layout | 82000-87000 | ~0.67 |
| 6 | add-on: ror+swap for s < 8, lsl otherwise, per character | instruction | ~-2000 | - |

Only 1 clearly beats the original; 2 reaches parity at best and depends on
gcc's allocation. Precedent for assembler in the library: the width count
(rifnslib.c, the block ending near :455) and rianimlib's ANIM7 decoder. The
32/48/64 paths have the same spills and worse (not benchmarked); the clip
hoist helps them too.

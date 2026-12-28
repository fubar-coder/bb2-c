# rigfxlib (userlib 65): palette and bitmap helpers

`libs/userlibs/rwe/rigfxlib.c`, the port of `rwelibsrc/GFXLib/GFX-Library2.bb`
(21/01/96) to C. Reference: `BSS2/REDBLITZLIBS/LIBRARIES/USERLIBS/RIGFXLIB.OBJ`,
which the source builds to with blitz2 2.10 ([README](../README.md) 3.1).
The declarations equal the reference (ctest `rwe_declarations_rigfxlib`);
the code is C, not byte-identical.

## What it does

Palette objects of palettelib (`!libs #palettelib,#ia0|#pd0`: a0 = the
object, +0.l the data, +4.w the number of colours; the data: numcols.w,
a word, then 12 bytes per colour, r.l g.l b.l with the value in the top
byte) and bitmap objects of bitmaplib (a struct BitMap, +62.w non-zero
when the planes belong to the object):

* `PaletteInfo palette#` chooses the palette for `PalRed`/`PalGreen`/
  `PalBlue(c)` (4 bit) and `AGAPalRed`/`AGAPalGreen`/`AGAPalBlue(c)`
  (8 bit), and is the source of `PalAdjust`.
* `PalAdjust palette#,ratio.q[,start,end]` – palette# = PaletteInfo's
  palette × ratio (8.8 fixed point from the Quick, saturated at 255).
* `FillPalette`/`AGAFillPalette palette#,r,g,b[,start,end]`.
* `CopyColour(srcpal#,destpal#,srccol#,destcol#)` – -1 or 0.
* `CPUCls bitmap#` – clears all planes with the CPU (blocks of 40 bytes).
* `SaveCMAP(palette#,filename)` – writes an ILBM with BMHD and CMAP
  (Amiga mode only); the file name is a `#long` (an address).
* `MergeBitplanes src1,src2,dest,planes` – dest gets the plane pointers
  of src1 and then of src2 (the sources need word 62 non-zero, dest zero;
  dest's word 62 is set to 1). Nothing happens if that or the number of
  planes does not fit.

The original has no init or finit (`!libheader {#rigfxlib,0,0,0,0}`); its
`_libfinit` (an RTS without a reference) is not ported. The port has an
init (fixed, #1125, below).

## C and assembler

The routines are C behind thunks that keep d1/a0/a1 (statements also
d0) – at least what the original keeps – except `CPUCls` and
`MergeBitplanes`, assembler entries in the original's form (#1393: the
library benchmark `bfx` measured the C versions at 2.58 and 1.37 times
the original's cycles), which change the registers the original
changes, as the register rule allows: `CPUCls` d0–d7 and a0–a3 (a1–a3
zero, the source registers of its MOVEM blocks; it keeps a4–a6),
`MergeBitplanes` d0, d1, d3 and a0–a2. `CPUCls` clears two 40-byte
blocks per DBRA (an odd number of blocks enters at the second), the
original one. The register arithmetic of the original is reproduced
where it decides the result: `MULU.w #12` with the low word of the
product as a signed index (`0(a0,d0.w)`, `ADDA.w`) for the colour
functions and PalAdjust, `ADD.l` of the unsigned product for FillPalette
and CopyColour, DBRA counts on words, `DIVU #40` with its overflow case
in CPUCls.

## Calls into other libraries

* `SaveCMAP`: memlib `globalloc`/`globfree` (`TOK_globalloc`/`TOK_globfree`,
  d0 = size, d1 = MEMF_CLEAR / a1 = memory) and **RIAmosFuncLib** (75)
  `BSave` form 1 (d0 = name, d1 = start, d2 = length → d0), token
  `(LIB_riamosfunclib << 7) + 16` (`$A590`, index 15 in the token list of
  the CD's `RIAMOSFUNCLIB.OBJ`), called with `BL_JSR_D4_` (blitzlib.h) and
  `BL_TOKVAL(…, 1)` because BLITZ_ALIBJSR passes no d2. SaveCMAP returns
  BSave's result.

## Fixed

Intended deviations, `docs/libs/deviations.md` (3a), kind F:

* `CPUCls` on a bitmap without plane 0 (`8(a0)` = 0) returns without
  doing anything. The original's `TST.l 8(a0) : BEQ 'oops` went to the
  `MOVEM.l (a7)+,a4-a6 : RTS` of the routine's end before the matching
  `MOVEM.l a4-a6,-(a7)` had run: it popped the return address and two
  more longs into a4–a6 and returned to whatever followed on the stack –
  a crash (#680; the original has the test, only its exit was wrong).
* `CPUCls` clears with MOVEM blocks of 40 bytes, `DBRA` on blocks − 1; a
  bitplane of less than 40 bytes (a 16 × 16 bitmap) has no block. The
  original's counter was −1 there, i.e. 65536 blocks – 2.6 MB below the
  plane were cleared (#682). Decided once per call, before the plane
  loop.
* `CPUCls` clears the last byte of a rest of an odd number of bytes (the
  first byte of the plane, which is cleared from its end down); the
  original cleared the rest as words (`ASR.w #1`) and left that byte, 8
  pixels at the top left of every plane of a bitmap whose BytesPerRow ×
  Rows is odd (#681). Decided once per call.
* `CPUCls` reads the depth as the byte Depth at +5; the original read the
  word at +4 (Flags<<8 | Depth), so a Flags byte other than 0 gave
  hundreds of planes, through plane pointers far behind the BitMap (as
  #670 in rifxlib). With runtime error checking a depth of 0 or above 8
  is refused: "Illegal BitMap Depth" (`cpuclschk`, bitmaplib's text, an
  error check area the original has not;
  `rigfxlib.declarations-intended.txt`; the depth above 8 by the user's
  decision of W6, as #674 in rifxlib). The release code is unchanged for
  them (an invalid argument, D-005): for depth 0 the `DBRA` counter is
  $FFFF, 65536 planes through the longs behind the object's plane
  pointers are cleared; a depth above 8 takes the longs behind the 8
  plane pointers as plane addresses too (#679). MergeBitplanes still takes
  the word: it writes numplanes there (Flags 0) and compares sums of
  such words.
* `CopyColour` compares the colour numbers with the palettes' numbers of
  colours unsigned (`BCC`): a negative colour number fails (0), as the
  manual says ("The command fails if either of the colour numbers is out
  of the range of the relevant palette"). The original compared them
  signed (`BGE`): negative numbers passed and indexed up to 786 KB behind
  the palette, the result -1 (#678).
* With runtime error checking `PalAdjust`'s long form refuses end <
  start (signed words, FillPalette's compare): "PalAdjust end colour
  before the start colour" (`paladj2chk`). The release code is unchanged
  (an invalid argument, D-005; user decision W6 6.2): the count end −
  start + 1 is a word, × 3 (`MULU.w`) − 1 the `DBRA` counter, so end =
  start − 1 writes 65536 channels (256 KB) from colour start on (#684).
* `FillPalette`/`AGAFillPalette … ,start,end`: an `end` of 0 (up to the
  last colour, what the short forms pass) is tested on its word
  (`TST.w`), as the comparison with start and the loop. The original
  tested the whole register (`TST.l`): an `end` of 0 with an upper word
  other than 0 was colour 0, so the command filled nothing (start > 0)
  or colour 0 alone, depending on what the compiled program left in the
  upper word of d5 – with blitz2 2.10 that is the case for the constant
  0 and for a word variable, only a long variable gives a clear register
  (test `rigfxlib-fillpalette-end-upper-word`) (#683).
* `SaveCMAP` writes the pad byte behind a CMAP of odd length (an odd
  number of colours), as IFF asks: the block and the FORM length are
  rounded up to even, the cleared memory is the pad byte, the CMAP length
  stays 3 × colours. The original wrote none: the file ended a byte short
  and its FORM length was odd (#687).
* `SaveCMAP` of a palette of 0 colours writes a CMAP of length 0, a file
  of 48 bytes, and returns BSave's result. The original copied the
  colours with `SUBQ.w #1 … DBRA` from the count: 65536 colours, 196608
  bytes written behind its 48-byte block (#688).
* The library has an init (a nullsub behind the commands) that clears
  the PaletteInfo palette: the original has none, so a second run of a
  program with the library still loaded (from the editor) started with
  the palette of the run before, and PalRed … AGAPalBlue and PalAdjust
  before a PaletteInfo read the first run's freed palette (#1125;
  `rigfxlib.declarations-intended.txt`). The init clears with `CLR.l` on
  an absolute address and changes no register.
* With runtime error checking the colour functions (`PalRed` …
  `AGAPalBlue`) and both forms of `PalAdjust` refuse to run before a
  `PaletteInfo`: "No palette selected with PaletteInfo" (`colchk`,
  `paladjchk`, `paladj2chk`). The release code is unchanged (a command
  before its setup command, a programming error; as #176): before the
  first PaletteInfo they read from address 0, the exception vectors, and
  PalAdjust's short form takes its count from address −4 (#686). The
  init of #1125 makes the check hold in a second run from the editor.
* With runtime error checking the colour number of the colour functions
  and PalAdjust's start and end are refused when their word is not below
  the number of colours of PaletteInfo's palette: "Colour number outside
  the PaletteInfo palette" (`colchk`, `paladj2chk`). The release code is
  unchanged (an invalid argument, D-005): the offset is the low word of
  12 · colour (`MULU.w`) as a signed index, so from colour 2731 on the
  colour is read (by PalAdjust written) before the palette, a smaller
  number past the palette's colours behind it (#677).
* With runtime error checking `PalAdjust` refuses a target too small for
  the colours it writes: "PalAdjust colours outside the target palette"
  (`paladjchk`: the short form, when the target's colour data have fewer
  colours than PaletteInfo's palette; `paladj2chk`: the long form, when
  end is not below the target's number of colours). The release code is
  unchanged (user decision W6 Q5 (a), D-005): the short form adjusts as
  many colours as PaletteInfo's palette has, without a look at the
  target, as the manual leaves it to the programmer ("This destination
  should be a pre-reserved palette and should be AT LEAST as big [as] the
  source palette"), so a smaller target is written behind its colours
  (#685).

No original bug of this library is kept.

Not a defect (kept): `SaveCMAP`'s BMHD chunk is 20 zero bytes (a palette
file: what is read of it is the CMAP).

The source's history says "Fixed SaveCMAP … size was set to
(NUMCOLS*3)-48"; the reference has the fixed version.

## Test

`libs/tests/rwe/rigfxlib.c` (snitch "rwe rigfxlib"): each run loads one
library set (the C build or the CD original) with memlib; the scenario
writes its observations as cases, compared with the expected data
`libs/tests/expected/rwe_rigfxlib.txt` recorded from the original. Word
arguments carry markers in their upper word. Palettes and bitmaps lie in
one buffer of 72000 bytes, filled the same before each test, so reads
and writes outside the palettes are observed too (the whole buffer after
every call), as are d0 and the kept registers. RIAmosFuncLib is loaded
too ([riamosfunclib.md](riamosfunclib.md)): its C build with the C set,
the AmiBlitz3 binary (the port's reference, the token list of the BSS2
binary the original was built against) with the original, initialised
after memlib, the ALibJsr targets fixed up with `amosfunc_fixjsrs`
(`libs/tests/rwe/amosfunc.h`: BSave is Amiga mode only). SaveCMAP writes
a file in `RAM:`, read back and observed (the FORM header and length are
checked); BSave failing is a file in a missing directory. Covered: all colour functions (in range, beyond the
palette, the negative word index, before PaletteInfo), PalAdjust both
forms with nine ratios (saturation, negative, fractions) and ranges past
the palette and before it, both fill commands with all forms of start/end
(an end of 0 in the word only, end < start), CopyColour in and out of
range, CPUCls with whole blocks, a word rest, an odd rest and odd plane
addresses, SaveCMAP with odd/even colour counts, BSave failing, no data,
memlib's memory all back, MergeBitplanes with all counts (0 = all, too
many, negative), the flag checks and a negative word sum; at the end a
second run (the init if the set has one, the C build since #1125; as
from the editor with the library still loaded): PalRed, AGAPalBlue and
PalAdjust before a PaletteInfo of that run.

Not covered, because they crash or write far outside any buffer (each
has a bug-orig test instead): CPUCls on a bitmap without plane 0
(`rigfxlib-cpucls-no-plane-crash`), on a plane of less than 40 bytes
(`rigfxlib-cpucls-small-plane`), of depth 0
(`rigfxlib-cpucls-depth-word`) and of depth 9
(`rigfxlib-cpucls-depth-above-8`), negative colours in CopyColour
(`rigfxlib-copycolour-negative`), PalAdjust with end < start
(`rigfxlib-paladjust-end-before-start`), SaveCMAP with 0 colours
(`rigfxlib-savecmap-zero-colours`). Not covered at all: the DIVU
overflow (planes of 2.6 MB); the real BSave.

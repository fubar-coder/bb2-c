# ffpref

The mathffp reference data: the results of the Kickstart ROM's
`mathffp.library` (40.1, the a1200 of the emulator) for 366 operands, with
the condition codes each call returned, as the committed binary file
[`tests/data/ffp-rom-reference.bin`](../../tests/data/ffp-rom-reference.bin).
The tests read only that file (the C FFP of `tools/lib/ffp`, its host test
`tools/tests/test_ffp.cpp`). The data are made again only on demand, by
hand: the generator `amiga/ffpgen.c` (an m68k program) runs in the
emulator, and `ffpref convert` turns its text into the file. The logic is
`tools/lib/ffpref` (`ffpref.h`: the text, the binary format); tested by
`tools/tests/test_ffpref.cpp`.

## Usage

```
Usage: ffpref [OPTIONS] SUBCOMMAND

The mathffp reference data: the text of the generator ffpgen (the results of the
mathffp.library it ran with) as the binary file of the tests.

OPTIONS:
  -h,     --help              Print this help message and exit

SUBCOMMANDS:
  convert                     the generator's text as the binary file
  check-library               the port's mathffp.library against the reference data
```

```
Usage: ffpref convert [OPTIONS] TEXT OUT

the generator's text as the binary file

POSITIONALS:
  TEXT TEXT REQUIRED          the generator's output (ffpgen)
  OUT TEXT REQUIRED           the binary file (tests/data/ffp-rom-reference.bin)

OPTIONS:
  -h,     --help              Print this help message and exit

Each operand, pair and SPFlt value is kept once; a repetition with other
results, a malformed line or a record out of order fails (TEXT: line N: ...) and
writes nothing. Exit status 0, 1 a malformed text or a file that cannot be read
or written, 2 usage error.
```

```
Usage: ffpref check-library [OPTIONS]

the port's mathffp.library against the reference data

OPTIONS:
  -h,     --help              Print this help message and exit
          --ffpgen TEXT REQUIRED 
                              the generator (the m68k program ffpgen)
          --library TEXT REQUIRED 
                              the library file
                              (build/PRESET/tools/mathffplib/libs/mathffp.library)
          --reference TEXT REQUIRED 
                              the binary file (tests/data/ffp-rom-reference.bin)
          --amiga-run TEXT    amiga_run, for the emulator when volamos is not usable
          --work TEXT REQUIRED 
                              the work directory (made anew)

Runs ffpgen -l LIBRARY under volamos (tools/lib/volamos) when it is usable, else
in the emulator with --amiga-run, and compares its text with the reference:
every result and condition code of every record. A line says the runtime
(ffplib: CONFIG: volamos (host) or emulator (the reason)). Exit status 0 equal,
1 differ or the run failed, 2 usage error, 77 neither volamos nor an emulator.
```

## Checking the port's library

`ffpref check-library` stages `ffpgen` and the library file in `WORK/test`
(`TEST:`), runs `ffpgen -l TEST:mathffp.library TEST:ffp-lib.txt` and
compares the text it wrote with the reference data (`ffpref_diff`: the
version, the counts, then every record in order, each result with its
condition codes; the first difference is named, for example `U 800000c1
neg: result 00000000/4, reference 80000041/0`). It does not make the data
again.

With `-l` the generator loads the library file itself (`LoadSeg`, the
resident tag in the first hunk's start, `MakeLibrary` from the tag's init
table) and uses the base that returns: the ROM's `mathffp.library` is
resident in the emulator, so `OpenLibrary` would test the ROM. It ends
with return code 22 and a line unless the library's id string names the
port (`bb2-c port`), so another library, or a program that is no
library, cannot pass. The same program with the same arguments runs in
both runtimes: under volamos (about 20 s) when it is usable (the
conditions of `tools/lib/volamos/README.md`; a host slot is taken), else
in the emulator (`amiga_run`, the a1200). The output has the line
`ffplib: CONFIG: volamos (host), SECONDS s` or `ffplib: CONFIG: emulator
(REASON)` (`no volamos in PATH`, `BB2C_VOLAMOS=0`, `volamos stopped ...`),
and the generator's lines. A volamos call that fails (exit status 98, a
signal) runs again in the emulator.

Tests (top-level build, label `emulator` as the compile tests that may
fall back to the emulator have it): `ffp_library` (the port's library) and
`ffp_library_broken` (the library file is another program: the generator
must refuse it, the test passes on its message `has no resident tag of
mathffp.library`); the comparison itself with changed results, condition
codes, operands, counts and version: `tools/tests/test_ffpref.cpp`.

## Making the data again

```
cmake --build --preset amiga --target ffp-rom-reference
```

builds the generator `ffpgen` (`amiga/CMakeLists.txt`),
runs it in the emulator (`amiga_run`, the default machine a1200, up to 15
minutes) and writes `tests/data/ffp-rom-reference.bin` through `ffpref
convert`; the generator's text stays in
`build/amiga/tools/ffpref/amiga/ffp-rom-reference/test/ffp-rom.txt`. A
changed file is a changed reference: commit it with the reason. Needs the
emulator (`AMIGA-EMULATION-SETUP.md`); without it the target fails.

The generator calls `mathffp.library` by its LVOs on 400 operands (366
different ones: edges, powers of 2 from 2^-70 to 2^70, Pi, 0.1, 0.3, 1/3,
2/3, whole numbers through `SPFlt`, quotients of powers of ten through
`SPDiv`, random mantissas; operands with exponent byte 0 and a mantissa
are left out, an invalid FFP number) and writes every result as text:

* `U A`: `SPNeg`, `SPAbs`, `SPTst` (operand in d1), `SPFix`, `SPFloor`,
  `SPCeil` of A;
* `B A B`: `SPAdd`, `SPSub`, `SPMul`, `SPCmp` with A in d1 and B in d0
  (`SPSub` gives B-A), `SPDiv` with B in d1 and A in d0 (A/B; not called
  where A or B is 0: the ROM's `SPDiv` traps on a division by 0, a divide
  by zero exception), for every pair of the first 60 operands with every
  operand and of the others with every seventh (43,720 lines, 39,400
  different pairs);
* `F I`: `SPFlt` of the cubes of -300..300 and 300 random numbers.

Each result carries the condition codes N, Z, V and C after the call (one
hex digit, N=8 Z=4 V=2 C=1; X is not read). The operands and their order
are those of a tester's one-off comparison of 2026-12-07 (the decisions
repository, `tasks/ffp-rom-reference/`), whose generator is the origin of
`ffpgen.c`; its results are the same, except its `SPTst` column (it passed
the operand in d0, not in d1).

## Inputs and outputs

The text, one record per line:

```
ver 40.1
count 400
U A neg R/CC abs R/CC tst I/CC fix I/CC floor R/CC ceil R/CC
B A B add R/CC sub R/CC mul R/CC div R/CC cmp I/CC
F I R/CC
```

`A`, `B`, `R` eight lower-case hex digits, `I` a decimal number, `CC` one
hex digit; `div 00000000/0` where `SPDiv` was not called. The binary file
(big-endian; `tools/lib/ffpref/ffpref.h`):

| offset | content |
|---|---|
| 0 | `FFPROM01` (magic, format version 1) |
| 8 | u16 version, u16 revision of the measured library |
| 12 | u32 operands, U records, B records, F records |
| 28 | the operands, u32 each, in the order of their first U line |
| | U records, 26 bytes: u16 operand; u32 neg, abs, floor, ceil; i32 fix; i8 tst; u8 cc(neg)<<4\|cc(abs), cc(tst)<<4\|cc(fix), cc(floor)<<4\|cc(ceil) |
| | B records, 24 bytes: u16 operand A, u16 operand B; u32 add, sub, mul, div; i8 cmp; u8 cc(add)<<4\|cc(sub), cc(mul)<<4\|cc(div), cc(cmp)<<4\|1 if div was called |
| | F records, 9 bytes: i32 I; u32 R; u8 cc |

## Exit codes

0 success (`check-library`: the results equal the reference); 1 a
malformed text, or a file that cannot be read or written (`check-library`:
the results differ, or the run failed); 2 usage error; 77 `check-library`
with neither a usable volamos nor an emulator.

## Callers

* `amiga/ffp-rom-reference.cmake`, the target `ffp-rom-reference`: by
  hand, when the reference data are made again.
* The tests `ffp_library` and `ffp_library_broken` (`amiga/CMakeLists.txt`):
  `check-library`.

## Example

```
$ ffpref convert ffp-rom.txt tests/data/ffp-rom-reference.bin
tests/data/ffp-rom-reference.bin: mathffp 40.1, 366 operands, 39400 pairs, 901 SPFlt values, 964717 bytes
```

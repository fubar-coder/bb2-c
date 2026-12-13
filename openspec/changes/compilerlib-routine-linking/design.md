# Design

## Context

Motivation and scope: proposal.md. The current state:

- **Linking.** `b2findtoke` calls `uselib3` → `uselib3a`
  (`programs/blitz2/src/asmlibs.c`), which at the library's first use in
  a pass copies its code from `codeoff` to its end (to `errchkoff`
  without runtime error checking) to `lib`, sets `l->outaddr`, applies
  its relocations (`addoff2`; the long at a relocation holds the
  target's offset in the library file, `L_(off) += outaddr - codeoff`)
  and its token calls (`handlejsrs`). A call is written by `doajsr2`
  (`libcall.c`) as `jsr abs.l` to `off - codeoff + outaddr` with a
  program relocation (`addoff`); `tokecode` (`asmlibs.c`) gives the same
  address for the token calls of other libraries. In direct mode an
  unused library gives `dirliberr`; in constant evaluation
  (`cfetchmode`) the call goes into the library in memory
  (`libcodeaddr`).
- **compilerlib** (`libs/compilerlib/compilerlib.c`, 64030, `$D600-$D61B`)
  is resident in blitz2 (`#embed "compilerlib.big"`, `linklibgroup`,
  linked first in both modes). It is assembler only: 12
  `BLITZ_ASM_BLOCK`s and two `BLITZ_ERRCHK_ASM` checks; no init, finit,
  max block, inline code, token call or relocation in its code. The
  compiler calls it through `tokejsr` (`eval.c` `domylib`, `domylibns`);
  no library calls its tokens.
- **Spike 1 (2026-12-13, scratch):** compilerlib with
  `-ffunction-sections -fdata-sections` gives one named section per block
  in the Amiga hunk object (the checks together in `.blitzlib.errchk`),
  no relocation in any code section, and with `libs/blitzlib.ld` and
  `-Wl,-Map` every section's place and every entry's symbol. The library
  file is 12 bytes larger (3,516 instead of 3,504: sections aligned to 4).
- **Spike 2 (2026-12-13, scratch):** a C file with a static table, a
  helper, a chain and two mutually recursive functions, compiled with the
  libraries' options and `-ffunction-sections -fdata-sections`: every
  reference between functions and to the table is a `RELOC32` against
  the target section (`jsr abs.l`, `lea abs.l`) in `objdump -r`; no
  PC-relative reference between sections. So the build gives the
  dependencies of GCC code exactly.

Block sizes from the map (bytes): mixmult+qqmult 260, lqdivide 136,
q48add+q48sub 12, q48mulf+q48mul 268, the 48.16 divisions with q48mod and
their shared helpers 616, the casts 44, q16mod 112, q48mull 108,
q48sat+f2l+f2q 168, q48tof 132, qmx+qmw 324, the four entries without the
save 512, the checks 20.

## Goals / Non-Goals

**Goals:** link a library with a unit table by units and their closure,
with relocations between units, with no change of what a program does;
compilerlib the only library of the port's library sets with a table;
the closure and the relocations proven on a test library by host tests; every other
library and every executable without compilerlib byte-identical; the
measurements that decide the trial.

**Non-Goals:** a table for any other real library; units with token
calls (`tokejsr`) into other libraries, init/finit, max-block or
`!libfin` handlers, inline (`$A000`/`$A001`) code, or PC-relative
references between units (the check refuses them; the extension adds
what the next library needs); the library file format; the original
compiler's or AmiBlitz3's view of a library.

## Decisions

### D1 The unit: an input section of the library's link

A unit is one section of the library's objects as the linker placed it:
its range in the library file, from its start to its start plus its size
(the alignment padding behind it is not part of it). Code, constants and
data sections are units alike. A library gets
`-ffunction-sections -fdata-sections` and a link map through a new
option of `blitz_library` (`UNITS`), off for every library but
compilerlib and the test library (D7), so that the others stay
byte-identical. Alternatives: units from the token entries (wrong for
shared code), from a disassembly of the file (a heuristic; analysis
section 3).

### D2 compilerlib's blocks re-cut by shared code (Plan)

A block that holds entries that share no code is split into one block
per entry or per group that shares code, with the same instructions:
qmx | qmw, qmxns | qmwns | qqmultns | q16modns, q48sat | f2l | f2q, and
the two checks into their own errchk functions if their section allows.
Kept together: mixmult+qqmult (`.Lfrac`), q48mulf+q48mul (`bsr.s`), the
four divisions with q48mod (the helpers `.Lqmag`, `.Lqpush`, `.Lqcore`).
Estimated per program (the calls of cd-size-top5-report, section 3):

| Program | whole now | units, blocks as now | units, re-cut |
|---|---:|---:|---:|
| BEZIER1 (runtime errors on) | 2,702 | 904 | 904 |
| TURBOHOCKEY | 2,682 | 1,396 | about 1,080 |
| DEFENDER | 2,682 | 1,428 | about 1,010 |
| ZOMBIES | 2,682 | 1,444 | about 1,340 |
| STARTREK | 2,682 | 1,296 | about 880 |

Moving the division helpers into a unit of their own (absolute calls
from the divisions and q48mod) would save only q48mod's ~90 bytes for a
program without Mod and add a relocation and 2 cycles per helper call on
a 48.16 division: not done.
Rating: `Point: re-cut blocks of compilerlib — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.

### D3 The table: `NAME.lunits`, a file of its own beside the library (Plan)

`blitzlib units` writes `NAME.lunits` (the name is the user's answer of
2026-12-13, round issues-2026-12, "compilerlib-routine-linking: Q4, the
name, blitz2-written tables; qblit4u": "`.lunits`"); blitz2 embeds
compilerlib's (`#embed`) next to `compilerlib.big` and hangs it on
compilerlib's library record in `linklibgroup`. Format (big-endian;
`shared/libunits.h` and `shared/libunits.c`, compiled by blitz2, the
tool and the host tests, `shared/` convention):

- header: magic, version, library number, the length of the library's
  code (from the end of the header to the end of the library, as in the
  file) and the CRC-32 of those bytes as in the file (before any
  relocation), unit count, relocation count;
- per unit: its start and end offset in the library file (the offsets of
  the token table), flags (bit 0: in the error check area), the index of
  its first relocation;
- per relocation: the offset of its long in the library file and the
  index of the target unit.

Units sorted and not overlapping; a unit's relocations sorted.

**Only what any assembler of the library can give.** The format holds
ranges, flags and (site, target unit) pairs: nothing that only GCC's
sections, symbols or the link map provide. #1372 (blitz2 writes the
table of a library it assembles from BB2 source; the user's answer
above) writes the same format from what blitz2's assembler sees (labels,
references, unconditional ends). The tool's inputs (sections, map) stay
the tool's business; the version field allows an extension (for
example a short-branch list) without breaking a reader.

**A table that does not belong to its library.** Number, code length and
CRC-32 identify the library the table was made for. A loader SHALL
ignore a table that does not match and link the library whole (spec
requirement "A table that does not match its library is ignored"). For
the embedded compilerlib the build checks the match when it embeds the
two files (a check in the build step of blitz2's embed, with a test of a
mismatching pair); blitz2 itself compares number and length when it
attaches the table (cheap) and leaves the CRC to the build. No loader
on the Amiga computes the CRC over a library's code at run time: on a
68000 it costs some 40 to 50 cycles a byte (about half a second for the
75 KB of `acidlibs` on an A500, an estimate), and it would read code
that acidlibs-on-demand reads only when it is used. The CRC is computed
in the build and only compared (open question "Matching a table from a
file").

Alternative: the table inside the library behind the relocation data
(#1196) — a change of the BigLib reading for every library and of the
spec requirement "The library file format stays"; how tables are
shipped for `acidlibs` is an open question of the extension (below).
Rating: `Point: table as a separate embedded file — L2 Possible / I2 Medium / E2 Reasoned → Plan`.
`Point: blitz2 checks only number and length of the embedded table, the CRC in the build — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.

### D4 Where the dependencies come from: the objects' relocations

`blitzlib units --objdump OBJDUMP --map MAP --lib LIB.obj OUT.lunits OBJECTS…`
(logic in `tools/lib/libunits`; objdump as `entrypoints` uses it):

- sections and their relocations from `objdump -h -r` of the objects;
  the section a relocation names is the target unit (exact also for a
  pointer to the end of an object, which the long's value alone would
  put into the next unit);
- the places of the sections from the map; the token table, the
  relocation list (`HUNK_RELOC32`) and `errchkoff` from the library file.

It writes the table, or fails without output and names the unit and the
offending reference, when:

1. the units do not cover the code from the end of the header to the end
   of the library, or the padding between them is not zero bytes;
2. a unit crosses the start of the error check area;
3. a token entry (error1, code, error2) does not lie in a unit;
4. a reference between two sections is PC-relative (it would not survive
   placing the units apart);
5. the relocations of the objects' code and data sections, placed by the
   map, are not exactly the library file's relocations behind the
   header (none missing, none extra);
6. a relocation targets the header (the token table, `blitz_tok`) — a
   token call (`ALibJsr`/`BLibJsr`, bit 31) included;
7. the library has init, finit, a max block, `!libfin` handlers or
   `$A000`/`$A001` entries;
8. a unit of the normal code references a unit of the error check area
   (`blitzlib check`'s rule, repeated per unit).

With `--report` it prints per token entry its closure (units and bytes),
for the measurements and the answer to the user's L7 question.

The tool runs in the library's `blitz_library` step after `blitzlib
check`, so a failed check leaves the library unbuilt. Tests with broken
input: snitch tests `tools/tests/test_libunits.cpp`, one per refusal 1
to 8, from constructed sections and relocations; and one CMake test that
builds a small library of `libs/tests` with a PC-relative branch into
another section (`units_pcrel_broken`, WILL_FAIL: refusal 4 on real
toolchain output).

### D5 Placing a unit and its closure

The algorithm is in `shared/libunits.c`, independent of blitz2's
globals: `libunits_place(table, image, state, unit, ops)` with callbacks
for the copy, the write of a relocated long and the program relocation,
so that the host tests run it unchanged.

- Placing unit U: if U has an address, nothing. Otherwise U gets the
  address `lib` (word-aligned), `lib` advances by its length, its bytes
  are copied (with `uselib3a`'s `data1at`/`nomemleft` rule: beyond the
  buffer nothing is copied, sizes still count), and U goes on a work
  list. Then, while the list is not empty: for each relocation of a
  unit taken from it, its target V is placed (address first, so a cycle
  ends), the long is rewritten to `addr(V) + (value − start(V))` and a
  program relocation is added (`addoff2`; also under `nomemleft`, as
  `uselib3a`). A work list, no recursion: the A500's stack.
- The order of placement is fixed by the order of the calls in the
  source and of the relocations in the table, so the measuring pass of
  "make smallest code" places the same units at the same addresses as
  the writing pass; the size check (`BLITZ2_SIZECHECK`, on in the
  preset `amiga`) proves it in every test compile.
- In blitz2: `struct blitzlib` gets the table (NULL without one) and a
  per-pass array of unit addresses, reset in `resetlibs`. `uselib3a` of
  a library with a table marks it used and gives its variable slot as
  before, but copies nothing. One function `libunitaddr(l, off)` gives
  the program address of a library offset: without a table the old
  `off − codeoff + outaddr`; with one it places the unit of `off` with
  its closure and returns its address plus the offset in it. `doajsr2`
  and `tokecode` use it; `cfetchmode` keeps `libcodeaddr`.
- Program relocations from a placement go into the list when the call
  is written. `doajsr2` is expected never to run while an expression
  tree is built (its code is written at the replay); `libunitaddr`
  guards that with `internalerr()`. If the guard fires in a test, the
  implementer reports it (a question, not a workaround).
- Error checks come through `makelsub3` → `doajsr` → `doajsr2` only with
  runtime error checking, so their units are placed only then; an error
  check unit may bring normal units into the closure (refusal 8 forbids
  the other direction).

### D6 Direct mode: a unit not placed runs from the resident copy (Plan)

In direct mode `libunitaddr` places nothing: a placed unit gives its
address in the program; a unit not placed gives the address of the
library's resident code (`libcodeaddr`), allowed only when the library's
code is resident and the unit's closure has no relocation (compilerlib:
always); otherwise `dirliberr`. A library the program does not use still
gives `dirliberr` in `uselib3a`, as now. Reason: a direct mode line
works exactly where it works today. Alternative: `dirliberr` for every
unit not placed — a TED user would see "Library not Available in Direct
Mode" for a line that works today.
Rating: `Point: direct mode via the resident copy — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`.

### D7 The test library: `libs/tests/unitlib`

A library in C (and one assembler block for refusal-free PC-relative
code inside one section) built with `blitz_library(... UNITS)` and the
test variant's library numbers (`libs/tests/variants`; a number and
tokens free in every library set, `blitzlib numbers`). Its units
exercise what compilerlib cannot:

| Entry | What it exercises |
|---|---|
| `UnitA` | a call into another unit (`UnitB`'s body) |
| `UnitChain` | a chain of three units (A → B → C) |
| `UnitH1`, `UnitH2` | a helper unit shared by two entries: copied once |
| `UnitCyc` | two mutually recursive units (a cycle) |
| `UnitCount`, `UnitGet` | a data unit (a counter) written by one entry and read by another: one copy |
| `UnitTab` | a constant table (`.rodata`) reached with `lea abs.l`, and a pointer to its end |
| `UnitLeaf` | a unit without references |
| `UnitDiv` with an error check | an error check unit that calls a normal helper unit |

The library is used only by host tests: it is not in `acidlibs`,
`deflibs` or the userlibs of the release, and no compiler of the tree
links it (the user's answer Q4, "F4 (b)": no test core). Its table is
written by `blitzlib units` in its build step, as compilerlib's.

The tests (host, also with `-DHOST_SANITIZE=ON`): `libunits_place` on
the built `unitlib.obj` and `unitlib.lunits` — every entry alone, then
all in one order: the units placed are the closure `--report` names,
each relocated long points into its target's copy, a shared, a cyclic
and a data unit are placed once, the `nomemleft` path counts without
copying — and on constructed tables for the edge cases.

**Not proven by the trial:** that relocated code calling across units
runs on the 68000. compilerlib has no references between units, and no
compiler of the tree links the test library. The first run of such code
comes with the first real library with references between units (the
extension of L7).

### D8 What changes in results, and how it is checked (rule 3)

- Changed: `libs/compilerlib/compilerlib.obj` (and `.big` if `results
  prev` compares it), every executable, run and resident that calls a
  compilerlib routine (corpus, `corpus_runerr`, `corpus_cd_prev`,
  `compiler_prev`, the bug-orig and model tests, the site examples).
  New: `unitlib.obj`, `unitlib.lunits` and their host tests (no prev
  counterpart).
- Unchanged: every other library file, `acidlibs`, `deflibs`, TED's
  files, every executable without a compilerlib call.
- The prev comparison runs with the list of the differences (from the
  run's `prev differs in:` line), not `PREV_INTENDED=ON`, and with
  `PREV_NOTLARGER=ON`, `PREV_GROW` empty. A one-off scratch analysis
  checks the list: every listed executable contained compilerlib's code
  in prev, none of the others did; the program part of a listed
  executable equals prev's apart from relocated longs. List and analysis
  in `openspec/changes/compilerlib-routine-linking/reports/` (D-050);
  the commit names them.
- The functional check is the run of the tests (`all`, `bug-orig`,
  `originals`): every result as before (D-044).

### D9 The measurements and the success criteria (decided)

Against the prev build of the commit before group 1, in
`reports/measurements.md`:

1. Sizes of BEZIER1, TURBOHOCKEY, DEFENDER, ZOMBIES, STARTREK: from
   `corpus_cd_prev` (blitz2-c with the CD's libraries, its size column),
   and once with the port's libraries (`corpusrun cd` with a pass file
   as in cd-size-top5-report, section 1).
2. Over the corpus and the CD: how many executables shrink, the sum and
   the range of the saving, none larger.
3. `memory_a500`: the free memory after the start with the source and
   after CREATE EXECUTABLE, port against prev and against the original.
4. Compile time: the memory test's start and CREATE EXECUTABLE times from
   floppy and from hard file (spec `testing/memory-measurement`), port
   against prev.

The trial succeeds when (the user's answer of 2026-12-13, round
issues-2026-12, "compilerlib-routine-linking: Q1-Q3; bgfx.qblit4u",
Q2: "F2: Wie empfohlen"): no result changes in `all`, `bug-orig` and
`originals`; no executable larger; each of the five CD programs at least
1.3 KB smaller; compile time within noise; `memory_a500` not worse.

### D10 Order with other work

- #1371 (`-mregparm=2`) changes every library file and
  `cmake/BlitzLibrary.cmake`: the implementation starts from main after
  #1371 is merged, so that the prev comparison shows only this change
  (the order is the coordinator's: round issues-2026-12, "2026-12-13
  After #1370: #1371 and the compilerlib trial").
- Files that open changes also edit: `cmake/BlitzLibrary.cmake`
  (`ab3-libs-variant`, paused; `coverage-ted-libs`), `tools/blitzlib/`
  (`ab3-libs-variant`: another subcommand), `programs/blitz2/src/libcall.c`
  (`console-break-option`: `makelsub3`, not `doajsr2`),
  `programs/blitz2/src/asmlibs.c` (`compiler-function-optimizer`: the
  inline assembler), `libs/tests/` (`coverage-ted-libs`: the loader of
  the library tests). No conflict of content; whichever lands second
  rebases.

### D11 Performance (D-046, D-056)

compilerlib's routines keep their instructions and the call stays
`jsr abs.l`; the 68000's timing does not depend on the address. The
compiler does a binary search over 20 to 30 units per compilerlib call
it writes and walks a closure once per unit: within noise of a compile.
A run of the benchmarks of `tests/perf` that use Quick products and
divisions confirms the budgets (task 5.4). For a later extension: with
`-ffunction-sections` GCC calls between functions with `jsr abs.l`
instead of a PC-relative `bsr` (spike 2): 2 bytes, a relocation and a
few cycles per call; the extension weighs that per library.
Rating: `Point: no run-time cost of the moved routines — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.

## Risks / Trade-offs

- [A block that falls through into the next section loses its successor
  when placed alone] → `BL_ASM_FUNC_` requires every block to end with
  its own return; GCC functions end with their own return; the tests
  call or place each entry alone (tasks 4.5, 3.3); the check cannot see a
  fall-through without a relocation (named in the tool's README).
- [A call written for code that is then dropped places a unit nobody
  calls] → harmless (correct, the same in both passes); the analysis of
  task 5.2 lists units placed without a call site.
  `Point: unit placed for dropped code — L2 Possible / I1 Low / E1 Assumption → Monitor`
  (raised by task 5.2's analysis).
- [`doajsr2` runs during expression building after all] → the
  `internalerr` guard of D5 shows it in the tests; reported, not worked
  around.
  `Point: placement during expression building — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.
- [Direct mode jumps into blitz2's resident copy; a later change could
  make compilerlib's code non-resident] → the spec requirement "Some
  library code stays resident" names the compiler's own library; D6's
  rule checks residency and falls back to `dirliberr`.
- [The order of the library area changes] → only relocated addresses
  change; labels and Data do not (D8's analysis).
- [The closure path is proven only by host tests on the 68000 code of
  the test library; no relocated cross-unit code runs on the 68000 in
  the trial] → the placement code is the same in blitz2 and the host
  tests (D5); the extension's first library with references between
  units is its first run, and its tests must run such calls.
  `Point: cross-unit code first run in the extension — L2 Possible / I2 Medium / E2 Reasoned → Plan` (a task of the extension, named here).
- [AB3 mode links compilerlib too, its executables change unchecked] →
  AB3 mode is suspended; named in the proposal.

## Migration Plan

No data to migrate. Rollback: revert the compiler commit; the library,
tool and test-library commits change nothing on their own except
compilerlib's file (intended, named).

## Open Questions

For the extension of L7, not for the trial (none of them changes what
the trial builds):

- **Short branches.** blitz2 could rewrite a placed `jsr abs.l` (6 bytes,
  a relocation) to a target within ±32 KB into `bsr.w` + `nop`: no
  program relocation (4 bytes less in the executable), fewer cycles
  (18 + 4 instead of 20). Whether, where (calls from the program, calls
  between units) and what the table must say about a site (a list of
  call sites, a later format version) is open.
- **Shipping tables.** Beside the library file (`NAME.lunits` next to a
  userlib), inside it (behind the relocation data, #1196), or in a file
  of their own per library set; what the original compiler and
  AmiBlitz3 do with each.
- **Matching a table from a file.** A loader of tables from files
  compares stored values only (D3): the CRC computed in the build would
  have to be stored on the library's side too (in the library or its
  metadata; a format question, see "One metadata file"); for a library
  without a stored value, either number and length only, or the table
  is not used. The user (2026-12-13) on the CRC's cost: "Macht ein
  'CRC-32 des Codes' das nicht zu langsam?"
- **BigLibs.** `acidlibs` is one file of many libraries: one table per
  contained library, in one `acidlibs.lunits` or beside the BigLib;
  matched by number, code length and CRC (D3).
- **Floppy space.** A rough estimate of 50 to 80 KB for the tables of
  all of `acidlibs` (not measured); a compact encoding (delta offsets,
  variable-length numbers) and a measurement before the first disk
  layout with tables.
- **One metadata file.** One file with all a library set's metadata
  (token tables, offsets, units, relocations), read at start instead of
  the library headers. It touches acidlibs-on-demand's compacted headers
  (spec `compiler/library-loading`: "Only the headers of acidlibs stay
  resident", the entry table and the tokejsr table built at load).
- **Tables from BB2 source:** #1372 (same format, D3).

## Findings of the implementation

- **The header's padding (task 1.3).** The section `.blitzlib.head` is
  aligned to 4 with `-fdata-sections`, so it can end up to 2 bytes behind
  the end of the token table (compilerlib: the table ends at $266, the
  section at $268). `blitzlib units` lets the header section run into the
  code when those bytes are 0 and starts the coverage of refusal 1 behind
  it; blitz2's code start (`codeoff`, the end of the token table) is
  unchanged and is the start of the table's code length and CRC.
- **Refusal 4 on real toolchain output (task 1.4).** A scratch edit of
  compilerlib with `bsr.w _q48mull` in `q48sub` (another section) leaves
  the library unbuilt: `refusal 4: RELRELOC16 reference at $3FC in unit
  .text.bl_asm_q48add to .text.bl_asm_q48mull`. objdump calls the
  PC-relative relocation of the Amiga hunk object `RELRELOC16`; every
  type other than `RELOC32` counts.
- **Where blitz2 keeps the table (task 2.2).** D5 puts the table and the
  per-pass unit addresses into `struct blitzlib`; its layout is the
  library file's (the sub table follows at offset 48) and the record of a
  BigLib image in memory (`struct librec`) fills the 32 bytes of its hunk
  header, so neither has room. `asmlibs.c` keeps them beside the embedded
  table (`struct libunitsat`, `libunitsof`), attached in `fixlibs` after
  every load; the room for compilerlib's unit addresses is 64
  (`LIBUNITS_MAX`), checked in the build (`blitzlib unitmatch
  --max-units 64` in the step of the core).
- **Direct mode (task 4.3).** A direct-mode line is compiled by the
  original evaluator path for some operations: `r=x*y` of two Quicks
  calls lmullib's `quickmult` there, not compilerlib, so the test of D6
  uses the routines of a Quick under a Long type so far (`n=k*x`:
  mixmult, `m=k/x`: lqdiv), which reach compilerlib in direct mode. The
  previous blitz2 gives the same results (the tests run with the prev
  build's compiler in a scratch environment: both pass).
- **The entries compiled code does not call (task 4.5).** q48add, q48sub,
  l2q48, q2q48, q48floor, q48trunc and q48sat are written inline, and
  lqdiv is reached only from a direct-mode line: a `/` with a Quick-class
  operand is of Quick class (`exprtyping.c:2762-2763`) and goes to the
  48.16 division (`exprtyping.c:1926-1936`) before `ETY_MIXED` could be
  recorded (`exprtyping.c:1765`). The user's decision (2026-12-13): the
  seven stay until #1373 reworks compilerlib. A `SysJsr` in inline
  assembler still places their units (`tests/perf/bench/bcompilerlib.bas`).
  Details: `reports/units-check.md`.
- **The CD's list of differences (task 5.2).** `corpusrun cd` cut its
  line `prev differs in:` at 4096 bytes (`cdcmp.c`'s `text_add`), so a
  list made from it missed 56 of the 129 sources; fixed in a commit of
  its own. The list and the analysis: `reports/prev-intended.md`.
- **Free memory against prev (task 5.3).** `blitz2-compiler` (+2,048
  bytes) and `ted` (+2,544 bytes) grew by the placement code and the
  embedded unit table: 2,512 bytes less free memory after the start on
  the A500 than prev, 64 bytes more after CREATE EXECUTABLE
  (`reports/measurements.md`). The test `memory_a500` (against the
  original) passes.

# Design

## Context

See proposal.md, "Why". The user's decisions this change carries out
(decisions repository, `rounds/first-release/decisions.md`; quoted, not
reworded):

- "2026-12-05 Memory: criterion, on-demand acidlibs, stack, help texts,
  1.3 crash", status active: Quote (1) "Mindestens wie das Original
  (Recommended)" (rule: on a 1 MB A500, after start and load and after
  compiling, at least as much free memory as BB2 2.10); Quote (2) "Ja,
  ohne Cache (Recommended)" (rule: blitz2 keeps the acidlibs headers
  resident and reads a used library's code and relocations at compile
  time; no cache; the file format stays); Quote (4) rule: "help texts
  loaded on demand; ... DEFAULTDBUG and the object buffers stay loaded at
  start".
- "2026-12-05 Memory work in parallel; the library rounds after it",
  status active: Quote (1) "Alles drei Agents (Recommended)"; Quote (2)
  "Erst nach Punkt 3 (Recommended)" (the per-library rounds wait until
  on-demand loading is built and measured).

What the code does today (main, 2570376da):

- `loadlibgroup` (`asmlibs.c:1442`) reads `acidlibs` and `deflibs` whole
  into one buffer each; `linklibgroup` links the structures in place
  (each library: file length, 32 bytes of hunk header, the hunk contents:
  structure, token table, max-info block, code; then `HUNK_RELOC32`).
  `fixlibs` (`asmlibs.c:1670`) walks the token tables, links the token
  nodes into the token list and sets `maxinfo` = the end of the max-info
  block = the start of the code. The help text of a token is the string
  behind its name in the token node; TED shows it in the screen title on
  Help (`programs/ted/src/mouse.c` `help`, `help_core`); TED, the debugger
  and `debuglib` walk the token list (`docs/architecture.md`, 3.1).
- The code is read in these places: `uselib3a` (`asmlibs.c:1082-1131`: the
  copy into the program's library area `lib`, the relocation, the
  `tokejsr` scan `handlejsrs` 1312-1326), `tokecode` (`asmlibs.c:1268`,
  `1285`: the first word of a routine, `$Axxx`), `doajsr2` and `ajsruse`
  (`libcall.c:1280-1316`, `1371-1382`: the `$A0xx` prefixes, the `Dc.l` of
  a Blitz-mode variant, the inline code copied with `pokecode2`), and the
  constant evaluation (`libcall.c:1276`: `jsr` into the library in
  memory; only `LIBF_CONSTOK` libraries, `uselib3a` refuses others with
  `badconerr`). `uselib2` (init/finit dependency lists), `maxit`
  (`data.c:1751`), `sendmd` (`libcall.c:1520`), `getmaxlib`/`maxjsr`
  (`tokens1.c`), `libcall.c:1088` read the header.
- Measured on the built `acidlibs` (282,652 bytes, 84 libraries; a
  throw-away reader in the planner's scratch, figures reproducible with
  `blitzlib`'s reader): headers 57,712 bytes (largest 4,482), code 199,844
  (largest library 16,452), relocations 20,404; help texts 11,121 bytes
  of text; `LIBF_CONSTOK` libraries 64080, 64735, 64835 with 594 bytes of
  code. `deflibs` (39 libraries): headers 51,080 (largest 6,750), code
  1,996, relocations 592, help texts 13,677 bytes. Longest help text 104
  bytes.
- Offsets into the header are stored in the file: `initsub`/`finitsub`
  (+22, +28: 77 of 77 in `acidlibs`, 74 of 74 in `deflibs` point into the
  header, to a nullsub entry), the five longs of `!libfin` (toke, load,
  save, use, free: 120 of 120 into the header) and some longs of the
  12-byte sub records (`Dc.l error1,code,error2`). Every such offset is
  covered by a `HUNK_RELOC32` entry inside the header: `acidlibs` has
  1,552 relocations below the code start = 1,304 sub-record code offsets
  + 77 init/finit + 120 `!libfin` + 51 error-area offsets (+$2C); the 39
  sub-record longs below the code start that carry no relocation are
  flags (`error1 = 1`, Blitz-mode only), not offsets. No relocation in
  the code points into the header.
- The object buffers (pc, lib, data1, data2) are one allocation of fixed
  size (`makeallox`, `stmts.c:713`); a compile that overflows them sets
  `nomemleft`, shows "Not Enough Object Memory" and may run the pass
  again with larger buffers or "make smallest code" (two passes;
  `compile.c:241-275`). `resetlibs` clears `LIBF_USED` per pass.
- `blitz2` and `blitz2-ab3` link the same core (`programs/blitz2/
  CMakeLists.txt`, `blitz2_core`); AB3 mode loads its four BigLibs with
  `loadlibgroup` too (`ab3libs.c:52`).

## Goals / Non-Goals

**Goals:**

- The resident memory of the libraries is the headers (without help
  texts) plus the `LIBF_CONSTOK` code, `deflibs`'
  code and per-library bookkeeping.
- During a compile at most one library's code is held besides the
  program buffers (option (a) of Q1), plus the relocations the compile
  applied.
- Every result byte-identical; the change is a rework of where blitz2
  keeps the code, not of what it does with it.

**Non-Goals:**

- Fewer bytes per compile in the program (#1196), smaller libraries (the
  library rounds), the compiler stack, the Kickstart 1.3 crash,
  DEFAULTDBUG and object buffers (proposal.md, "Not in scope").
- AB3 mode: its four library files keep their code resident and their
  help texts. AB3 mode is suspended (`ctest --preset oracle` needs
  `-DBLITZ2_AB3=ON`); `blitz2-ab3` shares the code and is affected in
  BB2 mode exactly as `blitz2`; AB3 mode is out of the first release
  (round rule (1)).

## Decisions

Ratings in the notation of the decisions repository's `catalog.md`.
Choices marked "planner's choice (Plan/Monitor)" are taken by the
planning agent (D-011 (b)); the coordinator records them.

**D1. A record per library in front of its structure.** Every library in
memory gets a small record (where its code is: resident pointer or file
position and lengths; the file offset of the code start `codeoff`; its
group; the size of its allocation) placed immediately before its
`struct blitzlib`. The structure and the token table keep the file's
layout (the token list, the debugger, `debuglib` read them). For a
library kept as in the file, `codeoff` equals `maxinfo`; for a compacted
one (D5) `maxinfo` is the end of the compacted max-info block (used by
`LIBMAX_E`, `sendmd`) and `codeoff` the file's code start (used by every
code-offset computation: `off - codeoff + outaddr`, the relocation
`+= outaddr - codeoff`, `handlejsrs`). For the embedded `compilerlib`
the record lies in the 32 bytes of hunk header in front of each
structure; `loadalib` allocates it in front; one shared function frees a
library (used by `freeblitzlibs` and `ext_loaduserlibs`).
Alternatives: a separate table looked up by library (a search on every
`doajsr2`); a flag bit in `flags` (bits other than 14/15 belong to the
file). Planner's choice.
`Point: record in front of every library structure — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

**D2. All code reads through one access path.** The places listed in
"Context" read code only through one function (or macro) that takes the
library and a file-relative code offset; header reads stay direct. Done
first with the code still resident (task group 2), so that the prev
comparison proves the conversion alone before anything is read on demand.
An audit by grep of every address formed from a library pointer
(`(UBYTE *)bl +`, `(UBYTE *)l +`, `(ULONG)bl +`, `maxinfo`) is part of
that task; its list goes into `reports/access-sites.md`.
`Point: a code read missed by the audit reads a header byte or freed memory — L2 Possible / I5 Critical / E2 Reasoned → Decide` — this is the I5 risk of Q1 (a), see there; the mitigation is the audit list, the host tests of D4 and the prev comparison.

**D3. Where the code is during a compile (open question Q1; recommended
(a)).** (a) `uselib3a` reads the library's code and relocations from the
file into a temporary buffer (largest library 16.4 KB + 1.7 KB
relocations), copies and relocates exactly as now from that buffer, runs
`handlejsrs` on it, keeps the list of the relocations it applied (as
code offsets; only those it really applied: not the error-area ones
without runtime error checking, not those after `nomemleft`), and frees
the buffer. Later reads (`tokecode`, `doajsr2`, `ajsruse`) take the bytes
from the copy in the program's library area at `outaddr + off - codeoff`
and undo the relocation of any applied relocation they overlap (subtract
`outaddr - codeoff`); bytes that were not copied (error area without
runtime error checking, past the end of a full library area) are read
from the file. The kept relocations are freed when the next compile pass
starts, on RELOAD ALL LIBS and at the end. (b) The code of every used
library stays in memory from its first use until the next compile (the
direct mode needs it after the compile); simple, every read as today.
Consequences: see "Expected saving". (a) is the only variant that keeps
the compile within the 1 MB A500 for programs that use much library code
(the analysis: 10-140 KB of code per compile).

**D4. The header walk, the compaction and the help lookup as pure C.**
One module without AmigaOS calls (compiled into `blitz2_core` and into a
host snitch test): walk a library's hunk with bounds checks (the walk of
`fixlibs`, ending at the code start), compact its header (D5), and find
the help text of the N-th entry in a header as in the file. A second pure
module holds the read-from-copy logic of D3 (a): given the copy, the
applied relocations, `outaddr`, `codeoff` and a fallback reader, return
the original bytes. The host tests run them on every library of the
built `acidlibs`, `deflibs`, `compilerlib.big` and the RWE variants:
the compacted header walks to the same entries, names, forms and token
count; every remapped offset points at the same entry or name; each
help lookup returns the file's text; the read-from-copy logic returns
the file's bytes for every offset with runtime error checking on and
off and with a library area that ran full. Broken input (a header that
runs past the hunk, a relocation outside the hunk, a truncated reloc
block): the walk refuses it, and the loader leaves the library out as
it does for a short file today (#3).
Planner's choice.
`Point: pure-C modules tested on the host — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

**D5. Help texts out of the header, always.** `begin` (`main.c`) loads
the libraries and the loader compacts each header of `acidlibs` and
`deflibs` with the module of D4: every help text becomes the empty string
(name, 0, 0, padded to even), and every long of the header that a
relocation inside the header marks and whose value lies below the code
start is mapped to its new place (value minus the bytes removed before
it). A library whose known offset fields (`initsub`, `finitsub`, the
`!libfin` longs) point into the header without a relocation is kept as in
the file, as are `LIBF_CONSTOK` libraries (their code runs in place and
stays next to its header). There is no announcement and no dependence on
the editor: TED-C and the compiler are one program, and the original
TED no longer runs under blitz2-c (`docs/ted/comdata.md`,
`docs/architecture.md` 1.2). One test option of the headless editor
(`shared/edstub`, next to the other options in `direct.c`) turns the
compaction off for one compiler test, so that the uncompacted path stays
checked.
`Point: compaction always, reloc-driven remap — L2 Possible / I2 Medium / E3 Proven (counts above) → Plan`

**D6. The help call.** TED calls the compiler through
`programs/blitz2/src/b2api.h`, which gets one more function,
`ULONG b2_helptext(struct b2 *h, UWORD token, char *buf, ULONG size)`: it
copies the help text of the library token into `buf` (at most `size`
bytes) and returns its length, or 0 when the file cannot be opened, has
changed (D7), cannot be read, or memory runs out. TED's `help`
(`programs/ted/src/mouse.c`) calls it when the token's help text in the
list is empty and shows the result as a text from the list; with 0 the
title shows the name only (Q3 (a)). The compiler finds the library by the
token's range, opens the group file, checks size and date (D7), reads
that library's header as in the file into a temporary buffer (largest
6.8 KB), walks to the entry, copies the text, frees, closes; it works
after RELOAD ALL LIBS (#1368). The corpus, compiler and site tests run
with compacted headers.
Alternatives: a callback table entry filled in by an announcement
(needs the editor-compiler comdata interface, which no longer exists);
TED reading the library file itself (a second reader of the format).
`Point: the help call as a function of b2api.h — L2 Possible / I2 Medium / E2 Reasoned → Plan`

**D7. The library file.** At load blitz2 records per group the file's
size and date (`Examine` of a lock; works on Kickstart 1.3). A compile
opens a group's file at the first library read of the compile, checks
size and date with `Lock`/`Examine` before (a mismatch is the "changed"
error), seeks to the library's code and reads; the handle stays open for
the rest of the compile (all passes) and is closed by the function that
ends a compile, on every path (normal end, error through `err`, the
"Not Enough Object Memory" requester's cancel, STOP). A read in direct
mode or for the help call opens and closes the file itself. Errors
(texts: Q2) go through `err` at the current line; out of memory through
`nomemerr` ("Out of Memory", D-018: a notice, no retry).
Alternatives: keep the file open from the start (holds a lock on the
file between compiles; a floppy cannot be swapped without a requester
when blitz2 reads); no change check (a replaced file gives wrong code).
`Point: open per compile, size and date check — L2 Possible / I2 Medium / E2 Reasoned → Plan`

**D8. What stays resident.** `LIBF_CONSTOK` libraries (whole, as in the
file); `deflibs`' code (1,996 bytes: one more file open per compile for
2 KB is not worth it; its help texts are compacted too); `compilerlib`,
userlibs of `blitz2:userlibs/`, AB3 mode's four files (code resident, as
today). The group is read at start one library at a time through one
temporary buffer of the largest library's size (no 282 KB block).
`Point: deflibs code and AB3 groups resident — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

**D9. Read again per pass.** "Make smallest code" and the retry after
"Not Enough Object Memory" run `dopass` again; each pass reads the used
libraries again (keeping them across passes would hold their code during
the whole compile, the memory (a) saves). Speed only.
`Point: read per pass — L2 Possible / I1 Low / E2 Reasoned → Monitor`

**D10. The memory test and the timing.** The analysis' driver
(`memdrv.c`, decisions repository `tasks/memory-analysis.md`) is
committed under `tests/memory/` (C, built with the Amiga toolchain; rule
6), with a committed synthetic source of the analysis' size (about 870
lines, 20 KB tokenised, a typical set of libraries) and a registration
in CMake. It runs on `amiga_run --machine a500 --cold --set
chipmem_size=1 --set bogomem_size=2` (512 KB chip + 512 KB slow) for the
port and for the CD's original (label `originals`); the port's figures
are compared with the original's. While the port misses the criterion
the test carries `bug-port` with an issue (spec testing/memory-
measurement). The timing uses the emulated clock (`DateStamp` ticks of
the emulated machine) with the ADF in `DF0:` at the real drive speed
and on the hard file, for the port and the prev build; reported only.
`Point: the criterion test as bug-port while it fails — L2 Possible / I2 Medium / E2 Reasoned → Plan`

**D11. `defaultdbug` is loaded at the first compile that needs it
(L1).** Today the start loads `Blitz2:defaultdbug` (`main.c:585-588`);
it is used only at `libcall.c:952`, never for an executable. It is
loaded at the first compile that needs it, and stays loaded after that
(as it does after the start today). Errors: a file that cannot be loaded
gives, at the compile, the user-visible behaviour the start gives today
(the implementer checks it first and keeps the message text unless it
cannot apply at a compile). Measured by the analysis of 2026-12-12 on the
1 MB A500: +28.5 KB (29,192 bytes) at every sample point; alone it
leaves CREATE EXECUTABLE 280 bytes short (174,632 against 174,912
bytes). The gain holds until the first COMPILE & RUN with the debugger;
the memory test runs no program, so it sees it, and a user who compiles
with the debugger holds the debugger again afterwards. The cost is one
more disk access at that first compile. Results byte-identical.
Rejected by the user, 2026-12-12 (the analysis' levers L2 and L3):
- L2, free the kept relocations after CREATE EXECUTABLE (5.3 KB): "... finde ich nicht so gut, denn gleichzeitig soll die Wartezeit nicht
    auch in die Höhe schießen, w doch effektiv alles schon kompiliert ist
    und eigentlich einfach so funktionieren (startbar sein) sollte." (a RUN after it would
  read library code from the file in direct mode).
- L3, the compiler stack only around compiler calls (32 KB at start,
  loaded and compiled; 0 at the lowest point): "Augenwischerei".
L6 (per-library rounds) and L7 (#1196) stay outside this change.
`Point: defaultdbug on demand — L2 Possible / I2 Medium / E2 Measured → Decide (user: yes, 2026-12-12)`

**D12. Relocation offsets in blocks of 4-byte entries (L4).** The
offsets of a compile (`addoff2`, `parse.c:356`) are 8-byte nodes
(`struct offnode`, one allocation each, `blitz2.s:7006`) held until the
next compile; the port holds 2,963 of them (23,704 bytes) for the test
source, the original 2,338 (18,704). Chained blocks of 4-byte entries
(the file holds them as 4 bytes each) in the same order halve the
holding and drop the per-allocation overhead; estimate about 11.6 KB at
"compiled" and at the lowest point for the test source (5.0 KB would be
parity with the original). The order is kept so that every executable
stays byte-identical. The 12 uses of `firstoff` in 6 files are adapted;
`eval.c:1716` takes the list head as the mark of a fold and needs a mark
that works across blocks (a block and an entry index). Together with D11
the port ends about 11.6 + 28.5 - 28.8 = 11.3 KB above the original at
"compiled" by the analysis' figures.
`Point: offsets in blocks — L2 Possible / I2 Medium / E2 Measured → Decide (user: yes, 2026-12-12)`

**D13. Linear compaction (S1).** `libhdr_compact` loops over all of a
library's relocations for every entry and sub record (`keepsout`
`libhdr.c:287`, `mapvals` :319, `subcount` :273: 240,702 loop turns for
`acidlibs`, 5,129 relocations, 1,070 entries) and walks the header four
to five times (:346, :371, :383, :398, :411). On the hard disk it takes
9.84 s of the start's 14.8 s (prev: 3.4 s); with the compaction skipped
the start is 5.5 s to "settled". One walk and one pass over the
relocations (a table of the entries' help ranges and sub records, a binary
search per header relocation) gave, in the analysis' prototype
`compact2.c`: compaction 9.84 -> 2.18 s, the start 15.2 -> 7.6 s on the
hard disk (7.7 s saved) and 69.9 -> 62.9 s from floppy (7.0 s saved);
headers byte-identical to `libhdr_compact`'s with the same return value on
all 123 built and all 123 CD libraries (`compilerlib.big` not covered; the
refusals of broken inputs not tested). The user, 2026-12-12: "Start: S1".
Not taken: S2 (the compaction takes over the loader's walk, about 0.9 s)
and S3 (the next length read together with the image, about 0.35 s). S4 (no
compaction) would fail `memory_a500`. The file format stays (rule (2) of
2026-12-05): no precomputed compaction.
`Point: linear compaction — L1 Unlikely / I1 Low / E2 Measured → Decide (user: yes, 2026-12-12)`

**D14. The entry table.** CREATE EXECUTABLE always compiles twice ("make
smallest code", `main.c:928-929`, `compile.c:254-261`); each pass reads
each of the 39 libraries that are not resident once (0.47 s each from
floppy, 34 to 10,086 bytes, 80,870 bytes per pass). The default Libs
Buffer (32,768 bytes, `data.h:251`) is smaller than the about 70 KB of
library code of the test source, so in pass 1 `uselib3a` cuts the copy of
14 of the 39 libraries (`asmlibs.c:1263-1271`, D3 (a)) and every later
read of a code word of those libraries goes to the file as a Seek and a
Read of 2 bytes (`libread`, `asmlibs.c:2343-2348`; `libcode_read`'s
fallback `libfilecb` :2304): 525 reads at 102 places per CREATE
EXECUTABLE. The readers are the `$A000`/`$A001` prefix tests of
`doajsr2` (`libcall.c:1211-1242`), `ajsruse` (:1301, :1311), the token
paths (`asmlibs.c:1448`, :1465) and `tokecode`. Measured by the analysis:
3.2-3.5 s on the hard disk, 58-87 s from floppy (86.7 s on its disk; about
58 s on the report's disk by subtraction, derived, not measured). Pass 2
has exact buffers and no small read. Any program with more than 32 KB of
library code meets this at every CREATE EXECUTABLE with default options;
D3's estimate counted one seek and read per library and pass.

The decision: at load, while each library image is in the load buffer
(D8), a table is built per library of the words the compiler reads at a
routine's start outside the copy: per entry (token/form, init/finit and
the other read sites above) the `$A000` prefix with the inline length and
the inline body, the `$A001` prefix with the Blitz-mode variant's offset,
or "plain routine". It is kept with the header for the session (rebuilt on
RELOAD ALL LIBS); `libread`, `libcodew` and `libcodel` take these words
from the table, so no 2-byte read from the file remains. The size of the
table for `acidlibs` and `deflibs` is measured first; if it is clearly
above about 5 KB the implementer stops and reports. Results byte-identical.

Not the cache the user declined on 2026-12-05 ("Ja, ohne Cache
(Recommended)", about library code): the table holds metadata words and
short inline bodies, built at load without further reads, not code read
from the file at compile time and kept. The user's question: "Und was wäre
mit einem Cache der Einsprungwörter? Also für Library/Token oder was sonst
noch benötigt wird?"; his decision, 2026-12-12: "Ja, S1 und die
Einsprung-Tabelle aufnehmen". The analysis' C1a (words taken from the
buffer before it is freed, kept for one pass), C1b (a memo of the 2-byte
reads) and C1c (the buffer of a cut library kept for the pass: 45-46 KB
less at the lowest point) are not done. Still outside the change: the 78
library reads of a CREATE EXECUTABLE (36.5 s from floppy, the floor at
prev + 37 s for this source without holding library code; C3 and C4 hold
code and are not recommended), the 14-15 KB/s of the floppy at the start.
`Point: entry table instead of reads past a full library area — L2 Possible / I2 Medium / E2 Measured → Decide (user: yes, 2026-12-12)`

**D15. The measuring pass reads no library code (S5).** The measuring pass
of "make smallest code" is the pass whose output is certainly discarded:
option selected and `smallpass == 0` (the test `asmfixer` already uses,
`asmlibs.c:355`). It runs for every CREATE EXECUTABLE (`main.c:928-929`),
for a COMPILE & RUN with the option set, and for the "+150%" retry with the
option set (`compile.c:255`, :263-284). Pass 1 hands pass 2 only four
sizes (`bigpc`, `lib`, `data1`, `data2`, `alloxadj` `stmts.c:791-797`);
nothing kept depends on the copied bytes (analysis `pass1-nocode-analysis`,
decisions repository `tasks/`, main 8cbd75803, source reading and a host
count, no prototype and no emulator run). What pass 1 reads of the code
besides the words at the routine starts (the entry table, D14) is the
`tokejsr` markers at the relocation sites: form and token of each.

The decision: in that pass `uselib3a` neither reads the library code from
the file nor copies it. It takes the length from the header (as the cut
path `cp = 0` already does, `asmlibs.c:1264-1270`), sets `nomemleft`
exactly as today (`cp < len`, :1271-1272) and skips `libtmpread`.
`handlejsrs` (:1493-1508) takes form and token of each `tokejsr` from a
table built at load beside the entry table (D14, rebuilt on RELOAD ALL
LIBS): one entry per distinct (form, token) pair per library (safe: all
`tokejsr`s of a library are added in one `handlejsrs` call and `fixjsrs`
calls `tokecode` once per node, `asmlibs.c:1346-1368`). Counted on the
built `acidlibs`: 287 `tokejsr` relocations in 53 libraries, 205 distinct
pairs, 1.0 KB (1.3 KB with every occurrence and a count word per library);
the size is measured first, as in 6.7. `maketjsr` gets a scratch long
instead of a site in the copy, so `fixjsrs`' write (:1358-1362) stays
harmless. The relocation offsets (`addoff2`) are not needed: the list is
freed at the start of the next pass (`compile.c:853`, :317). The prefixes
and inline bodies come from the entry table as today. Pass 2 is unchanged
and writes the executable; it reads every library itself (D9), so the first
read of the library file moves from pass 1 to pass 2.

Expected (derived from `reports/timing.md`, not measured): CREATE
EXECUTABLE from floppy 16-18 s faster (121.5 -> about 104 s; prev 87.7 s),
hard disk about 0.5 s (0.5-0.8 s), the start about 0.2-0.4 s slower (one
more pass over the 5,120 relocations, a guess). Memory about -1.5 KB at
every point: the margin at "compiled" +4.3 -> about +2.6 KB (criterion
stays met), the lowest point (not judged) about -2.8 KB. The user,
2026-12-12: "Was spricht gegen (A)? Für mich sieht das wie die beste Option
aus, weil 1. Die Start-Geschwindigkeit ist mit der des Originals
vergleichbar, 2. -17 Sek. für CREATE EXECUTABLE ist immens und der
Speicher-Verbrauch ist ein guter Tausch." Like D14 the table holds
metadata words taken at load, not library code (the cache declined on
2026-12-05 is not reintroduced). Results byte-identical: pass 2 is not
changed. A wrong table shows as too small a size ("Not Enough Object
Memory" in pass 2, every job test fails), or too large, which the prev
comparison does not show; hence the size check.

The size check, on the user's remark "Ja, wir können es für die Abnahme
reinnehmen. Vielleicht hinter einem `#define` versteckt, das man von
Außen vorgeben könnte?": pass 2 must end with exactly the four sizes pass 1
measured (`bigpc - pcat`, `lib - libat`, `data1 - data1at`, `data2 -
data2at` against `maxpc`, `maxlib`, `maxdata1`, `maxdata2`, word-rounded,
the 1,024 of `!makeexec` aside). It is compiled in only when a define is
set from outside (a CMake option, for example `BLITZ2_SIZECHECK`, default
OFF): set for the test programs of the acceptance run so that `ctest
--preset all` checks it, never in the shipped `ted` or `blitz2-compiler`.
The implementer finds how the compiler core is built for tedstub-c and for
ted and reports if the define cannot be limited that way. On a mismatch the
test program reports it (tedstub's log), and a test over the corpus and the
compiler tests compares. Allowed exception, named: the known
over-measurement of a 48.16 Select with constant Cases under `nomemleft`
(`p5caseconst` `eval.c:9883`, `selq48case` `eval.c:9925-9960`: the longer
general comparison is written, pass 1 measures the same or more; it exists
today for programs whose pass 1 overflows a buffer). A broken-input twin (a
deliberately wrong pass-1 size) must fail.

Not taken: the strict variant with relocation counts per library (324
bytes and dummy `addoff2` calls). The analysis reasons that `reloffs.count`
cannot differ in a way that matters (`p5caseconst` refuses only when the
count changed during a Case, and a library's relocations enter the list
only when code calling it is written, `uselib3`, `asmlibs.c:1177-1200`);
the size check confirms this on the corpus. Not taken either: reading only
the relocation block (still one seek and read per library; the markers lie
in the code).
`Point: pass 1 without library code — L2 Possible / I2 Medium / E2 Derived → Decide (user: yes, option (A), 2026-12-12)`

## Expected saving (E2, from the analysis' numbers; the measurement of task 6.2 decides)

Free memory on the 1 MB A500 (512 chip + 512 slow), without the
driver, the analysis' program:

| Point | Original | Port today | Port with this change, Q1 (a) | Q1 (b) |
|---|---|---|---|---|
| after start and load | 253 | about 18, load fails | about 266 (+222 code and relocations, +26 help texts, -3 records) | about 266 |
| lowest point of the compile | (fits) | not reached | about 30-35 (one library's code held) | 266 - 143 - 65 - X: fails for X above about 55 KB |
| after CREATE EXECUTABLE | 141 | not reached | about 113-118 | about 118 - X |

X is the code of the libraries a compile uses (10-140 KB by the
analysis). The port's compile itself needs 143.5 KB against the
original's 112.7 KB (2 MB reference: used memory from "started with
source" to "after CREATE EXECUTABLE"); its cause is not analysed (likely
the larger library code in the enlarged object buffers: the executable
is 170,160 against 140,012 bytes). So with (a) the criterion "after start
and load" is projected met (about +13 KB), "after compiling" projected
missed by about 23-28 KB. The remaining levers are outside this change:
the compiler stack (9-12 KB if a safe smaller value exists, rule (3)),
the per-library rounds (they wait for this change, rule (2) of the
second entry), #1196.

Speed (estimate; task 6.3 measured, and the estimate was wrong): from
floppy each library a compile uses is a seek and a read (3-15 s per
compile was estimated; CREATE EXECUTABLE always compiles twice, so each
of the 39 non-resident libraries is read twice, 0.47 s per read, 36.5 s in
all for the test source); the help call one seek and a read of at most
6.8 KB; the start reads the same bytes as today. The estimate missed the
reads past a full library area (D14) and the compaction's cost (D13).

### Measured (memory test of task 6.1, 1 MB A500; analysis of 2026-12-12)

The estimates above are superseded by the test's figures (free memory
in KB, port / original, groups 1-4 merged, before D11 and D12):

| Point | Port | Original | Difference |
|---|---|---|---|
| started | 271.8 | 261.7 | +10.1 |
| loaded | 241.8 | 231.7 | +10.1 (met) |
| compiled (after CREATE EXECUTABLE) | 142.0 | 170.8 | -28.8 (missed) |
| lowest point (sampled) | 136.8 | 170.8 | -34.0; by the trace about 136.0 / 164.3, -28.2 |

The compile costs the port 39,832 bytes more than the original (the port
starts 10,336 bytes ahead). By the allocation trace, held after CREATE
EXECUTABLE: the object buffer 122,544 against 93,096 bytes (+29,448:
library code alone, the library area 75.3 against 45.6 KB), the offset
nodes 23,704 against 18,704 (+5,000), the relocations kept per library
5,384 (port only); labels, variables, types and the rest are equal. No
leak, no extra file buffer, no additional fragmentation.
Levers taken: D11 +29,192 bytes, D12 about 11.6 KB; with both the port
is expected about 11 KB above the original at "compiled" (task 6.2
measures). Not taken: L2 (5.3 KB) and L3 (32 KB), rejected (D11); the
library code size (L6, L7) stays outside this change.

## Byte-identity, and how it is checked

The change alters what blitz2 holds in memory, not what it emits. Checks:
the prev build (`cmake --preset amiga -DBLITZ2_PREV=ON`, tests/README.md
"The prev build") and `ctest --preset all` after each task group that
touches the compiler (groups 2, 3, 4), no `PREV_INTENDED` for a result;
`ted_ab` (Cc against Pc, including 27-help) and, before the merge of
group 4, `ted_ab_originals` (27-help, R5 against Cc, unchanged); the host tests of D4. The
programs `blitz2`, `blitz2-ab3` and `ted` change (rule 3: checked by the
tests, named in the commit messages). `acidlibs`, `deflibs` and the
library files are not touched (`prev_results`).

## Risks / Trade-offs

- [A code read not converted (D2)] → the audit list, the conversion
  proved alone by the prev comparison, the host test of the read logic.
- [The copy in the program changed before a later read: a program run
  from the editor writes into its own library code, the debugger patches
  it; direct mode then reads the changed bytes] → only prefix words and
  inline code are read later, which libraries do not write;
  `Point: later reads see a copy the run changed — L1 Unlikely / I5 Critical / E1 Assumption → Decide` (part of Q1 (a); a short check: grep the libraries' sources for writes into their own code area, and one `ted_ab`-style case "compile, run, direct mode call of an inline routine").
- [Single-floppy A500: the Blitz2 disk must be in a drive at every compile
  and Help press] → inherent in decision (2); Q4.
- [`first-release` scripts time out on the floppy] → its task 4.x time
  limits are raised by the timing of 6.3 (relation below).
- [Fragmentation: about 123 header allocations] → measured in 6.2 (the
  largest free block is in the samples).

## Overlaps with open changes

Files two open changes would edit: `programs/blitz2/src/asmlibs.c`
(`ab3-mode-g5`: assembler tables; `compiler-function-optimizer`:
assembler label references; this change: the library functions);
`programs/blitz2/src/libcall.c` (`console-break-option`: `makelsub3`;
this change: `doajsr2`, `ajsruse`, `sendmd`); `programs/blitz2/src/
compile.c` (`blitz-coverage`, `compiler-function-optimizer`,
`console-break-option`; this change: the end of a compile);
`programs/blitz2/src/ab3libs.c` (`ab3-libs-variant`: the file list; this
change: the free call in `ext_loaduserlibs`); `tests/README.md` (most
open changes, own sections). All in other functions or sections; no
order needed.
`Point: merge conflicts in the shared files — L2 Possible / I1 Low / E2 Reasoned → Monitor`

## Relation to first-release

No contradiction found. Points: (1) its emulator tests (tasks 4.2, 4.4,
4.6) run blitz2 from the ADF in `DF0:`; with this change every compile
reads from the floppy, so their time limits follow the timing of task
6.3; (1a) after tasks 6.6 and 6.7 the time limits of `reports/timing.md` need
new figures (they were derived from "2 s per library", which the analysis
found wrong, and from the measured 184 s that includes the 525 small
reads); (2) its task 4.3 (1 MB chip only, `bogomem_size=0`) measures
another configuration than the criterion (512 chip + 512 slow) and
should run after this change; (3) its design D6 still speaks of the
programs being "about 230 KB larger" (older figure; not this change's to
edit). `Point: release tests time out on the floppy — L2 Possible / I2 Medium / E2 Reasoned → Plan` (a note for that change's implementer, through the coordinator).

## Open Questions (the user's; also in the planner's report)

Answered by the user on 2026-12-05: (a) for each of Q1-Q4
(rounds/first-release, entry "acidlibs-on-demand: Q1-Q4"). The options
are kept below for the reasoning.

**Q1. Where the code of a used library is during and after the compile.**
(a) Recommended: read into a temporary buffer at the first use, copied
into the program as today, freed; later reads from the program's copy
with the relocation undone, the relocations applied kept until the next
compile (a few KB; they are bookkeeping for that compile's direct mode,
not a cache: the next compile reads again). (b) The used libraries' code
stays from its first use until the next compile. Consequences: (a)
keeps the compile within 1 MB (lowest point about 30 KB free) and gives
about 113-118 KB after the compile; more code to get right (D2, D3),
I5 if a read differs (results change), caught by the prev comparison
for the programs in the tests. (b) is simple and reads exactly as
today, but holds 10-140 KB more during and after the compile: the
analysis' program would not compile on the 1 MB A500, and "after
compiling" falls further below the original. The reading "the kept
relocations are no cache" is the planner's; it touches the wording of
rule (2).
`Point: Q1 (a) — L2 Possible / I5 Critical / E2 Reasoned → Decide`
Evidence raised by: one emulator run that prints the sum of the code
sizes of the libraries the analysis' program (and three corpus programs)
use, X.

**Q2. The texts of the new compile errors.** (a) Recommended: "Library
file not found: NAME" (the text AB3 mode already uses for a missing file,
#1210) when the file cannot be opened; "Library file changed: NAME" when
size or date differ (the user then chooses RELOAD ALL LIBS); "Library
file not readable: NAME" for a short read. (b) One text for all three
("Can't read library file: NAME"). (c) Other wording given by the user.
`Point: Q2 (a) — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q3. Help text that cannot be read.** (a) Recommended: the title shows
the name alone, no message (as an empty help text; the OOM rule's "else
fail silently" in spirit). (b) The name and a short note, e.g. "(no help
text)". (c) A beep and the old title.
`Point: Q3 (a) — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q4. The floppy consequence.** With rule (2) a one-drive A500 working
from a data disk is asked for the Blitz2 disk at every compile (and at a
Help press on a library token), where the original read it only at the
start. (a) Recommended: accept it as the consequence of "ohne Cache" and
name it in the release notes. (b) Revisit rule (2) for floppy users (a
cache, which the user excluded).
`Point: Q4 (a) — L3 Likely / I3 Observable / E2 Reasoned → Decide`

## Findings of the implementation

**Group 1 (tasks 1.1, 1.2; `src/libhdr.c`, `src/libcode.c`).** The test
`blitz2_libhdr_files` prints the figures of each file; on the built
files of 6d78d4c1b:

- The figures of "Context" are reproduced: `acidlibs` 84 libraries,
  headers 57,712 (largest 4,482), code 199,844, relocations 20,404 bytes,
  help texts 11,121 bytes, 1,552 header relocations = 1,304 sub-record
  code offsets + 77 init/finit + 120 `!libfin` + 51 error area, 77 of 77
  init/finit into the header, 39 unrelocated sub-record longs,
  `LIBF_CONSTOK` 64080 (166 bytes of code), 64735 (242), 64835 (186) =
  594; `deflibs` 39 libraries, headers 51,080 (largest 6,750), code
  1,996, relocations 592 bytes, help texts 13,677, 74 of 74 init/finit
  into the header. "Largest library 16,452" is the hunk of that library
  (header 152 + code 16,300); its code alone is 16,300. Longest help
  text: 86 in `acidlibs`, 104 in `deflibs`.
- The compaction saves 11,130 bytes in `acidlibs` and 13,722 in
  `deflibs` (24,852 together; the table's "+26 help texts" is about 1 KB
  high). Of the 197 mapped longs of `acidlibs`, 173 point at an entry,
  24 (the first long of each `!libfin`, "toke") at a token's name.
- The relocation lists are not sorted (73 of 84 `acidlibs` libraries,
  also the CD's `ACIDLIBS`): nothing may assume an order.
- RWE userlibs (e.g. `riintuilib`) have `initsub`/`finitsub` pointing
  into the code; `uselib2` reads their dependency list at `l + off + 6`.
  Harmless while userlibs keep their code resident (D8); group 3 must
  keep it so for any library whose `initsub`/`finitsub` is at or past the
  code start (none in `acidlibs` and `deflibs`).
- `uselib3a` reads `W_((UBYTE *)l + reloc)` for every relocation before
  it skips those in the header (`off < 0`); for a header relocation that
  is a header word (the high word of a small offset: never negative in
  the built files). Group 3, reading the code into a buffer, must keep
  that read on the header or skip header relocations first (the same
  result while no header long at a relocation is 0x8000 0000 or more).
- `libhdr_compact` works in place (the loader of 3.1/4.2 reads a library
  into its temporary buffer, compacts it there and allocates the
  compacted size). Besides the refusals of D5 it refuses, keeping the
  library as in the file, a header relocation at an odd offset or in a
  help text that loses bytes, a mapped long relocated twice or outside
  struct blitzlib, the sub records and the max-info block (where the
  walk reads), and a mapped value into a help text; none of the built
  libraries is refused.
- Adding the two modules to `blitz2_core` leaves `blitz2`, `blitz2-ab3`
  and `ted` byte-identical (nothing calls them yet; the link drops them).
- `blitz2_libcode_files` reads back 556 simulated `uselib3a` copies of
  the 84 `acidlibs` libraries (error checking on and off, a library area
  cut at a half, a third and at once, the relocations cut by nomemleft
  after half of them), 10,129 relocations undone; only 39 `$A000`
  inline prefixes lie at even code offsets. The fallback is never asked
  for a copied byte. As in `uselib3a`, a library area that runs full
  applies no relocation at all, so "applied relocations" are only those
  of a copy that fit and whose `addoff2` succeeded.

**Group 2 (task 2.1; the audit in `reports/access-sites.md`).**

- The record (`structs.h`, `struct librec`, `LIBREC(l)`) is 24 bytes and
  ends with the hunk header's last long (the hunk's size in long words),
  which it keeps: `linklibgroup` links the embedded `compilerlib` again at
  every `loadlibs` and reads that long each time. The record of a BigLib
  library lies in the hunk header of the group buffer (or of
  `compilerlib` in the program), that of a userlib at the start of its
  allocation (24 bytes more per userlib).
- The loaders fill in the group, the allocation and the hunk size;
  `codeoff` and `code` are set by `fixlibs` from its walk, as long as the
  header is as in the file. The loader of group 3, which separates header
  and code, takes them over (`libhdr_walk`).
- `libread` reads an offset below the code start from the header in
  memory. Through it go the word at a header relocation (`uselib3a`'s
  `tokejsr` test, `handlejsrs`) and `uselib2`'s dependency lists, which
  lie in the header for `acidlibs` and `deflibs` and in the code for RWE
  userlibs. With a compacted header (group 4) a relocation's position is
  still a file offset: the finding of group 1 on `uselib3a` applies.
- `uselib3a` copies with one `libread` of the words that fit in the
  library area; `nomemleft` and `lib` as the word loop had them (at least
  one word, the words from `data1at` on passed).
- No new kind of code access since the list of "Context"; it missed only
  header and max-info reads (listed in the report).
- AB3 mode is not configured (suspended); configuring it with
  `-DBLITZ2_AB3=ON` fails on main df5692c97
  (`tests/ab3/equivalence-subset.txt` names
  `bug_orig/compiler-compare-right-operand-refused-const-param`, which is
  not a source of the equivalence passes), so `ab3_cli_prev` and the cells
  of `tests/ab3` were not run; `ab3libs.c` was compiled alone with the
  build's flags and `-DBLITZ2_AB3=1`, without warnings.

**Group 3 (tasks 3.1, 3.2, 3.3).**

- 3.1 and 3.2 are one commit: a library whose code stays in the file has
  no relocations in memory either, and `uselib3a` cannot relocate without
  them, so the loader of 3.1 does not work without the read at the use of
  3.2 (a first state with the loader alone failed every compile).
- The loader (`asmlibs.c` `loadlibfile`) reads the file sequentially: the
  length long, then the image into the temporary buffer, which grows when
  a larger image comes (no pass over the file first to find the largest);
  it ends at the largest image (18,488 bytes for `acidlibs`: hunk
  header, hunk and reloc block). A library whose image `libhdr_split` or
  `libhdr_walk` refuses is left out.
- A library that stays resident (`deflibs`, `LIBF_CONSTOK`) keeps the rest
  of its image as in the file (code, the reloc block, `HUNK_END`), so that
  the word `uselib3a` copies past the end of a library without code comes
  from the bytes the file has there, as before. Its relocations are part
  of its allocation (`freelib` frees separate relocations only for a
  userlib).
- The record grew to 32 bytes (`applied`, `copyend`, `napplied`): it still
  fits the hunk header of a library of a BigLib image in memory
  (`compilerlib`, AB3 mode) and still ends with `hunksize`.
- `fixlibs` sets `codeoff` and `code` only for a record whose `codeoff` is
  still 0 (`linklibgroup`, `loadalib`); `loadlibfile` sets them from
  `libhdr_walk`.
- Debug count (not committed; the counts of the library list at the start
  of a compile, run through `blitz2_array_index_code_prev`): `acidlibs` 84
  libraries, 3 with their code in memory (64080, 64735, 64835: 594 bytes
  of code), 61,090 bytes in the 84 allocations (headers 57,712, records
  2,688, the three images' code and tails); `deflibs` 39 libraries, all
  resident.
- `uselib3a` reads code and relocations in one read from the file
  position (code to the end of the hunk, then 12 bytes and the offsets of
  the reloc block, or the 4 bytes of `HUNK_END`) into a buffer that is the
  library's `code` until the relocations and `handlejsrs` are done. A
  `tokejsr` of the library makes `handlejsrs` use another library, whose
  `uselib3a` then reads its own buffer: more than one library's code can
  be held at the same time (as deep as `tokejsr`s lead from library to
  library), unlike the goal "at most one library's code". The buffers an
  error leaves held are freed by `libsdone` at the end of the compile.
- The relocations applied are all relocations in the code outside the
  error area that is not copied when `nomemleft` was clear at the copy,
  and none when it was set (`addoff2` does not change `nomemleft`, so the
  loop applies all or none); `libkeep` keeps them, and the end of the copy.
- `libcodeaddr` is used only by the constant evaluation, which
  `uselib3a` allows only for `LIBF_CONSTOK` libraries: always resident.
- The end of a compile is `compile` (`compile.c`), now a wrapper around
  the old body (`compile2`) that calls `libsdone` after it on every path
  (normal end, `err`, the requester's cancel, STOP: all return through
  it). Direct mode calls `libsdone` at both ends of `directcompile`
  (`stmts.c`); `freelibs` too. The kept relocations are freed in
  `resetlibs` (the start of each pass), in `menu8` and by `freelib`.
- The error texts name the file as blitz2 opens it: "Library file not
  found: blitz2:acidlibs", "Library file changed: blitz2:acidlibs",
  "Library file not readable: blitz2:acidlibs".
- Resolved in 3.4 (the user's decision of 2026-12-12, "Ok, Option (a)"):
  RELOAD ALL LIBS (`menu8`, blitz2.s:1778) reloaded only the libraries of
  `blitz2:userlibs`, not `acidlibs` and `deflibs`, so after "Library file
  changed" the next compile reported the error again. `menu8` now frees
  every library (`freelibs`: the kept relocations with their libraries,
  the file closed) and loads them as the start does (`makelibs`,
  `loadlibs`: the new size and date, the userlibs included); an extension
  of the port (#1368, `docs/blitz2/extensions.md`). `libsforget` had no
  other caller and is gone.
- Verification of 3.2 beyond the test suite (one-off, not committed):
  `DEFENDER.BB2` of the CD with an own `.xtra` (libs buffer 512 bytes,
  "make smallest code" off) through tedstub, current build and prev
  build: Compile/Run shows "Not Enough Object Memory" four times
  (INCREASE 150%) and is cancelled the fifth time, in both; then Create
  Executable with the same options (the first pass overflows the
  library area) writes the same executable (121,104 bytes) in both.
  "Make smallest code" itself is covered by every compile of the
  compiler tests: Create Executable sets it (`b2menu1`).
- The error paths of 3.3 are built, not yet tested by a test of their
  own (3.4).
- Task 3.3 was not ticked with its commit: its verification names the
  tests of 3.4 (ticked with them). The prev comparison of 3.3 is done
  (`ctest --preset all` without the site, bug-orig, originals and perf
  labels after a clean rebuild: 3,251 tests passed, `corpus_cd_prev`,
  `ted_ab`, `prev_results` among them).

**Group 3, part 2 (task 3.4).**

- The test form: a step of tedstub's job list, `cli=ID|COMMAND`, runs a
  command line between the jobs (dos `SystemTagList`, `NIL:` in and out;
  logged `CLI ID RC`), a `jobline` element of the test model with its
  block `compile.log.ID` and no compile result (`tools/lib/testconf`,
  the observation in `tests/corpus/runner`; tests/README.md "Command
  lines between the jobs"). Chosen over a `teddrive` step: the tests are
  tests of the model in `tests/blitz2/` with the original's cell, and
  tedstub already runs the jobs and RELOAD ALL LIBS (`menu=reload|8`).
  The commands change the cell's own copy of `blitz2:`.
- The tests (all `extension = 1368`; the original's cell, blitz2 1.95
  with the CD's libraries, compiles throughout: `compile == ok` as the
  declared deviations): `libfile-renamed` ("not found", renamed back it
  compiles), `libfile-resized` (Join with eight zero bytes, Copy over the
  file: "changed"; RELOAD ALL LIBS, then it compiles), `libfile-truncated`
  (a data source program cuts 4096 bytes off: "changed"),
  `libfile-redated` (SetDate: "changed"; RELOAD ALL LIBS, then it
  compiles), `libfile-readfail` (inject `readfail=acidlibs/1+1`: "not
  readable" at the first read of the driver's compile).
- inject's `readfail` counts the Reads per open of the file, once per
  open; blitz2 opens `acidlibs` at the load and again in each compile, so
  `readfail=NAME/N` alone hits the load first. It got `+SKIP`: the first
  SKIP opens of the name are not counted.
- The broken-input twins, checked once by hand (not committed): with the
  "changed" error taken out, `libfile-resized`, `-redated` and
  `-truncated` fail (the first two compile, the truncated file gives "not
  readable"); with "not found" taken out `libfile-renamed` fails; with
  "not readable" taken out `libfile-readfail` fails (the compile goes on
  with the bytes the buffer held); with `menu8` as in blitz2.s,
  `libfile-resized` and `-redated` fail at the compile after RELOAD ALL
  LIBS ("Library file changed" again).
- Out of memory at the read (`doallocerr` of the temporary buffer and of
  the kept relocations) has no test: the runner has no memory eater, and
  inject's `allocfail` selects by size, which here is a library's code
  size (`reports/access-sites.md`).
- A truncated file cannot give "not readable" by itself: its size
  differs, so the check at the first read gives "changed" first; only a
  read error (inject) reaches it.

**Group 3, part 3 (task 3.5).**

- A test of the model instead of a `ted_ab` script: `tests/blitz2/
  directmode-libcode` runs the driver from the editor (COMPILE/RUN) with
  runtime error checking and the scripted debugger module, which types
  two direct-mode lines at the program start: `c$=Chr$(66)` (Chr$ is
  inline code of stringfunclib: its `$a000` prefix and the code are read
  from the program's copy of the library and copied into the line) and
  `VWait:v=5` (VWait, intlib, has a Blitz mode variant: its `$a001`
  prefix is read and the Amiga mode routine called). The case checks c$
  and v. Both sides pass with the same assertions (the port with the C
  libraries; blitz2 1.95 with the CD's), so the port's direct mode gives
  the original's result; the `ted_ab` comparison Cc against Pc of the
  task's verification does not apply to a test of the model (its prev
  comparison compiles the driver only).
- The twin, checked once by hand (not committed): with the copy read 2
  bytes off in direct mode (`libread`, `c.copy`), the check `chr` fails
  (c$ is empty); `vwait` still holds (the misread prefix is no `$a001`,
  and the call goes to the routine's address, which does not come from
  the copy).
- In Amiga mode (the program and the direct-mode line) doajsr2 does not
  read the relocated long of a `$a001` prefix (the Blitz mode routine's
  address); only a line compiled in Blitz mode does, and the debugger's
  direct mode of a program in Blitz mode is not tested. The read logic
  that undoes the relocations is covered by the host test of group 1
  (`blitz2_libcode_files`).
- The calculator (`menu7`) reads no library code from the file: it
  evaluates constants only, `uselib3a` refuses a library without
  `LIBF_CONSTOK` there ("Can't use this Library!", `badconerr`), and the
  `LIBF_CONSTOK` libraries keep their code in memory (D8), which
  `doajsr2` calls in place (`libcodeaddr`). It has no test of its own
  here.

**Group 4 (tasks 4.1, 4.2).** The plan of D5 and D6 assumed the
editor-compiler comdata interface (the `'TEDm'` block, a register stub
with a4, an announcement through the edstub) and the `ted_ab`
combinations C5 (TED-C under the original blitz2) and Rc (the original
TED under blitz2-c). The change `compiler-static-library` (archived
2026-12-06, commit 3fcfa73fd) removed them: TED-C and the compiler are
one program, TED calls the compiler through `programs/blitz2/src/b2api.h`
and the compiler calls the editor through `b2host.h`
(`docs/ted/comdata.md`, `docs/architecture.md` 1.2); only R5 and Cc
remain (`tests/ted-ab/CMakeLists.txt:55-56`: `ted_ab` is Cc against Pc,
`ted_ab_originals` is R5 against Cc). The user decided on 2026-12-12,
"Option (B)": a function `b2_helptext` in `b2api.h`, the headers of
`acidlibs` and `deflibs` always compacted, no announcement, one test
option of the headless editor to turn the compaction off. D5, D6, the
delta specs, the proposal and tasks 4.1 and 4.2 are revised to this.

**Group 4, the implementation (tasks 4.1, 4.2, 4.3).**

- `b2_helptext(struct b2 *h, UWORD token, char *buf, ULONG size)` as in
  D6; `token` is the number of the token's node in the token list. TED's
  `helptoke` has bit 15 set (the tokenised form); TED clears it before
  the call, as its `findtoke` does. A first state that passed it with
  bit 15 got 0 for every token: `ted_ab` 27-help then differed Cc against
  Pc (title "NPrint " against the text) and `36-help-libfile` failed;
  that is the twin of both scripts.
- TED's title is built by `help_title` in TED's core (`services.c`, the
  part `.loop3`, `.loop4` of `help`), which calls the hook
  `call_helptext` (`hooks.h`): the compiler's `b2_helptext` in `ted`,
  0 in the command-line run (`clihooks.c`), the test's text in the host
  stubs (`ted_core_help`: the call, 0, a text in the list without the
  call, '(' without the blank, a text cut at 111 bytes). The buffer is
  112 bytes, `newsctit`'s size (longest help text in the files: 104).
- `libhelptext` (`asmlibs.c`) finds the library by the token range, the
  entry by walking the header in memory to the node with the token's
  number, checks the file's size and date (`libfilecheck`, shared with
  `libfileread`), reads the header as in the file (`codeoff` bytes in
  front of the code start) and takes the text with `libhdr_help`. To
  find a `deflibs` header in the file the record's `filepos` is now set
  for every library of `acidlibs` and `deflibs`, also with the code in
  memory (`libfileread` uses it only for code in the file).
- The loader compacts in its temporary buffer with `libhdr_compact`
  (not `LIBF_CONSTOK`, not with the test option) and allocates the
  compacted header, then for a library whose code stays in memory the
  rest of the image as in the file; `codeoff` stays the code start in
  the file, `maxinfo` (from `fixlibs`' walk of the header in memory) is
  the compacted one.
- Group 2's finding (relocation positions are file offsets): `uselib3a`
  and `handlejsrs` read the word at every relocation for the `tokejsr`
  test, also at the header relocations. For a compacted header
  (`maxinfo` is not `codeoff`) a relocation below the code start no
  longer addresses its long in memory; `relocw` gives 0 for it without
  a read. That equals the file's word: the long at a header relocation is
  an offset (below the code start, or a code offset of a sub record),
  whose high word is not negative, and `libhdr_compact` now refuses a
  header in which such a long has bit 31 set (none in the built files;
  host test case "a header relocation whose long is negative"). The
  other header reads below the code start take offsets from the header
  itself (`initsub`/`finitsub` for `uselib2`, the `!libfin` longs, the
  max-info block), which the compaction mapped, so `libread` reads them
  at their place in the compacted header; `libkeep` and the copy of
  `uselib3a` skip the header relocations already.
- The test option: `b2_keephelp(h, keep)` in `b2api.h`; the headless
  editor's frame has `edstub_keephelp`, which the program sets in
  `edstub_init`, and `edstub_session` (`direct.c`) calls `b2_keephelp`
  before `b2_load`. So that tedstub can read its job list there, the
  direct binding sets `edstub_arg` (the job list's name) while
  `edstub_init` runs; tedstub reads `helptexts=keep` from it. tedstub's
  step `help=ID|NAME` asks as TED's Help key does (`edstub_helptext`:
  `b2_helptext`, 0 on the comdata binding) and logs `HELP ID
  list|file|none TEXT`; in the test model it is a jobline step like
  `cli=` (`TC_JOB_HELP`, its block `compile.log.ID`, no host compile).
- Tests: `blitz2/helptext-file` (from the file; renamed away: none;
  renamed back; another date: none; after RELOAD ALL LIBS from the file;
  a `deflibs` token; the original: `list` throughout), `helptext-readfail`
  (inject `readfail=acidlibs/1+2`: none), `helptext-kept` (the driver
  compiled with the headers as in the file, the text from the list);
  `ted_ab` `36-help-libfile` (Cc only: `blitz2:` a copy in the run's
  work, RELOAD ALL LIBS, Help: the text; `acidlibs` renamed: the name
  alone, the editor goes on; renamed back: the text). teddrive got the
  step `cli "COMMAND"`.
- Memory, from the built files (`libhdr_compact` on every library the
  loader compacts): the headers of `acidlibs` 57,712 bytes before,
  46,582 after (11,130 freed); `deflibs` 51,080 before, 37,358 after
  (13,722 freed); 24,852 bytes in all. The three `LIBF_CONSTOK`
  libraries have no help texts; `libhdr_compact` refuses none.
- Untested: out of memory in `b2_helptext` (no memory eater; it returns
  0 as for a file that cannot be read); a Help press from the floppy
  (Q4, task 6.3).

**Group 6, the memory test (task 6.1).**

- `tests/memory/`: `memdrv.c` is the analysis' driver with two changes:
  a step `run COMMAND` (dos `Execute`, its output to `NIL:`), so that the
  driver runs in the foreground of the session script, samples after boot
  and starts `Run >NIL: Blitz2:blitz2` itself (the analysis ran the driver
  with `Run` before blitz2); and its own decimal parser instead of `atol`,
  which pulls in libnix20's `errno` (checklink-ks13 refuses it). The
  session (`memory.cmake`, a500, `--cold`, `chipmem_size=1`,
  `bogomem_size=2`, Stack 4000): after boot, blitz2 started, the version
  requester answered (`started`), PROJECT/LOAD of `memsrc.bb2`
  (`loaded`), CREATE EXECUTABLE to `TEST:memexe` (`compiled`, its lowest
  total since the executable's file requester is the lowest point of the
  compile). `Blitz2:` gets the CD's `DEFAULTDBUG` and an empty `userlibs`
  in both columns; the port also has `blitz2-compiler` there. Both
  sessions take about 28 s.
- The source `memsrc.bas` (generated once, committed): 884 lines, 19,483
  bytes tokenised, 47 procedures of twelve kinds (strings, maths, flow,
  2D graphics, files, windows, gadgets, lists, NewTypes, memory access,
  Data, menus). Its executable is 134,448 bytes (port) against 102,500
  (original); the analysis' source gave 170,160 against 140,012, so this
  source uses less library code than the analysis' one.
- First figures (main 00389ce1f, groups 1-4; KB, the driver loaded,
  chip + fast):

  | Point | Port | Original | Port - original |
  |---|---|---|---|
  | after boot | 804.7 | 804.7 | 0 |
  | started, no source | 271.8 | 261.7 | +10.1 |
  | started with source (loaded) | 241.8 | 231.7 | +10.1 |
  | lowest point of the compile | 136.8 | 170.8 | -34.0 |
  | after CREATE EXECUTABLE | 142.0 (largest chip block 83.5) | 170.8 (109.1) | -28.8 |

  After the start almost all free memory is chip (fast 0.1-2.7 KB). The
  compile takes 99.8 KB in the port (loaded to compiled) against 60.9 KB
  in the original. The criterion is met after start and load (+10.1 KB)
  and missed after CREATE EXECUTABLE by 28.8 KB, as "Expected saving"
  projected (23-28 KB): `memory_a500` fails.
- `memory_a500_broken` (the port's figures lowered by 1 MB) reports the
  shortfall at both points and passes.

**Group 6a, task 6.4 (L1, design D11).**

- What the start did for a missing or unreadable `Blitz2:defaultdbug`
  (`b2_ready`, blitz2.s:1438-1442): `LoadSeg` without a check, no
  message; `dseg` stayed 0, and a COMPILE/RUN with runtime error checking
  passed 0 to `dhandlerlib`'s init, which then starts no debugger: the
  program runs without it. There is no message text to keep; the compile
  gives the same behaviour (no message, the program without the
  debugger). A missing `Blitz2:` assign would show DOS's volume
  requester at that compile, as at the start before (not tested). So the
  spec's "the message the start gave before" is none, and the test of a
  missing module checks that no requester is left open and the program
  runs without the debugger.
- `loaddbug` (`main.c`) loads the module when `b2_ready` allowed it (not
  `blitz2-compiler`), `dseg` is 0 and the pass compiles with runtime
  error checking and no executable (`compile.c`, beside `uselib(debuglib)`
  and `uselib(dhandlerlib)`); a module loaded before (an earlier compile,
  or `menu_d`'s "Load Debug Module") stays. A failed load is tried again
  at the next such compile.
- Tests (port only; the original loads the module at its start):
  `blitz2/defaultdbug-unloaded` (CREATE EXECUTABLE first, the module
  renamed away, then COMPILE/RUN: no requester, the scripted module types
  nothing, v is 0), `-restored` (renamed away, a COMPILE/RUN without it
  and without a requester, renamed back, the next COMPILE/RUN has the
  debugger), `-kept` (a first COMPILE/RUN loads it, renamed away, the
  second has the debugger). The twins, checked once by hand (not
  committed): with the load at the start again `-unloaded` fails (v is
  5); with only one attempt `-restored` fails; with the module loaded
  again at every compile `-kept` fails. The debugger's token names are
  not checked by these tests (the scripted module shows none); the
  module is the same file, loaded by the same `LoadSeg`.
- `memory_a500` after 6.4 (KB, port / original): started 300.3 / 261.7,
  loaded 270.3 / 231.7, compiled 170.5 / 170.8 (lowest total 166.5 /
  170.8): +28.5 KB at every point, 0.3 KB short after CREATE EXECUTABLE,
  as measured by the analysis.

**Group 6a, task 6.5 (L4, design D12).**

- `src/offlist.c` (pure C, also built by the host test
  `tests/host/test_offlist.cpp`): blocks of 512 bytes (the link, the
  count, 126 entries of 4 bytes), the newest block at the head; a walk
  goes from the newest entry to the oldest, the order of the original's
  list, so the relocation block of the executable, `savefile`'s fixes,
  the resident file (`menu5`) and AB3 mode's sections come out as
  before. `firstoff` and `numoffs` became `reloffs` (`struct offlist`,
  its count). Out of memory at a new block is `nomemerr`
  (`offlist_nomem`), the list unchanged.
- The relocation capture (`reloccapture`, `relocsplice`) keeps its
  8-byte nodes per library (`struct capoff`, `asmlibs.c`): they live only
  while an expression is built and are put into `reloffs` in their order
  when the library's code is written. That put can now meet out of memory
  (a new block), where it never allocated before; the node not taken yet
  and those after it stay in the table, which `relocreset` frees.
- The fold mark of `eval.c` (`startmark`, `a->x`) is stored but read
  nowhere since c50091131 ("constants folded without running code"
  removed the rollback that walked from it); it is now the count
  (`reloffs.count`), the mark `offlist_cut` takes. `offlist_cut` has no
  caller in the compiler; the host test covers it (a mark at a block's
  last entry, at a block's first, in the middle; the walk after the cut
  and new entries after it). No other place of the compiler takes
  offsets away again: the Case of `p5caseconst` only compares the count.
- Tests: `blitz2_offlist` (host; also run once with ASan and UBSan by
  hand), `blitz2/offsets-fold` (long multiplication and division of
  folded constants among code, a Case with a folded constant, 300 string
  literals: more than two blocks; its prev comparison byte-identical).
  The twin, checked once by hand (not committed): a walk that goes
  through each block oldest first makes `blitz2_offsets_fold_prev` fail.
- `memory_a500` after 6.4 and 6.5 passes (KB, port / original; largest
  chip block in brackets): started 300.1 / 261.7, loaded 270.1 / 231.7
  (269.9 / 231.6), compiled 181.4 / 170.8 (122.4 / 109.0), lowest total
  of the compile 175.5 / 170.8: +10.6 KB after CREATE EXECUTABLE, +38.4
  KB with the source loaded. 6.5 alone gave +10.9 KB at "compiled" and
  cost 0.2 KB of code at the start.

**Group 6, measurements (tasks 6.2, 6.3; `reports/memory.md`,
`reports/timing.md`).**

- Memory (1 MB A500, main 2ce171259): the criterion is met at both points
  (+38.4 KB with the source loaded, +10.6 KB after CREATE EXECUTABLE).
  The prev build of df5692c97 has 36.5 KB free after the start; loading
  the source ends in the alert `#81000009` (exec `AN_FreeTwice`, dead
  end) instead of a message. Analysed afterwards (decisions repository
  `tasks/freetwice-1mb-analysis.md`, main 316020824): not a defect of the
  port or of BB2's code but of the ROM of Kickstart 1.3: `layers.library`
  34.1 frees a `Layer` (160 bytes) twice when the chip allocation of the
  backing store (7,668 bytes, one plane of 213 rows) fails in the
  `OpenWindow` of TED's SMART_REFRESH file requester window
  (`shared/filereq/filereq_core.c:776`; the crash is at the opening of the
  requester, not while the source loads). Main and the original BB2 2.10
  meet it the same way under about 1-30 KB free chip memory; Kickstart
  2.04 and 3.1 fail cleanly (the requester does not open). The user,
  2026-12-12: "Absturz: Nichts ändern, nur dokumentieren". No task, no
  code change. X of Q1 for the test source is
  75,334 bytes (73.6 KB).
- Speed (A500 at real speed, cycle-exact, no warp): the change makes the
  start slower on both media (+13.1 s from floppy, +11.4 s from the hard
  disk) although it reads fewer bytes, and CREATE EXECUTABLE of the test
  source from floppy more than twice as long (183.6 s against 87.4 s;
  +3.5 s from the hard disk); the design's estimate was 3-15 s per
  compile. Help from floppy takes 2.0 s. The analysis
  `acidlibs-speed-analysis` (2026-12-12) found the causes: of the start's
  +11.4 s, 9.8 s are `libhdr_compact` (D13), 1.1 s the loader's split and
  walk, 0.6 s the 246 reads instead of 2; of CREATE EXECUTABLE's +96 s
  from floppy, 525 two-byte reads in pass 1 (D14; 58-87 s) and 39
  library reads per pass at about 0.47 s each (36.5 s; not "about 2 s per
  library"); CREATE EXECUTABLE always compiles twice, so `timing.md`'s
  statement of no second pass was wrong. Taken: tasks 6.6 and 6.7 (group
  6b). `first-release`'s time limits from `timing.md` need new figures
  after 6.7 (see "Relation to first-release").
- The port's files with `defaultdbug` do not fit on an 880 KB OFS floppy
  (1,803 blocks needed, 1,756 free); without `defaultdbug` 20 blocks
  remain. `first-release`'s estimate of the disk's use is out of date.

**Group 6b (tasks 6.6, 6.7, 6.8; `src/libhdr.c`, `src/libent.c`,
`src/asmlibs.c`, `src/sizecheck.h`).**

- 6.6: `libhdr_compact` walks the header once into a work area that the
  caller gives (`LIBHDR_WORK(code start)` longs: three per entry with a
  token node, one per sub record, a bit per header byte; `loadlibfile`
  keeps one for the group, at most 7.6 KB while it loads, never in a
  static), makes every check in one pass over the relocations (binary
  searches in the entries and sub records, the bitmap for doubled
  relocations) and maps the values in a second pass. `test_libhdr`
  compares it with the old function (kept in `tests/host/libhdr_ref.c`)
  on every library of the built `acidlibs`, `deflibs`, `compilerlib.big`
  and the RWE variants, on 24 random changes of each and on 4,000 of the
  synthetic library (both refused and accepted cases): the same bytes and
  return value. One refusal is new: a mapped header long that overlaps
  another header relocation (the old function mapped such a pair in the
  order of the relocations, reading a long the other had already
  changed; in no file). The broken inputs of task 1.1 are refused as
  before.
- 6.7, the size measured first (on the built files, `blitz2_libent_files`
  prints it): `acidlibs` has 81 libraries whose code stays in the file;
  their sub records name 1,127 routines (955 routines, 172 error checks),
  1,032 of them plain, with 38 `$A000` and 57 `$A001` prefixes and 210
  bytes of inline code (Amiga mode): 1,497 words. As pairs of offset and
  word that is 6,150 bytes; delta-coded (a byte of distance per word, an
  escape with the offset for a distance over 510 bytes) 4,846 bytes in
  80 tables (one library has no routine). That is about the 5 KB of D14,
  so the table was built in that form. `deflibs` (74 plain routines, 296
  bytes) and the three `LIBF_CONSTOK` libraries keep their code in
  memory and get none.
- The table lies behind the header in the library's allocation (the
  record has no room for a pointer: it must fit the 32 bytes of a hunk
  header); `libtab` finds it at `maxinfo` for a library of `acidlibs`
  without `LIBF_CONSTOK` whose allocation is longer than record and
  header. It is built from the compacted header and the code in the load
  buffer, with the compaction's work area. A word the table does not hold
  (a way out of the code, more than 16 prefixes, an odd offset) is read
  from the file as before, so a gap costs time, not a wrong word.
- Debug count (not committed) in the timing session's CREATE EXECUTABLE
  of the memory test's source: pass 1 reads up to 4 bytes 525 times, all
  from the table, none from the file; pass 2 none.
- The libs buffer of a test: tedstub's step `libbuf=N` (bytes 34-37 of
  the `.xtra`); `tests/blitz2/libbuf-cut` compiles with 2048 bytes, its
  executable identical with the prev build's.
- Timing (`reports/timing.md`): the start from the hard disk 14.8 ->
  9.0 s (prev 3.4 s), from floppy 70.0 -> 61.7 s (prev 57.0 s); CREATE
  EXECUTABLE from floppy 183.6 -> 121.5 s (prev 87.7 s), from the hard
  disk 90.5 -> 88.9 s (prev 87.4 s); Help unchanged (1.86 s from floppy).
  The time limits for `first-release` are recomputed there.
- Memory (`memory_a500` passes; KB, port / original): started 293.4 /
  261.3, loaded 263.3 / 231.2, compiled 174.7 / 170.4 (+4.3 KB; the
  lowest total of the compile 169.2 / 170.3). Against 6.5's figures the
  port has 6.7-6.8 KB less at every point: the 4.8 KB of tables, the
  allocations' rounding and the code of the two modules.
- `blitz2_program_start_a1200` timed out at its cli-file step in both
  full runs (6.6 and 6.7) under load and passes alone (8.4-8.7 s, three
  times); left as an open point for the coordinator.
- 6.8, the size measured first (on the built files, `blitz2_libent_files`
  prints it): the 81 libraries of `acidlibs` whose code stays in the file
  have 287 `tokejsr` relocations (none in a header, 3 in an error check
  area) in 53 libraries; one entry per distinct (form, token, error
  check flag) gives 205 entries, 4 bytes each, and a count word per
  library: 982 bytes. The table lies behind the header, in front of the
  entry table (`libtoktab`, `libtab` behind it). The error check flag
  is part of the entry (a pair may occur in the code and in the error
  check area); the entries keep the order of their first relocation, so
  `maketjsr` makes the token nodes in the order it made them before.
- A header that `libhdr_compact` did not compact (`libkeephelp`, or a
  refusal) is read from memory by `relocw`; for such a library the table
  is made only when every header relocation's word in memory is the
  file's (not negative in the file, not a field of the structure or the
  max-info block the compiler writes: only `initsub`, `finitsub` and
  `errchkoff` there; the links `fixlibs` writes are addresses below
  $80000000, as in the original), else the table is `LIBTOK_NONE` and
  the library is read in pass 1 as before. In the built files every
  header is compacted, but the help-less ones keep their length (27
  libraries): the rule takes all of them.
- In the measuring pass (`measuring()`: the option and `smallpass` 0)
  `uselib3a` skips `libtmpread`, the copy, `addoff2` and the relocation
  loop for such a library and calls `maketjsr` per table entry with a
  scratch long. Nothing else of pass 1 read the copy: with `copyend` 0
  every later read goes to the entry table or the file, the path the cut
  libraries already took. Debug count (not committed) in the timing
  session: pass 1 0 reads of the library file and 0 copies of a library
  whose code is in the file (7 copies of resident ones), pass 2 39 reads
  of 80,870 bytes.
- The size check (`src/sizecheck.h`): the CMake option
  `BLITZ2_SIZECHECK` (default OFF) builds a second core,
  `blitz2_core_sizecheck`, with the define, which only `tedstub-c` links
  (`blitz2_program`'s new argument `CORE`); `ted` and `blitz2-compiler`
  link `blitz2_core` (checked: `ted`, `blitz2-compiler`, `blitz2` and the
  library files of a clean build with the option off are byte-identical
  with those of the build with it on). The core of all programs is one
  static library, so the define could not be limited to tedstub-c
  without the second one. `alloxadj` records the four sizes, `compile`
  compares them after the next pass; tedstub-c logs a mismatch as `RESULT
  ID failed sizecheck: ...` and deletes the executable, so that the
  model tests (whose default assertions do not look at the compile's
  result) fail on the missing run and the corpus and prev comparisons on
  the result. The exception is counted per pass (`selq48case` under
  `nomemleft`) and accepted silently. `ctest --preset all -LE
  'site|bug-orig|originals|perf'` with the option on: no mismatch, so
  none besides the exception (how many compiles took the exception is
  not counted). The broken-input twin `blitz2_sizecheck_skew` (job list
  key `sizeskew=2`) fails as it must. `reloffs.count` is not kept in
  pass 1 (the strict variant was not taken); the run shows no size it
  would have changed.
- `libfile-readfail` (`readfail=acidlibs/1+1`) still gives its error at
  its line: the first read of the file is now pass 2's.
- Timing (`reports/timing.md`): CREATE EXECUTABLE from floppy 121.5 ->
  105.9 s (prev 87.5 s), from the hard disk 88.9 -> 87.9 s (prev 87.5
  s); the start from the hard disk 9.0 -> 9.5 s, from floppy 61.7 ->
  64.3 s (a larger `ted` and another layout of the new ADF). A first
  version of the table builder, which looked for doubles over all
  earlier relocations, cost 1.2 s at the start; it compares with the
  first 64 entries now. The time limits for `first-release` are
  recomputed there.
- Memory (`memory_a500` passes; KB, port / original): started 291.6 /
  261.3, loaded 261.6 / 231.3, compiled 172.9 / 170.4 (+2.5 KB, expected
  about +2.6 KB; the lowest total of the compile 166.9 / 168.6). Against
  6.7's figures the port has 1.7-1.8 KB less at every point: the 982
  bytes of tables, the allocations' rounding and the code (`ted` 816
  bytes larger). Pass 1's saving (no temporary buffer, no kept
  relocations) does not show at these points.

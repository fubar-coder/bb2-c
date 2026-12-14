# Tests

Reference of the suites (an introduction for people: [docs/testing.md](../docs/testing.md)). The test presets say **where** the tests run;
labels select within them.

| Preset | Runs | Needs |
|---|---|---|
| `native` | the host tests of the native profile (for IDEs: `build/native`) | native compiler |
| `host` | tools with broken inputs, host tests, declaration comparisons (against committed data), token lists (seconds); not the tests of the website (label `site`) | native compiler |
| `site` | the tests of the website (label `site`): its build, the checks with broken inputs, links, the fix overview; run it for a change to `site/` or to what the site reads (`cmake/site-*.cmake`, `tests/site-examples/`, `tools/siteexamples/`) | native compiler, Node.js |
| `emulator` | the C libraries against the committed expected data of the library tests (`libs_emulator`), corpus against the committed expect files, TED A/B (`ted_ab`: TED-C under blitz2-c), the port regression tests, the Blitz examples of the website (`site_examples_run`, `site_examples_compile`, ...; "Site examples"), the example programs of the release (`examples_a1200`, `examples_a500`; "Examples"), the fixed bug-orig tests (`; @fixed-orig #N`), the compilation of the CD's sources (`corpus_cd`, `corpus_cd_ab3`) | Amiberry (`AMIGA-EMULATION-SETUP.md`); the CD only for `corpus_cd` and `corpus_cd_ab3` |
| `all` | `host` and `emulator`, the acceptance run, without the tests of the website (run `site` for a change to it): it starts no session of an original; without the CD it skips only `corpus_cd` (and `corpus_cd_ab3`, configured only with `-DBLITZ2_AB3=ON`) | Amiberry, native compiler; the CD for the skipped ones |
| `oracle` | only with `-DBLITZ2_AB3=ON` (AB3 mode is suspended; without it the preset selects no test): AmiBlitz3 v3.14.0's own compiler against our expectations of `tests/ab3` (label `oracle`, not in `emulator`/`all`): the cells `compiler = "amiblitz3"` of the tests of `tests/ab3/model/` (`ab3_ID__CASE_oracle`), and `ab3_cli_ref_1` … `ab3_cli_ref_N` with their broken-input tests for the command line cases | Amiberry; the fetched AmiBlitz3 files |
| `bug-orig` | original bugs not fixed yet (label `bug-orig`) and known port defects (label `bug-port`): they fail on purpose; a fixed test leaves this preset. A test of the BASIC test model is judged against its declared deviations, a test of the old form against the recorded observation of the original (`ID.orig`); no session of the original | Amiberry; the CD for the TED tests, for `port` and for the few tests that mount `BB2:` |
| `originals` | everything that compares with the original (label `originals`, in no other preset): the compare tests of the recorded originals (`bug_orig_record_ID`: the original's observation of every bug-orig test, open or fixed, against its `tests/bug-orig/*/ID.orig`; they write nothing, the target `bug-orig-record` records), the corpus runs of the original compiler with the original and with the C libraries (configurations `ref` and `orig-clib`) and of the port with the CD's libraries (`corpus_originals`, `corpus_runerr_originals`, ...; "Corpus"), `libs_emulator_originals` (the library tests' scenarios with the original libraries against the same expected data), the recording and update targets are not tests (`libs-capture`, `libs-update`: "Libraries"), `ted_ab_originals` ("TED A/B"), the RWE reference build (`rwe_refbuild`, `rwe_refbuild_NAME`, `rwe_refbuild_selftest`), `asmcmp_*`, `rwe_residents_cd`, `rwe_lesfont_cd`, `tokens_cd`, and the committed data against a fresh run of the original: `declarations_GROUP_data`, `blitz2_cd_reference` (the CD result table), `ted_oracle_reference` (the oracle data of the TED tests), `ted_checkdata_reference`, the memory measurement on the 1 MB A500 (`memory_a500_run`, `memory_a500`, `memory_a500_broken`: "The memory test") | Amiberry; the CD (and the reference build for the RWE tests) |
| `coverage` | `all` and the original bugs with the coverage compilers (`coverage/` per test), without the site tests | as `all` |

Setting up the emulator (ROMs, hardfiles, slot limit):
`AMIGA-EMULATION-SETUP.md`. The tool the emulator tests use, its sessions,
slots and snapshot mode: `tools/lib/amiga_emulation/README.md`.

Contents: [The test model](#the-test-model) ·
[Blitz test sources](#blitz-test-sources-and-the-result-file) ·
[Original material and presets](#original-material-and-presets) ·
[host](#host-tests) · [emulator](#emulator-tests) · [prev build](#the-prev-build) ·
[bug-orig](#bug-orig-tests) ·
[bug-port](#bug-port-tests) · [memory](#the-memory-test) ·
[oracle data](#oracle-data-of-the-ted-tests) ·
[Test statistics](#test-statistics) · [Coverage](#coverage)

## The test model

The suites that compare program behaviour with an expectation follow one
model (spec `testing/test-model`; implemented for the library tests
("Libraries"), the bug-orig tests (the BASIC test model: the checks of
`ID.test.bas` the expected side, the declared deviations of its
configuration the `[orig]` side; the tests left in the old form for now:
`ID.orig` the `[orig]` side, `ID.expect` the expected one, [Recorded
originals](#recorded-originals), [the list](../docs/testing-old-form.md)),
the corpus (`NAME.orig.out` / `NAME.fixed-N.out`, [Corpus](#corpus)) and
the site examples (`expect/GROUP/NAME.out`, [Site examples](#site-examples))).
The table form of the model: one row per case, a note row with `#NNN` per
deviation (the CD's compile table `tests/data/blitz2-cd.tsv`, the TED
oracle; later `ab3_examples`). The run-output cases of `tests/ab3` are
tests of the BASIC test model in `tests/ab3/model/` ([Tests of AB3
mode](#tests-of-ab3-mode)). Not yet moved, each for a technical reason:
the command line cases of `tests/ab3` (`ab3_cli`: AmiBlitz3's own test
programs, fetched and not rewritten; the compiler's input files, an
include or resident found by its name next to the main source; the
source forms a driver cannot have; compile errors judged on the
compiler's console output and the warning cases that need other
arguments (`-w`, `-werr`) or `SAME`; other arguments, `Blitz3:` trees,
fixed dates, `SAME`, `HUNKS`; the warnings of a compile without other
arguments and its return code are tests of the model: the queries
`compile.warnings` and `compile.rc`); TED A/B (the editor driven by scripts, the runs
compared with each other at test time).
Outside the model: host tests, perf budgets, the comparisons of build
results and data, the tools' self tests and the `lsclear` checker of
[bug-port](#bug-port-tests). A test is a list of **cases**; a case is a key, an input
and an expected output, and its verdict is the difference of the actual
output against the expected one, reported by key. The expected output
(the **expected data**) is committed with the test; a test only compares
and never writes it. A case on which the original and the port agree is
one case with an unqualified key, run against both. A **fixed original
bug** is two cases: `KEY [orig]` holds the original's behaviour and runs
only against the original (label `originals`), `KEY [fixed #N]` the
port's behaviour after the fix and runs only against the port (`all`);
`#N` is the issue. Writing expected data is a separate, deliberate
operation with a hyphenated build target, reviewed with `git diff`: to
**record** is to write it from the original (`libs-capture`,
`bug-orig-record`; they accept a result only if two runs with another
memory layout agree), to **update**
is to write it from the port (`libs-update`, like `corpus-expect-update`).
What a record writes is the **recorded original**; the expectation is
never called "the reference": `ref` means the original program (the
corpus configuration `ref`, `ted_ref`, `blitz2_ref`).

## Blitz test sources and the result file

A Blitz test source judges itself: its cases check values with macros,
and the test library writes one entry per check to a result file that the
runner reads. This section is the contract between the source, the
runner's preprocessor and driver, the test library and the result file
(spec `testing/basic-test-interface`). `shared/basictest/` holds the codec
of the result file (`basictest.h`: writer and reader, compiled by the test
library and by the host tools as `lib_basictest`) and the macro text of the
drivers (`macros.bas`); the test library and the runner are written
against them (changes `basic-testlib`, `basic-test-runner`).

### The source form

A source marks its blocks with macros, each on a line of its own (only a
comment may follow it on the line):

| Block | Macros | |
|---|---|---|
| batch init | `!TestBatchInit` … `!EndTestBatchInit` | at most one, before the first case |
| case | `!TestCase{NAME}` … `!EndTestCase` | one or more; `NAME` starts with a letter, holds no `__` and is no token |
| batch cleanup | `!TestBatchCleanup` … `!EndTestBatchCleanup` | at most one, after the last case |

It checks with these macros; each takes a name as an extra last argument,
a string literal, under which the check is reported:

| Macro | Ok if |
|---|---|
| `!Check{COND}` | `COND` is not 0 |
| `!CheckEq{ACTUAL,EXPECTED}` | the two long values are equal |
| `!CheckQEq{ACTUAL,EXPECTED}` | the two quick values are equal |
| `!CheckFltNear{ACTUAL,EXPECTED,DELTA}` | the two float values differ by at most `DELTA` |
| `!CheckStrEq{ACTUAL$,EXPECTED$}` | the two strings are equal |
| `!Require{COND}` | a precondition: `COND` is not 0; else the block ends at once |
| `!ExpectError{"MESSAGE"}` | announces the runtime error the program expects next |

A case starts a program with `!RunProgram{COMMAND$}` (also with a name as
an extra last argument), which stands in an expression:
`*r.TLRun=!RunProgram{"@TESTDIR@/child <NIL:","child"}` runs the command
line and gives the address of its result, the NewType `TLRun` of the macro
text, whose fields the case checks through the pointer, `*r\FIELD`
([A started program](#a-started-program)).

`COND` of `!Check` and `!Require` is evaluated in a Long context. With
the original compilers a Quick variable or function value fetched while
the type so far is Long (the Long parameter, or a Long left operand) is
cut to a Long at once (#1177; Floats and literals with a fraction are not
cut): with `q.q=1.5` `!Check{q>1}` fails there (1>1), as `If l<q` with
`l.l=1` is false; the port compares a single operand with its own value
since the fix of #1177, but a compound left operand still in the type of
the context (#1183, [Writing a test source](#writing-a-test-source)).
Check a quick value with `!CheckQEq` and a float value with
`!CheckFltNear`; their routines take quick and float parameters, so
their values are evaluated in that type.

```
!TestBatchInit
  w.l=16
  !Require{w=16,"set up"}
!EndTestBatchInit

!TestCase{shape_size}
  !CheckEq{w,16,"width"}
  !Check{w>0}
  q.q=w/32
  !CheckQEq{q,0.5}
  !CheckFltNear{w*1.5,24,0.01}
!EndTestCase

!TestCase{tab_string}               ; a comment is allowed here
  a$="a"+Chr$(9)+"b"
  !CheckStrEq{a$,"ab","tab"}
  Dim a(5)
  !ExpectError{"Array Subscript out of Range"}
  a(9)=1
!EndTestCase
```

### The preprocessed form

The runner's preprocessor gives every check, precondition and announcement
a number `K`, counted from 0 over the whole source in source order, writes
it as the first argument and removes the name and the message. It keeps
the table of `K`, the namespace (case, procedure, `init`, `cleanup`), the name,
the line and the checked expression for the report; nothing of that text
reaches the program:

| Source | Preprocessed |
|---|---|
| `!Check{COND}` | `!Check{K,COND}` |
| `!CheckEq{ACTUAL,EXPECTED}` | `!CheckEq{K,ACTUAL,EXPECTED}` |
| `!CheckQEq{ACTUAL,EXPECTED}` | `!CheckQEq{K,ACTUAL,EXPECTED}` |
| `!CheckFltNear{ACTUAL,EXPECTED,DELTA}` | `!CheckFltNear{K,ACTUAL,EXPECTED,DELTA}` |
| `!CheckStrEq{ACTUAL$,EXPECTED$}` | `!CheckStrEq{K,ACTUAL$,EXPECTED$}` |
| `!Require{COND}` | `!Require{K,COND}` |
| `!ExpectError{"MESSAGE"}` | `!ExpectError{K}` |
| `!RunProgram{COMMAND$}` | `!RunProgram{K,COMMAND$}` (also inside an expression) |

The example above becomes:

```
!TestBatchInit
  w.l=16
  !Require{0,w=16}
!EndTestBatchInit

!TestCase{shape_size}
  !CheckEq{1,w,16}
  !Check{2,w>0}
  q.q=w/32
  !CheckQEq{3,q,0.5}
  !CheckFltNear{4,w*1.5,24,0.01}
!EndTestCase

!TestCase{tab_string}               ; a comment is allowed here
  a$="a"+Chr$(9)+"b"
  !CheckStrEq{5,a$,"ab"}
  Dim a(5)
  !ExpectError{6}
  a(9)=1
!EndTestCase
```

### The driver and the library

The driver the runner writes holds the macro text
(`shared/basictest/macros.bas`), calls `TLBegin` with the name of the
result file, jumps over the preprocessed text of the source, and then calls
with `Gosub` the batch init (only if the source has one and a case is
selected), each selected case in source order and the batch cleanup (only if
the source has one), and ends. In the macro text a case is a subroutine
`tc_NAME`: its opening macro refers with `Dc.l` to the label `tc_end_N`
its closing macro defines, so a case without its closing macro does not
compile, and it returns at once when `TLCase` gives 0. The batch init and
end have the fixed labels `tc__init`, `tc__init_end`, `tc__final` and
`tc__final_end`; labels with `__` belong to the driver.

| Routine | Called by | |
|---|---|---|
| `TLBegin path$` | the driver | opens the result file |
| `TLInit`, `TLFinal`, `TLCase(name$)` | the block macros | 1, or 0 on the second return after a failed precondition |
| `TLBlockEnd` | the closing block macros | |
| `TLCheck K,expected,actual` | `!Check`, `!CheckEq` | `!Check{K,COND}` is `TLCheck K,-1,(COND)<>0` |
| `TLCheckQ K,expected.q,actual.q` | `!CheckQEq` | |
| `TLCheckFlt K,expected.f,actual.f,delta.f` | `!CheckFltNear` | compared with mathffp.library, which `TLBegin` opens |
| `TLCheckStr K,expected$,actual$` | `!CheckStrEq` | |
| `TLRequire K,cond` | `!Require` | |
| `TLExpectError K` | `!ExpectError` | |
| `r=TLRunProgram(K,command$)` | `!RunProgram` | starts the command line, gives the address of its result (below) |
| (finit) | the end of the program | writes `incomplete` if a block is open, then `end` |

The library is `libs/userlibs/testlib` (user library 81, built as
`variants/bb2-2.10/userlibs/testlib/testlib.obj`; its logic `tlcore.c`
has the host test `testlib_core`). Between `TLBegin` and the end of the
run it allocates and frees nothing but in `TLRunProgram` (what the system
and the started program take is theirs; the library opens and closes the
program's output file and `NIL:` around the start), and every routine keeps `d2`-`d7`
and `a2`-`a6` besides the registers of the register rule (the free
memory is the same before and after each routine with the result file
on `CORPUS:out/`; a handler that keeps the file in the Amiga's memory
may take some as it grows). What it writes besides the entries the
routines name:

* A failed precondition writes `require K broken` and `blockend`: the
  library closes the block and its call returns a second time.
* A failed precondition in the batch init breaks every case: each case
  the driver calls gets `block case NAME`, the precondition's `require`
  entry again and `blockend`, and does not run; the batch cleanup does not
  run and writes nothing.
* A failed check in the batch init fails every case: each case gets the
  first failed check of the init again, after its `block` entry, and
  runs.
* In Blitz mode, under `Forbid` or `Disable` (exec's `TDNestCnt` or
  `IDNestCnt` 0 or more) the entries are kept, up to 1024 bytes, and
  written before the next entry made in Amiga mode or by the finit;
  entries that do not fit are lost and followed by `broken entries lost
  while kept`. In Amiga mode each entry is one dos `Write` at once.
* A `checkstr` entry longer than 512 bytes has its two values cut until
  it fits and the last field `cut`; its verdict, and the length and CRC32
  each value carries, are those of the whole strings.
* A call out of order writes `broken` with the reason before its own
  entry: `block inside a block`, `check outside a block`, `block end
  without a block`, `batch init after a block`, `case after the batch
  cleanup`, `second batch cleanup`, `begin inside the run`; a case without a
  name or with one too long for a line is written as `?`, followed by
  `case without a name` or `case name too long`. A state whose guard words a wild write changed writes `broken
  state damaged` once; after that only the finit writes, its `end`.

### A started program

`TLRunProgram(K,command$)` (the macro `!RunProgram{K,COMMAND$}`) writes
`run K`, runs the command line as a shell takes it (arguments and
redirections; the input is `NIL:` unless the line redirects it) with its
output to `CORPUS:out/run-K.out`, waits for its end (there is no time
limit: the session's hang check ends a program that hangs), writes
`runend K` with the return code, and gives the address of its result. From
Kickstart 2.0 it runs the line with dos `SystemTagList`, which gives the
return code; on Kickstart 1.x with `Execute`, which gives none: the entry
is `runend K -` then. Outside a block and in Blitz mode (also under
`Forbid` or `Disable`) it starts nothing and writes `broken` with the
reason `run outside a block` or `run in Blitz mode`. The macro text
declares the result:

```
NEWTYPE .TLRun
  rc.l          ; the return code, 0 if unknown
  rcknown.w     ; -1: the system gave it; 0: it gave none (Kickstart 1.x)
  cut.w         ; -1: printed holds only the first 1024 bytes
  size.l        ; the bytes the program wrote
  printed.s     ; the first 1024 bytes of its output, as they are
End NEWTYPE
```

The result is one static block of the library, and the string of
`printed` (a Blitz string: its length as a long before the characters, a
0 behind them) is in the library's static memory. Read it through the
pointer (`*r\rc`, `x$=*r\printed`, `!CheckStrEq{*r\printed,...}`; `r\rc`
without the `*` is another variable and does not compile) and never assign
to a field: the program would free the library's memory. A later
`!RunProgram` overwrites the block, so the address of an earlier run then
shows the later one: a case that needs both copies the first
(`a$=*r\printed`, `c=*r\rc`). An output longer than 1024 bytes is cut
(`cut` -1, `size` the whole length; the query `run.NS.NAME.output` sees
the whole file). The shell's own line for a return code at or above the
fail limit (`CMD failed returncode 20`) is part of the output. A case that
starts a program runs on its own in the run of all cases, so the
requesters, the crash or the hang of the program are that case's
observations.

A case that starts `@TESTDIR@/child` (`K` 0), which returns 20, and checks
`*r\rc` (`K` 1) gives:

```basictest-result
begin	1
block	case	ctrlc
run	0
runend	0	$00000014
check	1	ok	$00000014	$00000014
blockend
end
```

### The result file

One entry per line, fields separated by TAB, each line ended by LF. `K`
and a length are decimal (no sign, no leading zero, up to 4294967295); a
long value and a CRC32 are `$` and 8 upper-case hex digits; a string value
holds the bytes `$20` to `$7E` other than `\` as they are and every other
byte as `\xHH` (upper-case hex digits), so the string "a" TAB "b" reads
`a\x09b`. An entry belongs to the block of the last `block` entry before
it.

Each string value of `checkstr` is followed by the length of the whole
string and its CRC32, whether the value was cut or not: the standard
CRC-32 of IEEE 802.3, as in zlib and PNG (the polynomial `$04C11DB7`
reflected, `$EDB88320`; input and output reflected; the register
`$FFFFFFFF` at the start, the result XORed with `$FFFFFFFF`): `$CBF43926`
for `123456789`, `$00000000` for the empty string (`basictest_crc32` in
`shared/basictest/basictest_crc.c`). A value shorter than its length is
cut: it is the start of the string. The runner decides `==` and `!=` on a
string value by length and CRC32, so they hold for cut values as well;
`contains` and `matches` take only values that are not cut.

| Entry | Fields after the name | |
|---|---|---|
| `begin` | the format version, `1` | the first entry |
| `block` | `init`, `final`, or `case` and the name (a string value) | a block starts |
| `check` | `K`, `ok` or `fail`, expected, actual (long values) | |
| `checkq` | `K`, `ok` or `fail`, expected, actual (the 32 bits of the quicks, as long values) | |
| `checkflt` | `K`, `ok` or `fail`, expected, actual, delta (the FFP bits of the floats) | |
| `checkstr` | `K`, `ok` or `fail`, expected, its length, its CRC32, actual, its length, its CRC32, `-` or `cut` | `cut`: a value was shortened so that the line fits 512 bytes |
| `require` | `K`, `broken` | only a failed precondition |
| `expect-error` | `K` | |
| `blockend` | | the block ended |
| `broken` | a reason (string value) | |
| `run` | `K` | a program is started (`!RunProgram`) |
| `runend` | `K`, the return code (a long value) or `-` | it returned; `-` where the system gives no return code (Kickstart 1.x) |
| `incomplete` | | the program ended inside a block |
| `end` | | the last entry |

The reader (`basictest_read`) refuses an unknown entry, a wrong number of
fields, a malformed value (also one not in the form the writer gives it,
such as lower-case hex or `\x41`; a string value longer than its length,
a complete one whose CRC32 is not that of its bytes, `-` with a cut value
and `cut` without one) and an unknown format version, naming the line.
The example with both cases selected, when `a$` is not `"ab"` and
`a(9)=1` ends the program with the announced runtime error, gives (TAB
between the fields; the host test `basictest_readme` reads every line of
the blocks marked `basictest-result` back with the codec):

```basictest-result
begin	1
block	init
blockend
block	case	shape_size
check	1	ok	$00000010	$00000010
check	2	ok	$FFFFFFFF	$FFFFFFFF
checkq	3	ok	$00008000	$00008000
checkflt	4	ok	$C0000045	$C0000045	$A3D70A3A
blockend
block	case	tab_string
checkstr	5	fail	ab	2	$9E83486D	a\x09b	3	$C42AC338	-
expect-error	6
incomplete
end
```

### The run configuration

How a test of the model runs and what the run must show besides its
checks is its run configuration (change `basic-test-runner`; the logic in
`tools/lib/testconf`, the format in `tools/lib/testtoml`). It is the merge
of the test's own `ID.test.toml` (optional, next to `ID.test.bas`) and the
`tests.toml` files of its directory and the directories above it, up to
and including the first one with `root = true`; without such a file the
test is refused. The nearest file wins per key, the tables (`matrix`,
`asserts`, `asserts."SELECTOR"`) merge per key, and a list value
replaces, never extends. A relative path in a path setting (`files`,
`mount`, `floppy`: the field after the first `|`; `wrap`, `runwrap`,
`defaultdbug`: the field before it) is relative to the directory of the
file that sets it; an absolute path or one with a `:` (an Amiga path)
stays as it is. A placeholder `@NAME@` (`NAME` is `[A-Z][A-Z0-9_]*`) in a
string or list element of a setting or an axis is replaced from the
build's environment file; an unknown one is an error naming file, line
and placeholder. `@DRIVER@` is the runner's: in an element of `jobline` it
stands for the driver's tokenised source on the cell's volume (a job that
compiles the test's own source again:
`jobline = ["job=j001|@DRIVER@|CORPUS:out/again"]`), elsewhere it is an
error naming file, line and placeholder. So is `@DATA:FILE@`: in an
element of `jobline` it stands for the tokenised source of the data
source `FILE` of the test (`basic-compile`, [Test-local
data](#the-run-configuration)) as it is staged on the cell's volume,
whatever its position among the data sources (a run of the data source
from the editor: `jobline = ["run=r001|@DATA:victim.bas@|RAM:con|100"]`);
elsewhere, or for a `FILE` that is no data source of `basic-compile`, it
is an error naming file, line and placeholder.

The jobs of `jobline` (`job=`, `run=`, `menu=`, `resident=`, `cli=`) are named by
their ID, the first field behind `=`: it matches `[a-z][a-z0-9_]*`, has
at most 15 characters, is unique among the elements of `jobline`, and is
none of the runner's names (`j000` the driver's job, `b` and three
digits a data source's job, `r001` the run from the editor in a cell
with `editor-run = "on"`) nor `log`, `inject`, `warnings` or `rc` (they
would be the queries `compile.log`, `compile.inject`, `compile.warnings`
and `compile.rc`); otherwise the
configuration is refused naming file, line and ID. The names are those
of the queries `compile.log.NAME` and `compile.NAME`
([Assertions](#assertions)).

The files are a strict subset of TOML (valid TOML, line by line): one
`KEY = VALUE` per line (a bare key `[A-Za-z0-9_-]+` or a quoted one, no
dotted keys), values a string (`"..."` with the escapes `\"`, `\\`, `\t`,
`\n`, `\r`, or `'...'` without escapes), a decimal integer, `true` or
`false`, or a list of strings on one line; table headers `[NAME]` and
`[NAME."SELECTOR"]`; comments from `#`. Everything else of TOML
(multi-line strings, floats, dates, inline tables, arrays of tables, other
escapes) is refused with file and line.

| Key | Value | |
|---|---|---|
| `compiler` | `port`, `orig195`, `orig210`, `ab3`, `amiblitz3` | blitz2-c (default), blitz2 1.95 (the build of `blitz2.s`), the CD's blitz2 2.10, blitz2-ab3 from the command line, AmiBlitz3 v3.14.0's compiler from the command line (the side `oracle`; both only with `-DBLITZ2_AB3=ON`, [Tests of AB3 mode](#tests-of-ab3-mode)) |
| `source-mode` | `ab3`, `bb2` | the mode of the source of a cell of `ab3` or `amiblitz3`: `ab3` (what such a cell reads without the key) the driver `ID.ab3`, `@@` joining lines; `bb2` the driver `ID.bb`, blitz2-ab3's BB2 mode; refused with another compiler, `bb2` with `amiblitz3`, and a side whose cells read the source in both modes |
| `libs` | `cd`, `clib` | the CD's libraries, the C libraries (default) |
| `machine` | string | the emulated machine (default `a1200`) |
| `runtime-errors` | `off`, `on` | runtime error checking (default `off`) |
| `overflow-check` | `off`, `on` | the compiler option "overflow checking" (default `off`): blitz2 checks a conversion that may overflow (to a narrower type, and `Int` of a 48.16 value) only when it and runtime error checking are on; `on` is set in the compiler's start options (tedstub `overflow=on`) and refused in a cell of `ab3` or `amiblitz3` (the command line has no switch for it) |
| `rwe` | list | the RWE user libraries the program needs |
| `timeout`, `hang-after` | integer | time limit of a session, silence that ends it as a hang (seconds) |
| `crash-grace` | integer | the seconds the machine runs on after the first crash before the crash check ends the session (at least 1, default 2: the requester's line is still seen) |
| `crash-check` | `off` | the sessions run without the crash check and end as without it (`timeout`, `halt`): for a job that goes on after a crash (the program suspended, a child crashed); default the check |
| `end-on-alert` | `any` | a recoverable alert ends the session as a crash too, for a job that waits at its requester (Kickstart 1.3 and 2.04 wait for a click; default: only an untrapped exception and a dead-end alert); `crash-grace`, `crash-check` and `end-on-alert` are part of the session key, and a test that sets one is not bundled |
| `stack` | integer | the stack of the compiler and the program (default: 4000 for the compiler, 40000 for the program) |
| `serial`, `rtg`, `pad` | `off`, `on` | the serial peer, the RTG emulator, inject's `pad` (default `off`) |
| `isolate` | `off`, `on` or a list of selectors | `on`: every cell an emulator session of its own; a list of cell selectors (the grammar of `exclude`): the cells they match (default `off`); no axis |
| `wrap`, `runwrap` | `PATH[\|ARGS]` | the compiler, the program started through PATH |
| `runargs`, `launcherargs` | string | arguments of the program, options of the launcher |
| `editor-run` | `off`, `on` | `on`: the program runs from the editor (COMPILE/RUN) instead of from the shell (default `off`; below) |
| `defaultdbug` | `PATH` | `blitz2:defaultdbug`, the debugger module of a run from the editor (`@CD_BLITZ2@/DEFAULTDBUG`: the CD's; `@SCRIPTDBUG@`: the scripted module, below); only with `editor-run = "on"` |
| `files` | list of `DEST\|SRC[\|SELECTOR]` | files staged as `CORPUS:DEST`; with a cell selector as the third field only in the cells it matches |
| `dirs`, `remove` | list | empty directories, files removed after staging |
| `mount`, `floppy` | list of `NAME\|DIR`, `N\|SRC` | read-only volumes, disk images |
| `uae`, `jobline` | list | changes of the emulator configuration, lines of tedstub's job list |
| `labels`, `fixtures` | list | further ctest labels, the ctest fixtures required |
| `cost` | integer | the ctest `COST`; wins over a [measured COST](#the-measured-cost) |
| `exclude` | list of selectors | the combinations of axis values that are no cell |
| `root` | boolean | only in a `tests.toml`: the search stops here |
| `fixed-orig`, `fixed`, `extension` | integer | only in an `ID.test.toml`: the issue of the fix of an original bug, of another bug, of an extension of the port ([Fixed tests](#fixed-tests)); at most one |
| `flaky` | non-empty string | only in an `ID.test.toml`: what is known of a test that fails in full runs but passes alone; its ctest tests (both sides) get the label `flaky`, the verdict stays as it is ([Writing a test source](#writing-a-test-source)) |

The keys from `compiler` to `jobline` are the **run settings**; `labels`,
`cost`, `fixtures` and `flaky` describe the registered ctest test, which is one per
case and side, not per cell. A key the runner does not know is an error
naming file, line and key, and so is a key of a single test (`fixed-orig`,
`fixed`, `extension`, `flaky`, the tables `deviations`, `ends` and `data`) in a `tests.toml` or `root` in an
`ID.test.toml`. An empty `flaky` is an error naming file and line. `fixed-orig` and `extension` need a declared deviation,
`fixed` must have none.

**A run from the editor.** With `editor-run = "on"` the driver is
compiled as in any cell (job `j000`, the query `compile`) and then run
once with the editor's COMPILE/RUN (tedstub's `run=`: the program in
a process of its own created by blitz2, with runtime error checking also with the debugger
and dhandlerlib) instead of from the shell; its result file is judged as
that of a shell run. The printed output (`output`) is what the program
wrote to the editor's console; the exit code and the requesters are not
captured, so the defaults `rc == 0` and `requester count == 0` do not
apply in such a cell. Refused, naming file, line and the keys: an
assertion, deviation or alternative end on `rc` or `requester` whose
selector matches such a cell, `runwrap`, `runargs`, `launcherargs` or
`pad = "on"` (the shell start) in it, an `!ExpectError` in a test with
such a cell (judged by its requester; the line of the announcement), and
`defaultdbug` without `editor-run = "on"` (the module is used only by a
run from the editor, never part of an executable). Without `defaultdbug`
the cells with original material get the CD's module and the others none;
a module that is missing (no CD) skips the side (exit status 77). A cell
with the C libraries and the CD's module stays on the side port. The
comparison with the prev build compiles the driver as that of any other
test and runs nothing.

**Command lines between the jobs.** A `jobline` element `cli=ID|COMMAND`
is a step of tedstub (`tests/corpus/amiga/tedstub.c`): between the jobs
before and after it, with the compiler and its editor running, it runs
`COMMAND` as a shell runs it (dos `SystemTagList` from Kickstart 2.0, else
`Execute`; input and output `NIL:`, a redirection in the line is its own)
and logs `CLI ID RC` (`-` where Kickstart 1.x gives no return code). It is
what a user does in a shell while the editor runs: the tests of the
library file (`libfile-*`, below in "Extensions of blitz2") rename,
replace, cut and redate `blitz2:acidlibs` between the start and a compile
(`jobline = ["cli=away|Rename blitz2:acidlibs blitz2:acidlibs.away",
"job=gone|@DRIVER@|CORPUS:out/gone", ...]`). The step has no compile
result: its block is the query `compile.log.ID` (`contains "CLI\tID\t0\n"`
checks that the command ran and returned 0). The commands change the
cell's own `blitz2:` (a copy on the cell's volume); a case whose
assertions ask for a job's result or block runs on its own (no bundle),
and a cell with a `cli=` step does not compile on the host (volamos). A
program the step runs can be a data source of the test (`basic-compile`,
`CORPUS:ID.test/NAME`; `libfile-truncated` cuts the file with one).

**Help texts between the jobs.** A `jobline` element `help=ID|NAME` is a
step of tedstub as `cli=` is: the help text of the token `NAME` as TED's
Help key gets it, from the compiler's token list or, when that has the
empty text, from the compiler's `b2_helptext` (blitz2-c keeps the headers
of `acidlibs` and `deflibs` without their help texts, change
acidlibs-on-demand), logged as `HELP ID list TEXT`, `HELP ID file TEXT`,
`HELP ID none` (no text: TED shows the name alone) or `HELP ID notoken`.
Its block is `compile.log.ID`; a cell with it does not compile on the
host. The original compilers (tedstub) keep the help texts in their list:
always `list`. `helptexts=keep` (a jobline element without ID, wherever
it stands: tedstub reads it before the compiler loads its libraries) is
the test option of tedstub-c that keeps the help texts in the headers
(`b2_keephelp`), so that a compile with the headers as in the file stays
tested (`blitz2/helptext-kept`).

**Direct-mode lines** (the debugger's EXECUTE) are typed by the scripted
debugger module `tests/corpus/amiga/scriptdbug.c`: `defaultdbug =
"@SCRIPTDBUG@"` with runtime error checking on (`runtime-errors =
"on"`: without it the program runs without the debugger). It stops the
program at its first statement, before the cases run, and has the lines
of `CORPUS:dbgscript` compiled and run there one by one in direct mode;
then the program goes on and is not stopped again (a runtime error ends
it after a few stops, an exception at once). The script is tokenised
like a source, since tedstub hands a direct-mode line on as it is (TED
tokenises it): a text `ID.dbgscript.src` beside the test in
`tests/bug-orig/AREA` becomes `@TESTDATA@/ID.dbgscript` (a further
source, [Adding a test](#adding-a-test); in `tests/blitz2` the list of
texts its `CMakeLists.txt` tokenises), staged with `files =
["dbgscript|@TESTDATA@/ID.dbgscript"]`; each text line is a direct-mode
line, an empty one too (at most 64 lines). A line may use only the
libraries the program uses ("Library not Available in Direct Mode"), and
what it prints goes to the debugger, not to the program's output. The module logs what it does to
`CORPUS:scriptdbug.log` (`start N`, `exec LINE`, `out TEXT` the output or
error of a line, `user TEXT` a stop with a message, `super TEXT` an
exception, `quit`, `end`), kept in the run directory of a failed run.
The first: `blitz2/directmode-lines`, which the original passes too;
`blitz2/directmode-libcode` calls library code in direct mode after the
compile (Chr$, inline code, and VWait, a routine with a Blitz mode
variant), which blitz2 reads from the program's copy of the library
(change `acidlibs-on-demand`); the original passes it too.

**Test-local data.** A test may bring its own files: the directory
`ID.test/` beside `ID.test.bas` (change `basic-test-local-data`). Its
`ID.test.toml` declares each file in the table `data`, by its path
relative to `ID.test/` (subdirectories allowed; no `..`, no `:`, no
absolute path), with a build action; the data belong to one test, so the
table is refused in a `tests.toml`. A file of `ID.test/` that the table
does not declare, and a declared one that is not there, are errors of the
registration. Each cell finds the built files under `CORPUS:ID.test/`
(the placeholder `@TESTDIR@`) before its program runs.

| Action | The file | What the cell gets | Options |
|---|---|---|---|
| `basic-compile` | `NAME.bas`, a Blitz source | the executable `CORPUS:ID.test/NAME`, compiled in the cell's emulator session before the driver | `compiler` (`same`, `port`, `orig195`, `orig210`), `libs` (`same`, `cd`, `clib`), `runtime-errors` (`same`, `on`, `off`), `overflow-check` (`same`, `on`, `off`), `debug-info` (`same`, `on`, `off`: the compiler option "Create Debug Info for executables"; no cell sets it, `same` is `off`; tedstub `debuginfo=on`); `same`, the cell's value, by default |
| `copy` | any file | the file as it is | none |
| `mktestdata` | `NAME.spec` | `NAME`, made on the host by `tools/mktestdata` | none |

The short form `"FILE" = "ACTION"` in `[data]` takes the action with its
defaults; a table `[data."FILE"]` per file sets the action and the
options, one per line. A data source of `basic-compile` is tokenised with
the cell's token list and gets the placeholders of a test source, but no
check macro (its program has no result file). An unknown action or
option, an option the action does not take, a value that is none of the
option's, and a fixed option that needs original material (a compiler
other than `port`, or `libs = "cd"`) in a test with a cell of the side
port are errors naming file, line and key.

```toml
# an example, not a file of the tree: libs/editlib-edit-eof.test.toml
[data]
"input.txt" = "copy"

[data."child.bas"]
action = "basic-compile"
runtime-errors = "on"
```

**The matrix.** The table `matrix` names the axes: each key a run
setting that is no list, each value a non-empty list of its values as
strings (an integer as `"60"`). A list value outside this table is no
axis; any other key in it is an error naming the key. The cells are the
product of the axes minus the cells that an `exclude` selector matches; a
cell is named by its values in the order of the table above, `,` between
them (`orig195,cd`), and the only cell of a test without axes is `default`.
If a nearer file sets a key that a farther one makes an axis, it is no
axis (and the other way round); both in one file is an error. A cell needs
original material if its compiler is not `port` or its libraries are the
CD's; such cells are the side `originals` of a case.

```toml
# an example of a directory's tests.toml (not a file of the tree)
root = true
timeout = 90
exclude = ["compiler=orig195,libs=clib"]

[matrix]
compiler = ["port", "orig195"]
libs = ["cd", "clib"]          # three cells: port,cd  port,clib  orig195,cd
```

**Cell selectors** name cells by the values of their settings:
`TERM[,TERM...]` without blanks, a `TERM` is `KEY=VALUE` with `KEY` a run
setting that is no list and `VALUE` one of its values; in the selector of
an assertion `case=NAME` also restricts it to the case `NAME`. A cell
matches if its value of every `KEY` (the axis value, else the setting,
else the default of the table above) is `VALUE`. The more terms, the more
specific the selector.

#### Assertions

An assertion judges what the program cannot state itself: a key `QUERY =
"PREDICATE"` in the table `asserts` (all cells) or `asserts."SELECTOR"`
(the cells the selector matches). The grammar:

```
query      = "rc" | "requester" | "compile" | "compile.log" | "compile.inject"
           | "output" | "serial" | "inject" | "session" | "end.case" | "end.run"
           | "check." NAMESPACE "." NAME [ ".expected" | ".actual" ]
           | "data." FILE | "run." NAMESPACE "." NAME [ ".rc" | ".output" ]
           | "compile.log." JOB | "compile." JOB
           | "compile.warnings" [ "." K ] | "compile.rc"
K          = digits, from 1, no leading zero
predicate  = CMP value | ["not "] "contains" string | "matches" string
           | ["not "] "exists" | "count" CMP integer
CMP        = "==" | "!=" | "<" | "<=" | ">" | ">="
value      = integer | string | word
integer    = ["-"] digits | "$" 1*8 hex-digits     ; "$": 32 bits, signed
string     = '"' { char | '\"' | '\\' } '"'
word       = "ok" | "fail" | "not-run" | "done" | "open" | "timeout" | "halt" | "none"
```

Blanks may stand around the operator and the value. `NAMESPACE` is the
case, the procedure, `init` or `cleanup` a check stands in, `NAME` the check's
name (a check that a configuration names must have one). `JOB` is the
name of a compile job of the cell: `j000` the driver's job, `r001` the
run from the editor (a cell with `editor-run = "on"`), a jobline ID, the
file of a data source of `basic-compile` (`compile.log.victim.bas`); a
name that is no job of the test is refused naming file, line and query.

| Query | What | Predicates |
|---|---|---|
| `rc` | the exit code of the program (not of a run from the editor: refused there) | `CMP integer`, `exists` |
| `requester` | the requesters shown, but the runtime errors the case announced (not of a run from the editor: refused there) | `contains`, `matches`, `exists`, `count` |
| `compile` | `ok`, `error LINE MESSAGE` or `none` | `==`/`!=` with `ok`, `none` or a string, `contains`, `matches` |
| `compile.log`, `output`, `serial`, `inject` | the compiler's log (its output, then tedstub's log), the printed output (of a run from the editor: its console), the serial data, inject's report (the output's lines that start with `inject:`, of a cell whose program runs through inject: `pad`, or a `runwrap` of `@INJECT@`; of any other cell not captured) | `==`/`!=` string, `contains`, `matches`, `exists` (not empty) |
| `compile.inject` | inject's report of the compiler: the lines of the compiler's output that start with `inject:`, of a cell whose compiler runs through inject (a `wrap` of `@INJECT@`); of any other cell not captured (`compile.log` keeps the lines) | as `inject` |
| `compile.log.JOB` | the block of the job `JOB` in tedstub's log (below), with the size of `RESULT ID ok SIZE` removed as in `compile.log`; in the block of a data source its job ID is written as its file and its staged source as `@DATA:FILE@`; a job that logged nothing: not captured | as `compile.log` |
| `compile.JOB` | the compile result of the `jobline` job `JOB` (`job=` or `resident=`): `ok`, `error LINE MESSAGE` (the line of the compiled source; for a job of `@DRIVER@` the driver's line), another result of its `RESULT` line, or `none`; no default. Refused for `j000` (the query is `compile`), for a data source (`data.FILE`) and for a `run=`, `menu=` or `cli=` step and `r001` (their outcome is in their block, `compile.log.JOB`) | as `compile` |
| `compile.warnings` | the warnings of the driver's compile, one line per warning in the order the compiler gave them (below); the empty text if it gave none; not captured if the compile did not end. No default. Refused in a cell of `compiler = "amiblitz3"` (its warnings have another form and other names) | `==`/`!=` string, `contains`, `not contains`, `matches`, `exists`, `count CMP integer` (the number of entries) |
| `compile.warnings.K` | the K-th entry of `compile.warnings` (K from 1) without its newline; beyond the list not captured | as `compile.warnings` but `count` |
| `compile.rc` | the return code of a compile from the command line (`compiler = "ab3"` or `"amiblitz3"`: the `rc=` line behind the compiler's output); not captured if the compile did not end. No default. Refused in a cell of the editor path (`port`, `orig195`, `orig210`), whose return code is that of the whole job list | `CMP integer`, `exists` |
| `session` | how the session ended: `done` the job's end, `timeout` the time limit or the hang check, `halt` the emulated CPU halted, `crash` the crash check (an untrapped exception or a dead-end alert, "Running them"; judged like `timeout` for every other query) | `==`/`!=` with `done`, `timeout`, `halt`, `crash` |
| `crash.vector`, `crash.alert`, `crash.address` | the session's first crash (the crash check, also of a session that ended `done` in its grace): the exception's vector (5 a division by zero, 3 an address error), the alert's code (`$81000005`), the fault address of a bus or address error; a value the crash does not have (an alert has no vector, an exception no alert code, only a bus or address error an address) and a session without a crash: not captured | `CMP integer` (the code and the address as `$` values, 32 bits), `exists` |
| `crash.task` | the name of the crash's task (`ln_Name`, e.g. `Initial CLI` for the job's shell; the command's name is not part of it); not captured where it could not be read | `==`/`!=` string, `contains`, `matches`, `exists` |
| `end.case`, `end.run` | the end entry of the case, of the run | `exists`, `not exists` |
| `check.NS.NAME` | the check's verdict: `fail` if any of its entries failed, `not-run` without entries; of a named `!ExpectError`: `ok` its requester came, `fail` it did not | `==`/`!=` with `ok`, `fail`, `not-run` |
| `data.FILE` | the compile of the data source `ID.test/FILE` ([Test-local data](#the-run-configuration)): `ok`, `error LINE MESSAGE` (the line of the data source) or `none`; by default `== ok`, and a result its assertion does not ask for makes the cases of the cell BROKEN | as `compile` |
| `run.NS.NAME` | the program the `!RunProgram` named `NAME` in `NS` started, for what the case cannot check itself: `done` it returned, `open` it did not (it hung or crashed), `not-run`; by default `== done` for every program that ran | `==`/`!=` with `done`, `open`, `not-run` |
| `run.NS.NAME.rc` | its return code (no default: the case checks `*r\rc`); where the system gave none (`runend K -`) the cell cannot be judged | `CMP integer`, `exists` |
| `run.NS.NAME.output` | what it wrote, `CORPUS:out/run-K.out`, also when it did not return | `==`/`!=` string, `contains`, `matches`, `exists` |
| `check.NS.NAME.expected`, `.actual` | the expected, the actual value of its first failed entry, else of its first | `CMP integer` (long values; the 32 bits of a quick or FFP float value, `$00018000` for the quick 1.5), `==`/`!=` string (decided by the length and CRC32 of the whole value, also of a cut one), `contains`, `matches` (strings; only on a value the library did not cut to fit the line: on a cut one the cell cannot be judged); a cut value is reported as its start with `(cut, length N)` |

`contains` holds if the text (a requester, for `requester`) holds the
string; `matches` if a line of it matches the pattern of `outmatch` (`*`
any characters, `#` a decimal number, `\c` the character `c`).

**The compile jobs and their queries.** `compile` is the driver's result
(default `== ok`), `data.FILE` a data source's (default `== ok`),
`compile.JOB` a `jobline` job's (no default): one query per result.
`compile.log` is the whole log (the compiler's output, then tedstub's
log), `compile.log.JOB` the block of one job in it, so that a test that
judges several jobs (`compiler-racing-stripe-wide`: j000 and j001) has
one assertion per block. tedstub's log is cut into steps: a line
`KEYWORD<TAB>ID...` (`JOB`, `XTRA`, `XTRAERR`, `WARNING` (a warning of
the compile, the editor's requester `Warning: ...`; the compile goes
on), `RESULT`, `MENU`, `POINTER`, `OPENIO`, `PANIC`, `CLOSEIO`, `CONSOLE`, `OUTPUT`,
`REQUESTERS`, `PROGRESS`, `STRIPE`, `GUARD`) belongs to the job `ID`; a
requester line without an ID to the job of the next ID line, but before
a `JOB` line to that of the previous one (a job begins with its `JOB`
line, a menu item's requesters come before its `MENU` line); `BATCH`
lines and the version requester's lines before `BATCH start` belong to
no job. The block of a job is its lines in log order up to its last line
that carries its ID; a job that runs again in a later session (after an
abort) adds its lines to its block. The block of a data source comes from the log of
the session that compiled it (its compile part's own, where it has one).
A job that did not run has no block: `not exists` holds; "ran and logged
nothing of a kind" is `not contains` on a line of the block or
`compile.JOB`. inject's report of the compiler (`compile.inject`) is one
for the whole compiler process, written when it ends after all jobs: it
has no query per job.

**The warnings of a compile.** `compile.warnings` is a text of entries,
one per line, each `PLACE NAME TEXT` with blanks between the fields and a
newline at its end: `PLACE` the line of the test source the warning
names, `driver:N` for a line N of the driver outside it (as `error
driver:N` of `compile`), for a warning in another file the place as the
compiler prints it (`CORPUS:ID.test/inc.ab3:3`; the session's volume
`CELLk:` of the cell is written as `CORPUS:`) and `-` without a place;
`NAME` the warning's name (`shared/ab3job/warnlist.h`) or `-` where the
compiler names none; `TEXT` the message. In the editor path (blitz2
through tedstub, BB2 mode: `port`, `orig195`, `orig210`) the entries are
the `WARNING` lines of the block of `j000` (`port`: `tedstub-c`,
"The prev build"): `Warning: TEXT`
(`Clash in Residents: #NAME`) as the entry `- - TEXT` (the editor shows
no type warning; the runner still reads the old forms `Warning: line N:
TEXT [NAME]` and `Warning: NAME: K more`); the original compilers give none, so their list is empty. On the
command line (`compiler = "ab3"`, AB3 and BB2 mode) they are the lines
`SOURCE: warning: MESSAGE [NAME]` and `SOURCE:LINE: warning: MESSAGE
[NAME]` of the console, `SOURCE` the driver giving the line of the test
source (`-` for a driver without a line). A line the runner cannot read
and a name that is none of `warnlist.h` make the queries of the warnings
and `compile.rc` of the cell cannot-be-judged (ERROR), naming the line.
A case that asserts them runs on its own (an observation of the whole
program). The warnings are judged apart from the rest of the compiler's
output: a missing, an added, a changed and a reordered entry each fail.
Assert the whole list by `==` (the text ends with a newline), or each
entry by `compile.warnings.K` and the number by `count`, so that "these
and no more" is one line each:

```toml
# an example, not a file of the tree: warn-datafrac.test.toml
compiler = "ab3"

[asserts]
"compile.warnings.1" = "== \"14 datafrac Fraction of a Data.b value discarded\""
"compile.warnings" = "count == 1"
"compile.rc" = "== 5"
```

There is no default assertion of the warnings, so existing tests do not fail on a
warning they do not name; "none" is `count == 0` or `== ""`. A test of
`tests/ab3/model/` that has the cell `amiblitz3` too excludes it
(`exclude = ["compiler=amiblitz3"]`) or selects `compiler=ab3`. The warnings
of a data source or a `jobline` job stay in their block
(`compile.log.JOB`).

**What `requester` sees** (a limit, see `TODO.md`): reqtrap
(`tests/corpus/amiga/reqtrap.c`) writes each requester as a line
`REQUESTER: ...` of the program's output, and the query takes only that
line. A requester text with a line break (an EasyRequest whose text has
several lines) ends there for the query: its further lines, the gadgets (`gadgets "..."`) and the answer
are not in `requester` but in `output`. Write a `contains` or `matches`
on the first line of the text, or use `count`.

**Writing a predicate in TOML.** The predicate is a TOML string, so its
own quotes are `\"`: `inject = "contains \"written behind\""`; a quote
that belongs to the compared text needs the escape of both levels
(`\\\"`). `inject == "..."` compares the whole report, so the string ends
with `\n`; a `contains` over several lines writes `\n` between them and
the prefix `inject: ` at the start of each following line
(`"contains \"a\ninject: b\""`). There is no `and` or `or` in a predicate:
two conditions are two assertions on two queries, or the alternatives of
`[ends]`. `== ""` is the empty string.

**A CPU halt** (`session == halt`) removes `rc`, `inject`, `end.case` and
`end.run`: the deviation of such a cell declares them `"not exists"`
(`inject` too, where `[asserts]` names `inject`). `end.run` exists after
an `End` in a case and after a Ctrl-C break (rc 20), unlike after a crash.

**One assertion per query.** For a query only one assertion applies to a
cell: that of the nearest file, and in it that of the most specific
selector; assertions are never added up. Two different ones of the same
rank are an error naming both. Without one, the defaults apply:

```toml
[asserts]
rc = "== 0"
requester = "count == 0"
"end.case" = "exists"          # a query with a "." is a quoted key
"end.run" = "exists"
```

and every check with entries must have passed, unless an assertion names
it; in a cell that runs from the editor `rc` and `requester` have no
default. A test that expects another exit code sets `rc = "== 20"` in its own
file and keeps the other defaults.

**Deviations of the original.** A test of an original bug declares in its
`ID.test.toml` what the original's faulty part changes, as assertions in
the table `deviations."SELECTOR"`, the selector naming the cells with the
faulty part (`libs=cd` for a library bug, `compiler=orig195` for a compiler
bug). In those cells a deviation replaces the assertion of its query;
further deviations of the same table (the actual value of the failing
check) are its validators.

```toml
# an example, not a file of the tree: libs/shapeslib-frames-maximum.test.toml
# (a real one with deviations: libs/shapeslib-loadshape-anim-interleave.test.toml)
fixed-orig = 265

[deviations."libs=cd"]
"check.frames_maximum.width" = "== fail"
"check.frames_maximum.width.actual" = "== 0"
```

An announced runtime error is judged like a check: a named
`!ExpectError{"MESSAGE","NAME"}` is the query `check.NS.NAME`, so a
deviation declares the original's other error (`== fail` with its
`requester`) while the announcement stays for the port.

**Alternative ends.** An original whose end varies with the memory
layout (it returns or hangs, crashes or not) declares its ends in the
table `ends."SELECTOR"` of the test's own file: a required `reason` and
under every other key a named alternative, a non-empty list of `QUERY
PREDICATE` (the grammar above; the queries `session`, `crash.*`, `rc`, `requester`,
`end.case`, `end.run`, `output`, `check.*`, `run.*`). It is a declared deviation:
it applies where the deviations apply, counts for `fixed-orig` and
`extension`, and is refused with `fixed` and in a `tests.toml`. There the
queries the alternatives name leave the other assertions and the
defaults, the cell passes that point if one alternative holds wholly, and
the report names the one that held, or each with its failed assertion.
One alternative is built in: `abnormal = ["any", ...]`, the general
abnormal end of an original that corrupts memory (below); a list without
the word `any` is an ordinary alternative, also under the key `abnormal`.

```toml
# an example, not a file of the tree: libs/blitzoslib-selectbox-range.test.toml
[ends."libs=cd"]
reason = "the original draws a box from the memory behind the table (#82); whether it then returns or hangs depends on that memory"
returns = ["session == done", "rc == 0", "end.case exists", "end.run exists"]
hangs = ["session == timeout", "rc not exists", "end.case not exists", "end.run not exists"]
```

**An original that corrupts memory.** An original whose faulty part
corrupts memory (a wild write or copy, a jump into data or through a
garbage register, a free of memory it does not own) has no defined end:
it may crash with a requester, hang, halt the CPU or return, depending on
the layout and the timing, and the end differs from run to run and between
the sessions of a full run. Its test declares in `[ends."SELECTOR"]` the
general abnormal end, the built-in alternative `abnormal = ["any"]`, and
nothing else about the abnormal end (no `requester` text, `rc`, `end.*` or
`output` assertion of its own):

```toml
# an example, not a file of the tree: libs/blitzoslib-boxstring-all-spaces.test.toml
[ends."libs=cd"]
reason = "the original ... (#N): memory corruption, so the end is not defined"
abnormal = ["any"]
```

The runner expands it to four alternatives, the places where the end can
come: before the end of the case, behind it, behind the end of the run,
and (a handler that ends the program, so the case has no end entry)
behind the end of the run without the case. Written out, the table is

```toml
# the same, written out; an example, not a file of the tree: libs/blitzoslib-boxstring-all-spaces.test.toml
[ends."libs=cd"]
reason = "the original ... (#N): memory corruption, so the end is not defined"
abnormal = ["session != done", "rc not exists", "requester count >= 0", "end.case not exists", "end.run not exists"]
abnormal_after_case = ["session != done", "rc not exists", "requester count >= 0", "end.case exists", "end.run not exists"]
abnormal_after_run = ["session != done", "rc not exists", "requester count >= 0", "end.case exists", "end.run exists"]
abnormal_run_only = ["session != done", "rc not exists", "requester count >= 0", "end.case not exists", "end.run exists"]
```

and the report names them so. `session != done` holds for a crash (the
session runs into its timeout), a hang and a halt. The alternatives name
`rc`, `requester`, `end.case` and `end.run` although they need no value of
them: a query that no alternative names keeps its default (`rc == 0`,
`requester count == 0`, both end entries `exists`) and would fail a
crash. `requester count >= 0` always holds and only takes the query out of
the defaults. After a halt the cell has none of `rc`, `inject`,
`end.case`, `end.run`; a test that asserts `inject` keeps the deviation
`inject = "not exists"` for the cell (an alternative cannot name
`inject`). A check that the crash can hide or the bug can fail is named
with `!= ok` behind `any` and so goes into each of the four (`abnormal =
["any", "check.NS.NAME != ok"]`, as `palettelib-stopcycle-cycon` does): a
check an alternative names is not required to pass. Further elements may
name `output`, `check.*` and `run.*`, not the queries the built-in sets;
the word `any` elsewhere (another key, another place in the list), another
bare word in its place, `abnormal = "any"` and the keys
`abnormal_after_case`, `abnormal_after_run`, `abnormal_run_only` next to
it are refused.

If the original has also been seen to return, add `returns = [...]`
(`session == done`, `rc == 0`, `end.case exists`, `end.run exists`,
`requester count == 0`) with an observation only the bug gives: a failed
check with its actual value, inject's guard report (`output contains`), a
wrong result. The fix is told from the bug by the port cell's plain
assertions: `session == done`, `rc == 0`, `end.case`, `end.run`, the
checks passing.

An idea for such a test, not implemented and not a rule: prefill memory
and stack so that the original's wrong return always lands in a clean end
of the wrong kind, for example an exit stub with a recognisable end. The
end then becomes deterministic, and the test can declare that specific end
instead of `any`. Where that needs excessive effort, a stable hang or halt
is declared as the specific end.

A test keeps a specific end (the requester text, the alert number, a single
`session == timeout`, `halt` or `crash`) only if that end is the bug itself and not
a consequence of corrupted memory: an odd address on the 68000, a V36
call on Kickstart 1.3, a division by zero, a call through a base of 0 (the
vector table at the low addresses is fixed), an error message, a loop that
really never ends (a wait for an event, 2^32 iterations without a write).

**The environment file** of a build (written by CMake,
`cmake/basic-test-model.cmake`: `build/amiga/tests/model-env.toml`) gives
the placeholders and the directory where the search for `root = true`
stops, and in its table `runner` what only the runner uses (the
compilers, the library sets, the programs of a session, the test library
and its macro text, the tokeniser, the RWE user libraries, the work
directory and the defaults of `timeout` and the hang check; the keys:
`tests/corpus/runner/caserun.h`):

```toml
top = "/path/of/the/repository"
[placeholders]
TESTDATA = "/path/of/the/test/data"
[runner]
timeout = "90"
```

## Tests that judge themselves

A Blitz test of the **BASIC test model** (changes `basic-testlib`,
`basic-test-runner`; for the bug-orig tests `bug-orig-basic-tests`) is a
source `ID.test.bas` whose program checks the correct behaviour itself
with the test library, and its run configuration. It has no `ID.expect`
and no recorded original: what a run must show is in the source (the
checks and their expected values) and in the configuration (the
assertions, and for an original bug the declared deviations of the
cells with the faulty part). This section is the guide for writing one;
the contract is in [Blitz test sources and the result
file](#blitz-test-sources-and-the-result-file), the keys in [The run
configuration](#the-run-configuration); how an old-form bug-orig test
becomes one: [Moving a bug-orig test to the
model](#moving-a-bug-orig-test-to-the-model).

### Files and names

| File | |
|---|---|
| `DIR/ID.test.bas` | the source: declarations and blocks (below); `ID` lower-case kebab-case (letters, digits and `-`; the registration refuses `_`: `bb-blitlib-*`) |
| `DIR/ID.test.toml` | its own configuration (optional): the run settings, the matrix, the assertions; `fixed-orig`/`fixed` and the deviations only here |
| `DIR/ID.test/` | its own data (optional): the files its `ID.test.toml` declares in the table `data`, each with a build action ([Test-local data](#the-run-configuration)); a cell finds them built under `CORPUS:ID.test/` (`@TESTDIR@`) |
| `DIR/tests.toml` | a directory's configuration, inherited by the tests below it |
| `tests/tests.toml` | the root (`root = true`): the search for configuration files stops here |

The tests of `tests/bug-orig/AREA/` and `tests/blitz2/` are found by
their file names: adding `ID.test.bas` touches no CMake file. The build
step of the directory (`tools/testreg`, `cmake/basic-test-model.cmake`)
reads every source and configuration, checks them (the form of the
source, every key, the queries against the checks of the source) and
registers one ctest test per case and side: `PREFIX_ID__CASE` for the
cells without original material (the port with the C libraries; label
`emulator`, and `bug-orig` too for a case with a declared deviation of an
open bug), `PREFIX_ID__CASE_originals` for the cells with it (an
original compiler or the CD's libraries; label `originals`). `PREFIX` is
`bug_orig_` (`tests/bug-orig`, `regression/` `regression_`) or `blitz2_`;
`-` of the id becomes `_`. The list is complete after the build, as with
`gtest_discover_tests`: `ctest -N` before it does not show a new test.
A changed source or configuration file, or a file of `ID.test/` changed,
added or removed, registers again in the next build. A bug-orig test (all areas but `regression/`) must declare a
deviation of the original; without one it is BROKEN.

### Writing a test source

A source holds declarations and blocks, nothing else (the build refuses
the rest, naming file and line):

* **Blocks**, each macro on a line of its own (a comment may follow):
  at most one batch init, one or more cases, at most one batch cleanup, in
  this order. A case is a subroutine the driver calls (`Gosub`), so
  `SetErr`, `SetInt`, local `Dim List`s and labels work in it; a loop,
  `Select` or block `If` must not cross the start or end of a block, and
  neither may `CNIF`/`CEND` (a whole block may stand inside one).
* **Outside the blocks** only declarations: constants (`#NAME=...`),
  `Macro`, `Statement` and `Function` definitions, `NEWTYPE`, `DEFTYPE`,
  the directives `CNIF`, `CSIF`, `CELSE`, `CEND`, `CERR`, `OPTIMIZE`,
  `Syntax`, `WBStartup`, `NoCli`, `CloseEd`, labels and the data
  statements (`Data`, `Dc`, `Dcb`, `Even`, `IncBin`). A helper is a
  procedure or a subroutine inside a case, never a `Gosub` target outside
  the blocks; `INCLUDE`/`XINCLUDE` and calls of the source's own macros
  are refused there (their text would hide checks from the numbering).
  A label outside the blocks is a BASIC label (`.name`); `name:` counts
  as executable code and is refused. Assembler instructions are code too:
  an assembler routine or a trap handler stands inside the case behind a
  `Goto` that skips it (a `Dc` table it uses may stand there too), and
  its labels are `.name` labels as well. `Data` stays outside the blocks
  behind a `.label` that the case reads with `Restore`; inside a case it
  would run as code. A label behind data of odd length (`IncBin`, `Dc.b`)
  needs an `Even` before it when a `Goto` jumps to it.
* **Helpers**: a `Gosub` helper of an old program becomes a `Function` or
  `Statement` (its checks are named by the procedure, see **What runs**)
  or a label inside the case. A `Statement` takes at most 6 parameters ("Too many
  parameters" at the 7th). An array that a helper `Function` uses cannot
  be declared in a case (the `Dim` must come before the function): use an
  allocated block (`AllocMem`) or a global array outside the blocks. A
  `Function` that stores a register into one of its own locals with
  `PutReg` leaves the local 0 in the original and overwrites memory in
  front of the globals (#1202, fixed in the port): a case that also runs
  against the original uses `PutReg` only into `SHARED` or global
  variables, in a `Statement` or inline in the case.
* **A trap handler that continues the case**: the trap leaves the frames
  of the library on the stack, and the block's final `Return` would
  return into the program behind the faulty call (the case runs again).
  Save the stack pointer before the act (`LEA sv(pc),a0 : MOVE.l
  a7,(a0)`) and restore it in the handler (`MOVE.l (a0),a7`) before the
  checks; a handler that only ends the program needs neither. A check
  cannot follow a `SetErr` jump into the end of the case: the handler
  holds the checks and the `End`.
* **Names**: a case name is `[a-z][a-z0-9_]*`, holds no `__`, does not
  end in `_originals` and is no token of any library set (case ignored;
  `on`, `add` or `count` are tokens). The names of procedures (`Statement`,
  `Function`) and variables must not be library tokens either, and a
  token also hits a plain variable name (`colour`, `bset`, `st`, `st0`,
  `er`, `on`, `before`, `after`, `eof`, `volume`, `instr`, `allocfill`,
  `weekday` were seen): the registration
  reports a case name at once, but a procedure or variable name fails
  only in the compile of the run, with a bare `Syntax Error` and the line.
  A check that a configuration names
  needs a name (the last argument, a string literal); a name is unique in
  its namespace (the case, the procedure, `init`, `cleanup`); within a
  case two checks must not have the same name (use two names for two
  paths).
* **Types of variables**: an untyped variable in a case is a Quick, not a
  Long. A test that holds pointers or addresses puts `DEFTYPE .l` outside
  the blocks (a pointer in a Quick variable gives errors such as "Unable
  to Free Memory").
* **Line length**: a line is at most 128 characters after the expansion
  of the macros (`tedsrc`: "a line is longer than TED allows"); a long
  string-building line is split.
* **What runs**: the driver calls the batch init only if a case is
  selected, then the case of the test, then the batch cleanup. Cases share
  the program's globals (they are subroutines of one program), so each
  case sets up what it uses; the batch init only provides data the cases
  read. A check in a `Statement` or `Function` runs in the case that calls
  it, but it is addressed by the procedure's name (`check.PROC.NAME`, not
  `check.CASE.NAME`); a procedure with checks must not be named like a
  case, `init` or `cleanup`.
* **Preconditions and checks**: `!Require{COND}` is the setup (a failed
  one ends the block at once: the case is BROKEN, the tested behaviour
  was not reached; in the batch init it breaks every case); `!Check...`
  is the tested behaviour (a failed one fails the case). An expected
  runtime error is announced with `!ExpectError{"MESSAGE"}` right before
  the statement that raises it (the configuration needs
  `runtime-errors = "on"`); the runner matches it with a requester whose
  text holds the message, and the case may end there.
* **Types**: `!CheckEq` compares longs, `!CheckQEq` quicks (exactly),
  `!CheckFltNear` floats within a delta, `!CheckStrEq` strings. The
  condition of `!Check` and `!Require` is a long; with the original
  compilers a Quick operand in it is cut to a long (#1177, fixed in the
  port), so a test that runs with them checks a quick value with
  `!CheckQEq` and a float value with `!CheckFltNear`, never a quick or
  float comparison with `!Check`.
* **Reading a value**: `.actual` of `!CheckQEq` and `!CheckFltNear` is
  the raw 32 bits (`$00018000` for the quick 1.5), of `!CheckEq` a signed
  decimal long (`$FFFFFFFF` is `-1`), of `!CheckStrEq` the text. To read
  what a check saw, take the failing check's `.actual` from the report,
  or the result file `out/test.res` in the run directory kept in
  `build/amiga/tests/model-runs/` ([Running and reading a
  test](#running-and-reading-a-test)); declare it in a deviation only if it
  is the bug's value and not an address.
* **Preconditions of the program's environment**: the path of a cell's
  volume is `CELL0:` (`CORPUS:` is an assign to it), so a program that
  compares or prints a path sees `CELL0:...`, never `CORPUS:...`; a test
  that needs the volume's name checks the part after the `:`. In a bundle
  (cases of several sources in one session, `tests/corpus/runner/README.md`)
  the cells share one volume `BUNDLE:`: a path in `CORPUS:` is
  `BUNDLE:cN/...`, and a cell can see the other cells' directories. The original's
  `LoadTrackerModule` needs `a6` = `DOSBase` (#443): a test that is not
  about that sets it before the call (`ciatrklib-*`).
* **Acts that depend on a register or the string buffer**: set it in the
  statement right before the act, with no check between the two (the
  library keeps `d2`-`d7` and `a2`-`a6`, but not what the compiler leaves
  in other registers or in the string buffer).
* **Placeholders**: `@LINE@` (the source line), `@CASE@` (the case the
  line stands in), `@TEST@` (the id), `@TESTDATA@` (`CORPUS:data`,
  where `files = ["data/NAME|@TESTDATA@/NAME"]` stages test data) and
  `@TESTDIR@` (`CORPUS:ID.test`, the test's own data) are replaced in code
  and strings, not in comments; any other `@NAME@` is refused. A data
  source of `ID.test/` gets the same placeholders.
* **A test that fails in full runs but passes alone**: once seen, mark
  it with `flaky = "DESCRIPTION"` in its `ID.test.toml`, the description
  saying what is known: the cell, the run in which it failed and how
  (the session, `rc`, a missing result file), the workaround the test
  uses, whether the cause was analysed. The key finds such tests
  (`ctest -L flaky`, `grep -rn '^flaky' tests`) and changes nothing of the
  verdict: a workaround (`isolate`, another order) is set by its own key.
  The key belongs to one test (the description is that test's) and is
  refused in a `tests.toml`.

Known limits of the compiler that a test meets (open issues):

* **#1183**: a comparison whose left operand is compound (`q*2>2.4`,
  `q+q>2.4` with a Quick `q`) is computed in the type of its context,
  so a Quick inside it is cut while the type so far is Long: in
  `!Check{q*2>2.4}` (the Long condition) and in `r.l=(q*2>2.4)` alike.
  Assign the compound operand to a Quick variable first
  (`t.q=q*2 : !Check{t>2.4}`), or check the value (`!CheckQEq{q*2,2.5}`).

### An example

The build runs this example (ctest `blitz2_model_readme_example`: the two
blocks written as `readme-example.test.bas` and its `.test.toml`, every
case on the port side; `tests/blitz2/readme-model-example.cmake`):

```basic-test
; readme-example: a batch init, two cases and a procedure that checks
Statement check_width{w.l}
  !CheckEq{w,16,"width"}
End Statement

!TestBatchInit
  w.l=16
  !Require{w=16,"set_up"}
!EndTestBatchInit

!TestCase{sizes}
  check_width{w}
  q.q=w/32
  !CheckQEq{q,0.5,"half"}
  !CheckFltNear{w*1.5,24,0.01,"float"}
  a$="a"+Chr$(9)+"b"
  !CheckStrEq{a$,"a"+Chr$(9)+"b","tab"}
!EndTestCase

!TestCase{out_of_range}               ; the runtime error is the correct result
  Dim a(5)
  !ExpectError{"Array Subscript out of Range"}
  a(9)=1
!EndTestCase
```

```basic-test-toml
# readme-example.test.toml: runtime error checking for !ExpectError, and
# the cells with the CD's libraries (the side originals) and the C libraries
runtime-errors = "on"

[matrix]
libs = ["cd", "clib"]
```

In `tests/blitz2/` this would be the ctest tests `blitz2_readme_example__sizes`,
`blitz2_readme_example__sizes_originals`, `blitz2_readme_example__out_of_range`
and `blitz2_readme_example__out_of_range_originals`.

### Running and reading a test

`ctest -R ID__` runs the tests of a source; one test runs the cells of
its side in as few emulator sessions as possible (`corpusrun case`,
`tests/corpus/runner/README.md`). The report names every cell that did
not pass, each failed check with its case, name, `ID.test.bas:LINE`,
expression and the expected and actual value, every assertion that does
not hold with the file and line it comes from, a compile error at its
line of `ID.test.bas`, and the verdict (exit status 0 passed, 1
reproduced, 2 error, 3 broken, 4 failed, 77 skipped; on the side
originals an open bug shown as declared is 0, reported as `REPRODUCED (as
declared, side originals)`). The run's files
(the driver, each cell's `CORPUS:` with the compiler's log and the
result file `out/test.res`) stay in `build/amiga/tests/model-runs/` when
the case did not pass. Two diagnostics run nothing:

```
build/amiga/host/corpus-runner/corpusrun case --env build/amiga/tests/model-env.toml \
    --source tests/blitz2/model-numbering.test.bas --print-config
build/amiga/host/corpus-runner/corpusrun case --env build/amiga/tests/model-env.toml \
    --source tests/blitz2/model-numbering.test.bas --case first --print-driver
```

The first prints the effective configuration: every key with its value
and the file and line it comes from, the assertions and deviations, the
defaults, the axes and the cells with their side. The second prints the
driver of a case (the macro text, `TLBegin`, the preprocessed source,
the calls); without `--case` the driver of all cases, the text the build
writes for the comparison with the prev build.

Without `--case` the runner runs every case of the source on the side
(`tests/corpus/runner/README.md`, `caserun.h` "The run of all cases"):
the cases share one run of the driver of all of them and each is judged
from its own block; a case that asserts an observation of the whole
program or announces a runtime error runs on its own, a shared run that
does not end cleanly runs the case open at its end on its own and the
others again, and a case that does not pass in a shared run is confirmed
on its own (its verdict there counts, and the report names it when the
two differ). The report marks the cases judged on their own `(alone)`
and ends with `ID.test.bas: N cases, side SIDE: VERDICT`; the exit status
is the worst verdict. ctest still runs one case per test.

A case test that names a bundle (`--test TEST --from-bundle NAME`; the
bundles of `corpusrun case --bundle`, `tests/corpus/runner/README.md`)
first looks for the verdict the bundle stored for it. A fresh one (judged
from the same source, configuration, test data, environment, runner and
emulator) is served: the test prints the case's report block as the run
alone prints it, then `corpusrun case: verdict from the bundle NAME` and
`@served v=1 test=TEST bundle=NAME`, starts no session (no `@stat` line)
and exits with the stored status. A stored verdict is read once; without
one (the bundle did not store it: the case did not pass or reproduce
cleanly there, or `ctest -R` ran the case test alone), with one of other
inputs, or a malformed one (named in the output) the case runs alone as
above.

### Bundle tests

A case whose test has one cell on the side port, a session of no special
kind and the time limit of the environment, 30 or 60 seconds, and that
does not run on its own in the run of all cases (`tj_bundle_case`,
`tools/lib/testjudge`) can share an emulator session with cases of other
sources. The registration (`tools/testreg/README.md`) groups such cases of
one directory's registration (`bug_orig_`, `regression_`, `blitz2_`) by
their session key, labels and fixtures and registers a ctest test per 16
of them: `PREFIX_bundle_N` (`bug_orig_bundle_3`), with the group's labels
and fixtures. It runs its members in one session and stores their
verdicts; it passes when it ran through, whatever the verdicts. The
verdicts are the case tests': each member's case test keeps its name,
labels, time limit and COST, takes its verdict from the bundle when the
bundle stored one and runs the case alone otherwise. It `DEPENDS` on the
bundle, which only orders the two: a preset or `-L LABEL` selects a bundle
together with its members (they have the same labels), and runs the
bundle first; `ctest -R ID__` selects the case tests without their bundle,
so they run alone, as does a list of case tests (`testinfo select`,
`--rerun-failed`). `ctest -N -R _bundle_` lists the bundles.

The cache option `BASIC_TEST_BUNDLE` (ON) switches them off
(`-DBASIC_TEST_BUNDLE=OFF`: no bundle test, every case test runs alone, the
registration as without bundles); a coverage build (`BLITZ2_COVERAGE`)
registers none, as a served case would leave no coverage file of its own.

## Original material and presets

Some tests need original material that is not in the repository (the CD,
the Aminet archive of the sources): once

```
cmake -P cmake/fetch-originals.cmake
```

(downloads about 65 MB, 37 MB of it the CD image; see `archive/README.md`; needs no build
directory). In an already configured build,
`cmake --build --preset amiga --target fetch-originals` works too. Without
these data the affected tests are skipped.

Building uses the preset `amiga` (cross compiler for AmigaOS; it also
builds the tools and host tests for it with the native compiler). The test
presets say **where** the tests run:

```
ctest --preset host       # on the host, without emulator (seconds), without the site tests
ctest --preset site       # the tests of the website (label site)
ctest --preset emulator   # in Amiberry (label emulator)
ctest --preset all        # both
ctest --preset bug-orig   # original bugs not fixed yet, known port bugs: fail on purpose
ctest --preset oracle     # AmiBlitz3's own compiler checks the expectations of tests/ab3 (only with -DBLITZ2_AB3=ON)
ctest --preset originals  # compare with the originals (writes no file)
ctest --preset perf       # the benchmark of the libraries: cycles per command against budgets
ctest --preset release    # the release packages (build the target release-packages first)
```

**Repeating a test** (`ctest --repeat until-fail:N -R NAME`, for a flaky
test): CTest repeats the fixture setup tests the test requires with every
run, for example `rwe_refbuild` (the reference build of the RWE sources;
`libs/userlibs/rwe/refbuild.cmake`) for the tests that need it. After one normal
run, which has built the fixture, add `-FA '.*'` (`--fixture-exclude-any`:
fixtures are not added automatically): only the named tests are repeated.
The fixture must then be in place from the earlier run.

The preset `oracle` (label `oracle`; only with `-DBLITZ2_AB3=ON`, which
configures `tests/ab3`) holds the tests that run the original
tool to validate our expectations, in both forms of `tests/ab3`: the
`amiblitz3` cells of the tests of `tests/ab3/model/` (`ab3_ID__CASE_oracle`,
one emulator session per case test on the first attempt; AmiBlitz3's
differences are their declared deviations), and `ab3_cli_ref_1` …
`ab3_cli_ref_N`, which compile the command line cases of `tests/ab3`
marked REF with AmiBlitz3 v3.14.0's own compiler and compare the program
output with the same expect files; `ab3_cli_ref_broken` and
`ab3_cli_ref_broken_date` check it with a wrong expect file. Amiberry runs
without the JIT there: the compiler crashes in its exit path under the
JIT when the host is loaded (#976); now and then a session of AmiBlitz3
still hangs silently until its time limit. The model runner stages and
retries an AmiBlitz3 cell once if the session times out before the test
program starts.

The cases of `ab3_cli` and `ab3_cli_ref` run in blocks, one emulator
session and one test each: `ab3_cli_1` … `ab3_cli_N`, `ab3_cli_ref_1` …
`ab3_cli_ref_N` (`tests/ab3/CMakeLists.txt`, `ab3_cli_blocks`). A block
holds at most `AB3_CLI_BLOCK` cases (cache variable; default 70, in a
build with `BLITZ2_COVERAGE`, preset `amiga-cov`, 20: the coverage
compilers need about 5 s per case and a session ends after
`AB3_CLI_TIMEOUT`, 600 s); the cases are spread evenly over the blocks
in their order of the list. The two cases of a `SAME` pair (their
executables must be byte-identical) stay in one block, which may grow
past the size for them; each block checks the `SAME` pairs and `HUNKS`
layouts of its own cases. A new case can move cases into the next block
and change the number of blocks; select the tests by `-R '^ab3_cli'`.
The compiler never changes, so the result changes only with the cases and
expectations: run `ctest --preset oracle` before merging a change of
`tests/ab3` (cases, `cli/`, expect files, `cli.cmake`); `testinfo select`
selects the tests then. `host`, `emulator` and `all` leave them out.

The preset `perf` (label `perf`) holds the benchmark of the libraries
(`perf`, "The benchmark" below): it measures, it does not compare
results, and it starts eight emulator sessions (about 15 s in all), so
`host`, `emulator`, `all` and the others leave it out. Run it for a change
that can make a library command slower or faster.

## host tests

The tools with deliberately broken inputs, the host tests of
the TED core (compiled natively, snitch), the declaration comparison (`declarations_*`: header,
entries, `!libfin` of every built library against the original of the
CD, same libraries in the same order; `blitzlib compare`; the
intended differences of fixed original bugs are listed in
`libs/GROUP/declarations-intended.txt`, each of them must occur; the
same for an RWE userlib, `rwe_declarations_NAME`, with
`libs/userlibs/rwe/NAME.declarations-intended.txt`) and the
instruction comparison (`asmcmp_*`: the routines of runerrlib, debuglib,
dhandlerlib, memacclib that remained in assembler, and bb2mullib's copies of
lmullib's longmult and quickmult (#1036), against the originals of the CD,
with `objdump` of the toolchain; `refcheck asm`,
[`tools/refcheck`](../tools/refcheck/README.md); only routines still
equal to the original are listed, a fix that changes one removes it
from the list; label `originals`, preset `originals`: a committed dump of
the routines would be a copy of the CD's code, so it is skipped without
the CD). The declaration comparison reads the declarations of the
originals as committed data, `tests/data/declarations/GROUP.txt` and
`rwe/NAME.txt` (`blitzlib decls`: one line per entry with its name and
help text as readable text, then argument types and numbers in hex; no
code; the format in `tools/blitzlib/README.md`), so it needs no CD;
`declarations_GROUP_data` and
`rwe_declarations_NAME_data` (label `originals`) check that the
originals still give them byte for byte (a changed original fails there;
with broken input `declarations_data_check_wrong`, and
`declarations_data_broken`: one changed byte of the data is a
difference), and `cmake --build --preset amiga --target
declarations-data` writes them (the RWE reference builds first:
`ctest --preset originals -R '^rwe_refbuild$'`). The check of TED's data in the build
(`refcheck data`) takes the intended differences of
`programs/ted/checkdata-intended.txt` (one check per line: C symbol,
`#NNN`, note; each must differ); `ted_checkdata_intended`,
`ted_checkdata_unlisted` and `ted_checkdata_stale` run it with a
deliberately wrong table entry, `blitzlibcompare_single_stale` the
declaration comparison with a stale entry. The formats of the lists and
the rule of the instruction comparison, with examples: `docs/development.md`, "Intended differences".
The token list (`tokens_*`: `bbsrc tokens`
makes it from a compiler and its libraries the way blitz2 builds it for
the editor) must equal `tests/data/ted-tokens.txt` with the CD's compiler and
libraries (`tokens_cd`, skipped without the CD), and with the ones built here
it must equal it plus the 127 entries of `tests/data/literallib-tokens.txt`
and the 2 of `tests/data/bb2mullib-tokens.txt` (`tokens_port`); `tokens_broken` checks that a missing library is noticed.
`rwe_residents_check_broken`: the comparison of two residents
(`tools/blitzres/check.cmake`) notices other contents. The libraries'
shadow headers of the NDK (`cmake/ndk-calls.cmake`,
`docs/libs/cmdlibs-port.md` "OS calls with a parameter in a3, a4 or a5"):
`ndk_list_ok` runs the configure check of `libs/include/ndk/functions.list`
alone, `ndk_list_missing` (TextFit taken out), `ndk_list_extra` (a
function the NDK does not have) and `ndk_list_pending` (TextFit as
`pending`, a state the list may not hold) with the list changed in
memory, each expecting the error naming the function;
`ndk_poisoned_call` compiles `cmake/ndk/poisoned.c` (a call of
BuildSysRequest, which has no safe form) with the library options and
expects the poison error, `ndk_poisoned_call_broken` the same without the
shadow headers, which compiles; `ndk_poisoned_va_call` (+ `_broken`) the
same with `cmake/ndk/poisoned-va.c`, a call of the varargs form
AddAppIcon (its wrapper of the toolchain's NDK, `static __inline__
__stdargs`, must be found by the scan); `ndk_varargs_inline` compiles
`cmake/ndk/varargs.c` (OpenWindowTags) and expects only its wrapper, with
the NDK's code and without a warning, `ndk_varargs_inline_broken` the
same with `cmake/ndk/varargs-old.c`, which adds an unused wrapper of an
older NDK's form (`static __stdargs`, not inline) that must be reported
(`cmake/ndk-test.cmake`; assembler text on stdout, no file).
ccache and `#embed` (`docs/development.md`, "ccache";
`cmake/ccache-embed-test.cmake`): `ccache_embed` (m68k compiler) and
`ccache_embed_host` (host compiler, in the host side) compile a source
that embeds a file with the build's compiler launcher, in a cache of
their own in the work directory: the same compilation twice must be a
cache hit, a changed embedded file must give the object the compiler
gives without the launcher; `ccache_embed_broken` and
`ccache_embed_host_broken` write the embedded file unchanged and expect
the stale cache hit to be reported. Skipped (77) without a launcher
(`BB2C_CCACHE=OFF`). The host side on its own:
`ctest --test-dir build/amiga/host`.
With `-DHOST_SANITIZE=ON` the host side is built with AddressSanitizer
and UBSan. With `-DHOST_COVERAGE=ON` it is built with gcov
(`--coverage -O0`) for the program code the host tests compile (the
sources below `programs/*/src/` and `shared/`; not the tools, the test
sources or the TED tools), and each host test `X` writes its `.gcda`
files below `build/<preset>/host/coverage/X/` (`GCOV_PREFIX`).

## emulator tests

Run in Amiberry; without Amiberry or without the data in `amiga-emulation/`
(`AMIGA-EMULATION-SETUP.md`) they are skipped.

### Running them

* **Parallelism:** the test presets run as many tests at once as the
  machine has CPUs (`"execution": { "jobs": "" }`, CMake presets version 11,
  so CMake 4.3; `perf` keeps 8); the number of emulator sessions is bound
  by the slots alone (below), a test that waits for one sits in a spare job.
  ctest starts the tests that took longest in the last run first, from
  `Testing/Temporary/CTestCostData.txt`. The tests of the emulation library
  that wait for real time (`amiga_emulation_supervisor`, 40 s) have the
  label `emulator` and run in `host_emulator`, not in the preset `host`.
  Each test uses up to `CORPUS_PARALLEL` emulators (default 3 under
  Linux, otherwise 1), as far as there are free slots (a runner that
  holds a slot does not wait for more, it runs its sessions one after
  another). `CORPUS_TIMEOUT` limits a session; reports are in
  `build/<preset>/tests/corpus/NAME.txt`.
* **Run directories:** `corpusrun pass` and `tedab run` work in a
  directory of their own below the pass file's `work=` directory
  (`WORK/run-XXXXXX`, `tests/corpus/runner/runwork.h`), so two runs of
  the same test at the same time (two ctest runs in one build directory)
  are independent. A run that passes leaves nothing in the build
  directory (its directory and `WORK`, if empty, go). A run that does
  not end with 0 stays and prints its directory (`the files of the run:
  DIR`), where its files are for diffing, for example
  `build/<preset>/tests/bug-orig/ID/run-XXXXXX/port/vol/out/` (the
  program's output and executable); it stays until the next run of the
  same pass starts: a run directory no runner holds any more (`flock`),
  the leftover of a failed, crashed or interrupted run, is removed then,
  and a run never removes a directory another run still uses. A run
  without a session (a skip, an error before the sessions) leaves
  nothing. Less than `min_free=` MiB free (pass key, default 64) in
  `WORK` before or after the sessions ends the run with exit status 2,
  `no space left in WORK (...)`, instead of a verdict on files a full disk
  may have cut short.
* **Fixtures and the run directory:** where a test reads what another
  test made, ctest knows it: `corpus` (setup) makes the executables and
  `defaults.xtra` that `ted_ab` reads (`corpus_originals` and
  `ted_ab_originals` likewise), and a cleanup test after the last reader
  (`corpus_cleanup`, `corpus_originals_cleanup`) removes the data. The
  setup's pass publishes its run (pass key `publish=NAME`) in the **run
  directory** `RUN`, `RUN/NAME`; the reader names its input relative to it
  (`corpus_out=run:corpus/clib/vol/out`, `tests/corpus/runner/rundir.h`).
  `RUN` is the environment variable `BB2C_TEST_RUN` of the ctest call,
  else `build/<preset>/Testing/runs/default`, which the cleanup removes
  again (a passed run leaves nothing in the build directory). Nothing
  locks the default directory: **two ctest runs in one build directory at
  the same time each set `BB2C_TEST_RUN`** to a directory of their own
  (`env BB2C_TEST_RUN=(mktemp -d ...) ctest --preset all` in fish), which
  the caller owns: the tests put only `NAME` and `NAME.keep` there and
  remove only those. A reader whose input is missing (the setup has not
  run, or the two runs name different directories) ends with exit status
  2 and a message that names `BB2C_TEST_RUN`, before any session, never
  with 77. A reader that fails marks the fixture it read
  (`RUN/NAME.keep`): the cleanup keeps the data then, for a look, until
  the next run of the setup replaces them. `ctest -R ted_ab` runs the
  corpus pass first (a short run). `ted_ab_parallel` and the TED bug-orig
  passes read no corpus run (`corpus_out=-`; `tedab lint` refuses a
  script with `@expect corpus` or `@xtra norunerr` in such a pass). The
  persistent caches `originals_refbuild` and `rwe_refbuild` are build
  products, not test results, and stay.
* **Work directories of the cmake script tests:** a test that runs a
  `cmake -P` script on a work directory (`-DWORK=`: the library tests in
  the emulator, the TED oracle check, `help_amiga`, the tool tests of
  `tools/`) runs it through `cmake/with-workdir.cmake` (`-DTEST_SCRIPT=...
  -P ${WITH_WORKDIR}`): the script gets a new directory
  `WORK/run-XXXXXX`, or `NAME-XXXXXX` below `BB2C_TEST_RUN` if the caller
  set it (the caller's directory: only the run directory is put there and
  removed). A script that passes or is skipped leaves nothing (the
  directory, and `WORK` if empty); one that fails keeps the directory and
  prints `the files of the run: DIR`. `-DWANT_FAIL=ON` for a test about a
  script that must fail (the selftests whose output ctest matches): its
  failure counts as the pass, a pass is kept. Two ctest runs in one build
  directory share no such directory; `with_workdir` tests the wrapper.
  Not yet through the wrapper: the tests whose script uses `WORK` as the
  parent of a layout of its own (`corpus_record_target`,
  `bug_orig_record_target`, `*_min_free`, the `want.cmake` tests), the
  `inject_*` tests, `tests/ab3`, `tests/bug-port` and the host test
  programs that take a directory (`runner_runwork`, `runner_rundir`).
* **Slots:** over everything (all runners, build directories and
  worktrees of the machine) at most `AMIGA_EMULATION_MAX` Amiberry
  sessions run at once (environment, 0 = no limit; without it the number
  in the file `max` of the slot directory, default 60 % of the online CPUs,
  rounded, at least 1, at most 64: 10 on 16 CPUs; how to change it
  while tests run: `AMIGA-EMULATION-SETUP.md`). A further session waits
  for a free slot (`tools/lib/amiga_emulation/README.md`, "Slots: how runners wait"); the
  wait does not count into the session's timeout, and every emulator test
  has `EMULATION_QUEUE_WAIT` seconds (default 7200,
  `cmake/emulation-queue.cmake`) more in its ctest TIMEOUT for it.
* **Snapshot mode:** a session with a slot starts from a savestate of the
  booted system instead of booting (about 13 s less per session; the
  first session per slot and configuration boots and saves it).
  `AMIGA_EMULATION_SNAPSHOT=0` turns it off. The snapshots belong to the
  build directory and are kept across ctest runs; a session restores one
  only while its key still matches, otherwise it boots, saves anew and
  removes the stale snapshot. `amiga_run --purge-snapshots [BUILDDIR]`
  removes a build directory's snapshots by hand. Details:
  `tools/lib/amiga_emulation/README.md`, "Snapshot mode".
* **A halted CPU:** a session whose emulated CPU Amiberry has halted (a
  double fault, a jump to no memory: it never runs again) ends at once
  with the state `halt` instead of waiting for its time limit
  (`timeout`) (`tools/lib/amiga_emulation/README.md`, "Session states").
* **A crashed session:** the supervisor of every session watches the
  job's exceptions and exec's alerts (Amiberry 8.5's exception mask, a
  poll once a second); an untrapped exception (the guru, "Software
  Failure") or a dead-end alert ends the session about 2 s later with the
  state `crash` instead of waiting for the hang check or the time limit,
  and the session records the vector or alert code, the PC, the fault
  address and the task (`tools/lib/amiga_emulation/README.md`, "The crash
  check"). `AMIGA_EMULATION_CRASH_CHECK=record` only records (the sessions
  end as without the check), `off` turns it off.
* **Compiles on the host:** the tests that only compile run their
  compiles under volamos, an API-level AmigaOS runtime on the host, instead
  of in emulator sessions, when volamos is usable: an executable `volamos`
  in `PATH`, version 0.25.0 or later (`VOLAMOS_VERSION_MIN` in
  `tools/lib/volamos/volamos.h`; no upper bound), the environment
  variable `BB2C_VOLAMOS` not `0`, and the port's `mathffp.library`
  built (`build/<preset>/tools/mathffplib/libs`, a target of the
  `amiga` preset; `tools/lib/volamos/README.md`). Every volamos call
  loads that library with `--libs-dir` in place of volamos' built-in
  mathffp, whose results differ from the Kickstart ROM's: the port's
  library is the C FFP with the ROM's results
  ([`tools/mathffplib`](../tools/mathffplib/README.md), "The FFP
  reference data"), so a Float value the compiler computes through
  mathffp is the emulator's. These
  are the comparisons with the prev build of one source (`PREFIX_ID_prev`,
  the old-form `NAME_prev`; "The prev build"), their selftests
  (`blitz2_selftest_model_*_prev`, `compiler_selftest_*_prev`) and the
  cells on the side port of case tests whose `end.run` assertion is `not
  exists` and whose program does not run (`tj_compile_only`: a case that
  asserts its requester, output, serial data, inject's report or a started
  program, or has an `!ExpectError` or `!RunProgram`, runs a program that
  stops before the end entry of its run; its cell stays in the emulator
  and the output names the reason). No program runs under volamos. A
  candidate stays in the emulator when it needs what volamos does not
  model or the emulator gives (a machine other than the default, `uae`,
  `rtg`, floppies, mounts, the serial port, a compiler through inject, a
  run from the editor, a `jobline` with `run=`, `remove`, `defaultdbug`,
  AmiBlitz3's compiler, original material, more than one source, a source
  of more than 16384 bytes, where the emulator is faster:
  `corpus_host_refusal`, `CORPUS_HOST_MAX_BYTES`); its output names the
  reason. A volamos call still running after 20 s (`CORPUS_HOST_LIMIT`,
  the pass key `host_limit=`) is stopped and the compile falls back to
  the emulator (`volamos stopped (longer than the host limit of 20 s)`).
  The host compiles of all runners share slots of their own (4 at a time;
  `BB2C_VOLAMOS_MAX`, 0 = no limit, or the file `max` of
  `$XDG_RUNTIME_DIR/volamos-slots` sets another number), and the wait for
  one is the `wait` of the `@stat` line. Both configurations
  of a comparison run in one runtime: if volamos fails for one of them
  (exit status 98, a signal, no start, the host limit), the whole pass
  compiles again in the emulator; a compile-only cell whose host compile writes the
  executable after all runs in the emulator, where it would have run.
  Without a usable volamos (or with `BB2C_VOLAMOS=0`, or without the
  port's `mathffp.library`) the tests compile in
  the emulator as before and say why in one line; a test is skipped (77)
  only where it was before, without an emulator for a compile that needs
  one. A host compile prints `corpus: CONFIG: volamos (host)` (`corpusrun
  case: cN: volamos (host)`) and writes an `@stat` line with
  `machine=volamos snapshot=host` ("Test statistics"). With
  `AMIGA_EMULATION_COVERAGE` (the coverage configuration, "Coverage")
  every call of a configuration also gets the volume `TEST:`
  (`WORK/TAG/emu/volamos-test`, its `cov` created as in a session), and
  the coverage files the compilers write to `TEST:cov` are collected into
  the variable's directory only when the host result is accepted, never before a
  fallback to the emulator (`corpus_host_collect`). The tests keep
  their label `emulator` and time limit: every candidate may fall back.
  Its tests: `volamos` (the library, a fake volamos), `corpus_runner` and
  `corpusrun_caserun` (the selection rule, the session groups),
  `volamos_fallback_98`, `volamos_fallback_slow` and `volamos_fallback_exe`
  (the fallbacks, in the emulator; `volamos_fallback_98` also that a
  fallback collects no coverage file of the host compiles),
  `compiler_selftest_volamos_timeout_prev` (volamos' time
  limit, exit 97, through a fake volamos; skipped without volamos),
  `volamos_coverage_host` and `volamos_coverage_case` (the coverage of an
  accepted host compile of a pass and of a cell, through a fake volamos
  that runs the real one; skipped without volamos;
  `tests/corpus/volamos-coverage.cmake`).
* **Logs:** the presets `emulator`, `all` and `bug-orig` set
  `AMIGA_EMULATION_LOG=1` and `AMIGA_EMULATION_TIMEOUT_STATE=1`: every
  session writes Amiberry's log into `amiberry.log` of its working
  directory (in the build directory), and a session that runs into its
  time limit, halts or crashes leaves `timeout.txt` there (how it ended,
  the crash's record, CPU registers, whether the CPU is halted, its
  threads) with the machine's
  state (`timeout.uss`, `timeout.uae`;
  `tools/lib/amiga_emulation/amiga_emulation.h`).

### Libraries

The test program `libs/tests/libs_tests` (snitch, m68k) runs the test
programs of the libraries: `libtest` (`ldivlib`, `lmullib`; `compilerlib`
and `bb2mullib`, which have no original, in the C set only), the six
`systest*` programs and one program per RWE userlib (`libs/tests/rwe/`).
`libtest bb2mullib` (#1036) names its routines `$CA00` and `$CA01` like
lmullib's quickmult and longmult, whose original code they are, so its
blocks (`KEY [fixed #1036]`) must equal the `[orig]` blocks of
`libtest_lmullib`: `libtest_bb2mullib_orig` checks it
(`libs/tests/blocks-same.cmake`; with ldivlib's blocks
`libtest_bb2mullib_orig_broken` fails).
A program loads **one** library set like the compiler does and writes
every observation (a result, a register, a buffer) as a case; the cases
are compared with the expected data in `libs/tests/expected/NAME.txt`
([The test model](#the-test-model)). The shell variable `LIBSET` chooses
the set: `obj` is the C build of this repository, `orig` the original
(acidlibs from `BLITZ2/ACIDLIBS` of the CD, RWE libraries from the
reference build of their sources). A program cannot see both sets, so
it cannot compare the C build with itself. Selection: the snitch filters
`[sys]`, `[mathstr]`, `[runtime]`, `[system]`, `[cmd]`, `[blit]`, `[gfx]`,
`[med]`, `[libtest]`, `[rwe]`, `"libtest ldivlib"`, `"rwe riarrayslib"`, passed as
`cmake ... -DFILTER="[mathstr]" -P libs/tests/emulator.cmake` or, for
the targets below, as `LIBS_CAPTURE_FILTER`.

**Cases.** The output of a program, `captures/NAME.txt` in the run's
`test` directory, is one header line `# capture NAME 1` and one line
`KEY<TAB>VALUE` per case. The key is `ROUTINE|CHECK|VECTOR|OCC`: the
routine under test, the check text, the input of the case (`VECTOR`,
free text) and the occurrence number of that triple, counted from 1,
which makes a check that recurs with the same input unique. A TAB, `|`
and `\` in a key part are written `\t`, `\|`, `\\`, other bytes outside
`$20`-`$7E` as `\xHH`. A key holds the input of the case, never a result
or an address. The value is `$XXXXXXXX` (a number), `bytes N HEX` (up to
64 bytes; longer buffers `bytes N fnv XXXXXXXX`, the FNV-1a hash),
`"text"` or `null`, `prog` or `NAME+$OFF` (an address inside the test
program, or relative to the base of a library or buffer: an address is
never written as a number), `kept` or `lost d3 a1` ("Kept registers"),
or `not captured: REASON`. The format as the writer produces it:
`libs/tests/capture.h`; as the judge reads it:
`tools/lib/libscmp/libscmp.h`.

A test program writes cases with the macros of `libs/tests/sysload.h`
and `libs/tests/rwe/rwecmp.h` (`#define LIBS_ONE_SET` before the
include): `OBS(what, value)`, `OBSBYTES`, `OBSSTR`, `OBSPTR(what, v,
name, base)` and `OBSPTRBYTES` for addresses, `NOT_CAPTURED(what,
reason)`, `KEEPS(routine, regs)`; in the RWE programs `DO1` makes the
call and writes the kept registers and the popped stack. `check()`
stays for a condition of the program's own (a memory balance, a handle
found) that holds in every run of either set; whatever depends on the
library is an `OBS`, so there is no comparison that could pass without
looking. The summary line `NAME: N checks` counts every `OBS` and every
`kept` case once.

**Expected data**, `libs/tests/expected/NAME.txt` (one file per program,
two for `libtest`; `/libs/tests/expected/** -text diff` in
`.gitattributes`), has the same format. A key may carry a qualifier after
the occurrence number: `KEY [orig]`, `KEY [orig #N]` or `KEY [fixed #N]`.
An unqualified case is run against both sets, `[orig]` and `[orig #N]`
only against the original, `[fixed #N]` only against the C build. The order of the lines does not
matter to the judge, but the writers (`libs-accept`, `libs-update`) put
them in one order, so that a new recording or a fix changes only the
lines of its cases: the header, then the keyed cases ordered by
`ROUTINE`, `CHECK` and `VECTOR`, each compared as text (bytewise on the
escaped spelling; a part that is a prefix of the other comes first),
then by `OCC` as a number (`|2` before `|10`), with `KEY [orig]`
directly before `KEY [fixed #N]` (`KEY [orig #N]` stands alone at the
place of its key); then the block cases `BLOCK:N` by `N` as a number. A file edited by hand is put in that order with
`build/amiga/host/tools/results/results libs-sort libs/tests/expected`;
no check in the build enforces the order, the next writer restores it.
A fixed original bug is such a pair; a case that exists on one
side only is `KEY [orig]` or `KEY [fixed #N]` alone. A case of the
original that the port no longer reaches because of the fix of issue N
(a state the fix removes, so no `[fixed #N]` counterpart is possible) is
`KEY [orig #N]`: judged as `[orig]`, and `fix-scope` counts it to issue
N. A key has at most one of `[orig]` and `[orig #N]`, and `[orig #N]`
never with a `[fixed #N]` case; the issue number is decimal from 1. The judge is
`tools/results libs-compare` (`tools/results/README.md`): per program the
first differing case with both values (`NAME: KEY: expected VALUE, got
VALUE`) and up to ten more, then the cases missing from the run and the
ones it adds; a malformed or ambiguous file is named with its line.

**The operations**

| What | Command | Needs | Writes |
|---|---|---|---|
| test the C build | `ctest --preset all -R '^libs_emulator$'` (label `emulator`, in `all`) | Amiberry | nothing |
| test the original | `ctest --preset originals -R libs_emulator_originals` (label `originals`) | Amiberry, the CD, the RWE reference build (`rwe_refbuild`) | nothing |
| record (from the original) | `cmake --build --preset amiga --target libs-capture` | as the line above | `libs/tests/expected/` |
| update (from the port) | `cmake --build --preset amiga --target libs-update` | Amiberry | the `[fixed #N]` cases of `libs/tests/expected/` |
| either on another machine | the same with `-DLIBS_MACHINE=NAME` | as above | `libs/tests/expected-NAME/` |
| fix scope | `cmake --build --preset amiga --target fix-scope` | git | nothing |

`libs_emulator` and `libs_emulator_originals` only compare: they run the
programs with their `LIBSET`, then `results libs-compare --set obj|orig`.
A changed expected file selects both (`tools/testinfo/rules.txt`). A
failure names the program and the key (`libtest_ldivlib: |routine
count||1: expected $00000002, got $00000000`). The output of the whole run
stays in the work directory, for diffing: the port's in
`build/amiga/libs/tests/libs_emulator/test/captures/NAME.txt` (the
original's in `libs_emulator_originals/`; the program's log is
`test/libs_tests.txt` next to `captures/`), compared with
`diff -u libs/tests/expected/NAME.txt` against it. The case of a long
buffer holds only its hash; the bytes are written by a run in which the
AmigaDOS variable `LIBS_CAP_DUMP` is set to the full key of the case (with
its occurrence number) or to `BLOCK:N`, to `captures/NAME.dump`. Set it
for one test through the environment, for example
`LIBS_CAP_DUMP=BLOCK:294 ctest --preset all -R '^libs_emulator$'`, or
with `emulator.cmake -DCAP_DUMP=KEY`; the run prints the path and the
first 40 lines of the dump and fails if there is none, so do not set the
variable for a whole run of the libs tests. The program dumps a plain
case itself; a block, and an observation inside a block, are dumped
after the run from the program's `NAME.bin` (`results libs-dump`, below).

**Record** (`libs-capture`) runs `libs_tests` twice at the same time (own work
directories and sessions; it needs two free slots to run side by side) with `LIBSET=orig`,
the second time with `LIBS_PAD=4104` (the program allocates that many
bytes first, which shifts the heap and the slots), and
`results libs-accept` writes the expected data only if both runs are
identical. Otherwise nothing is written and the report says
`test not deterministic: NAME` with the differing cases (`NAME: KEY: run
1 VALUE, run 2 VALUE`); the runs stay in
`build/amiga/libs/tests/libs-capture/run1` and `run2`. It also refuses a
program whose original loses a stated register (a `lost` case). A key
that has a `[fixed #N]` case keeps that case, and the original's value
becomes its `[orig]` case; a key with only an `[orig]` or `[orig #N]`
case keeps that qualifier. Such a case whose key the run lacks is
removed and reported. The file is written in the order of
"Expected data". The cache variable `LIBS_CAPTURE_FILTER`
limits the run to a snitch filter (`cmake --preset amiga
"-DLIBS_CAPTURE_FILTER=rwe riarrayslib"`, set it empty again
afterwards; an environment variable of that name has no effect and is
refused by the target, whose comment shows the active filter); the other programs' files stay as they are. Use a tag
filter (`[blit]`) or the full name of a test case, no `*`: the filter is
a quoted argument of the AmigaDOS script, where `*` is the escape
character (`"systest_blit*"` matches nothing, and nothing is written).
The result is reviewed with `git diff libs/tests/expected` and committed
with the change of the scenario. Two identical runs prove the
independence from the memory layout only: date, time and emulator
timing are not varied, so a value that depends on them and happens
to agree twice is not found; `libs_emulator_originals` on another day
is the detector.

**Update** (`libs-update`, no CD) runs the C build once and rewrites the
value of every `[fixed #N]` case. To turn an unqualified case into a pair
after a fix, name it: `cmake --preset amiga "-DLIBS_UPDATE_FIX=KEY#N"`
(several separated by `;`; a cache variable, an environment variable
`LIBS_UPDATE_FIX` has no effect and is refused; the target's comment shows
the active filter), then the target; KEY is the key as written
in the file, N the issue. The case becomes `KEY [orig]` (the old value)
and `KEY [fixed #N]` (the port's value), or `KEY [orig #N]` alone if
the port's run lacks the key; a `KEY [orig]` alone that the port's run
lacks becomes `KEY [orig #N]` the same way. Nothing else changes but the
order of "Expected data"; a fix whose port value equals the expected
value, or whose key is qualified otherwise, is refused. The run's output
stays in `build/amiga/libs/tests/libs-update/run/test/captures/`.
`-DLIBS_UPDATE_NEW=N` (an issue; it needs `LIBS_CAPTURE_FILTER`) writes
the expected data of a program of the filter that has none: every case
of the port's run becomes `KEY [fixed #N]` (`results libs-update --new`;
the data of a machine on which the original does not run, "Another
machine"); a program that has expected data is updated as above.

**A fixed original bug** is therefore two cases in the expected data,
written by `libs-update` with `LIBS_UPDATE_FIX` in the commit of the fix
and reviewed with `git diff`. **No scenario dodging:** a fix does not
change the inputs or the steps of a scenario so that it no longer meets
the bug (spec `testing/expected-results`). **A fix changes only its own
cases:** the target `fix-scope` compares `libs/tests/expected` (and the
expected data of the other machines, every `libs/tests/expected-NAME` of
the base or the checkout) and the bug-orig tests (`tests/bug-orig`, each projected onto cases: one per
section of `ID.expect` and `ID.orig`, `[fixed #N]` with the header
`; @fixed-orig #N`; `tools/lib/bugorigcmp`) of the checkout with its merge
base with `main` (`-DFIX_SCOPE_BASE=BRANCH` for another base) and
reports, with the key, every case added, changed or removed that is not
a `[fixed #N]` or `[orig #N]` case of an issue named in a `Fixes #N`
line of the branch's commits, or its paired `[orig]` case (an `[orig]`
case that becomes `[orig #N]` with its value is no change; a bug-orig
fix: the
header added and `ID.expect` changed; tests of new open bugs are
reported as added cases and reviewed). A
reported case is no error by itself: it is reviewed and named in the
commit with its reason, or gets its own issue and `[fixed #M]` case. The
agent of a fix runs the check and names its result in the report; the
coordinator runs it again before the merge (`tools/results/README.md`,
"fix-scope").

**Kept registers.** The register rule (`docs/libs/deviations.md`,
"Register preservation"; Mark Sibly's LIBSDEV documentation): a
user-level statement keeps a4, a5, a6 and a7, a function also a3 (a
string function leaves a3 at the end of its result); nothing else,
except the registers of an exception, an entry whose known callers need
more (EventWindow a1, EMouseY a0 and the upper word of d0, ...). Internal
tokens the compiler calls, init and finit, nullsubs and error checks keep
their contracts. The program loads marker values before each call and
writes one case per call, `kept` or `lost d3 a1`, for the registers the
routine must keep (a4 and a5 are always added; `d0u` is the upper word of
d0): `KEEPS_STATEMENT(routine, extra)`, `KEEPS_FUNCTION(routine, extra)`
and `KEEPS_STRFUNCTION(routine, extra)` state the rule of the kind plus
`extra`, the registers of the exception (`none`, `a0|a1`, `a0|d0u`), and
`KEEPS(routine, regs)` the whole contract of any other routine
(`d2-d7|a0|a6`, today the intersection of what the original keeps in all
calls of the scenario). A register the original keeps and the rule does
not require is not checked. A stated register that shows `lost` fails
the run with the key, and a recording refuses it; a result in a stated
register (the a3 of `Peek.s`) is exempted for the call with `DONTCARE`.
The summary at the end of `test/libs_tests.txt` lists, as information,
the calls, the mask kept in all of them as a `KEEPS(...)` line, and the
stated set, and marks a routine that returns a result in a4 or a5
(`DONTCARE`). A routine called without a stated set fails once. The
checks of the rule have their test with broken input in
`libs_keeps_wrong` (a function that loses a6 and a word function that
changes the upper word of d0 it states fail, a statement that changes d1
and a0 passes). **Accepted limit:** a register of a contract that the
original keeps in some calls only is not in the set and not compared.

**`not captured`.** A part that cannot be reproduced has a case
`NOT_CAPTURED(what, "REASON")`; the judge skips it on both sides, so the
reason is text for the reader (the 39 DMACONR reads of the F00 phase of
`ciatrklib`: the original writes into the hardware, the C build into a
RAM copy). A value that differs from run to run is made deterministic
first (a fixed seed; `riencryptlib` answers the token of `vallib`'s `Rnd`
with a stub).

**Block programs.** `systest_med` (3.57 million observations),
`rwe_ridisasmlib` (3.06 million) and the two `libtest` programs would be
hundreds of MB as text, or random numbers nobody can read. Between
`OBS_BLOCKS(1)` and `OBS_BLOCKS(0)` every 4096 observations are one case
`BLOCK:N<TAB>COUNT XXXXXXXX first=KEY`, with the FNV-1a hash of the lines
they would have been. The program does not format them: it writes each
observation raw to `captures/NAME.bin` (the records:
`tools/lib/libscmp/libscmp.h`) and, in `NAME.txt`, the line
`BLOCK:N<TAB>COUNT in NAME.bin` where the block case belongs; `results`
makes the block cases from `NAME.bin` when it reads the run (a missing,
cut off or otherwise broken `NAME.bin` fails the compare with the file
and the offset). A differing block is reported with its number and its
range of observations (`rwe_ridisasmlib: BLOCK:294 (observations
1200129..1204224): expected ..., got ...`), and its observations are
written at once to `captures/NAME.block-N.obs` (the first three blocks
of a program; the report shows their first lines). Given another run's
captures with its `NAME.bin` (`results libs-compare --other DIR`, for
example the original's run against the port's), the report names the
first observation of the block in which the two runs differ; a recording
does so for its two runs. `LIBS_CAP_DUMP=BLOCK:N` (or the key of an
observation in a block) writes the dump from `NAME.bin` after the run
(`results libs-dump`). The `NAME.bin` files, about 300 MB per run, are
deleted when the test or the recording passed and kept when it failed;
the environment variable `LIBS_KEEP_BIN` (or `-DKEEP_BIN=ON` of
`emulator.cmake`) keeps them. Limits: a fix inside such a program
changes a block hash nobody can review, and two fixes in one block share
one pair and one issue number; a change that adds or removes an
observation shifts the number of every later block (in a plain program,
the occurrence numbers within a key). A `lost` observation inside a
block is refused by a recording like a `lost` case, named with its key
and block. The two large programs take about
26 and 30 s of the emulator run on an idle machine (the whole
`libs_emulator` about 80 s); its limit is the cache variable
`LIBS_TESTS_TIMEOUT` (default 900 s, `-DLIBS_TESTS_TIMEOUT=N` for a slower
machine; the ctest time limit adds 300 s and the queue wait), that of the
small tests below `LIBS_SELFTEST_TIMEOUT` (60 s).

**Another machine** (`emulator.cmake` `-DMACHINE=NAME`, `-DUAE=KEY=VALUE;...`:
`amiga_run --machine`, `--set`): the libs tests run on the a1200 by
default; a library's path for an older Kickstart runs in a test of its
own with `MACHINE` (and its own expected data `libs/tests/expected-NAME/`
where its cases differ from the default machine's). The machines and
the configuration changes `libs_tests` needs on each are listed once,
in `libs/tests/CMakeLists.txt` (`libs_machines`, `libs_uae_NAME`); the
tests of a machine and the targets take them from there. `libs_tests` is linked with libnix20 (Kickstart
2.0 or newer, not the a500) and needs about 8.5 MB, 7.5 MB of it in one
block: more than a 68000 machine has ("not enough memory available" on
the a500-204 and the a600), so on the a500-204 it runs with
`UAE=cpu_type=68020;cpu_model=68020;cpu_24bit_addressing=false;z3mem_size=32`
(a 68020 with 32 MB Zorro III fast memory, Kickstart 2.04 unchanged).
`libs_emulator_machine` runs `libtest ldivlib` there against the expected
data. `libs_emulator_riwbspritelib_a500_204` runs `rwe riwbspritelib`
there, the library's path below graphics.library V39 (#1151), the C
build only (the original crashes there), against its own expected data
`libs/tests/expected-a500-204/rwe_riwbspritelib.txt`: every case
`[fixed #1151]`.

The cache variable `LIBS_MACHINE` (one of `libs_machines`; empty: the
a1200) makes `libs-capture` and `libs-update` run on that machine, with
its configuration changes, and write its expected data
`libs/tests/expected-NAME/` in place of `libs/tests/expected/`; every
other option (`LIBS_CAPTURE_FILTER`, `LIBS_UPDATE_FIX`) works as on the
a1200. The target refuses a name that is not in the list, and an
environment variable `LIBS_MACHINE` (or `LIBS_UPDATE_NEW`), which would
have no effect. Set it empty again afterwards.
The data of a program whose original does not run on the machine is
made from the port with `LIBS_UPDATE_NEW`, for example the a500-204's:

```
cmake --preset amiga -DLIBS_MACHINE=a500-204 "-DLIBS_CAPTURE_FILTER=rwe riwbspritelib" -DLIBS_UPDATE_NEW=1151
cmake --build --preset amiga --target libs-update
cmake --preset amiga -DLIBS_MACHINE= -DLIBS_CAPTURE_FILTER= -DLIBS_UPDATE_NEW=
```

Once the file exists, `libs-update` with `LIBS_MACHINE` (and without
`LIBS_UPDATE_NEW`) rewrites its `[fixed #N]` cases from the port like
those of the a1200, and `fix-scope` checks every `expected-NAME/` like
`libs/tests/expected/`.

**The checks have tests with broken input** (no CD): `libs_compare_*` and
`libs_accept_*` (host: the judge on fake files: a changed value, a
missing and an added case, a changed block, the qualifiers, a regressed
`[fixed #N]`, a run that is not deterministic, a `lost` case, a block
place without its `NAME.bin`), `libscmp_bin` (the raw block file from
memory: every record formatted, the merge, a truncated record, an
unknown type, a bad length, places and blocks that do not fit, the
dump, the first differing observation, `lost` inside a block),
`libs_dump_*`, `libs_capture_format` (the case writer; block mode gives
the lines and hashes of the text path), `libs_qutofl` (floatquicklib's qutofl: its
direct conversion against a model of the original's way through mathffp
for the chosen Quick values that take every branch of both (D-059), that
model against the original's recorded `quicktofloat` cases; under a second), `libs_capture_target` (the
record and update targets with a fake emulator run; on another machine
a name not in the list, `LIBS_UPDATE_NEW` without a filter, not a number
or for a record), `libs_update_new_wrong` (`--new 0`), `fix_scope_*` (the
fix-scope check; `fix_scope_target` also on the data of another machine:
a changed, an added and a removed case), `libs_emulator_wrong` (an emulator run whose output has
a changed case fails with that key), `libs_emulator_lost` (a datalib
whose thunks change d2: `lost d2`, the run fails),
`libs_emulator_machine_unknown` and `libs_emulator_machine_uae` (a
machine the emulation does not know, refused by `amiga_run` before a
session; a configuration change without `KEY=`), `libs_keeps_wrong`
(a wrong `KEEPS` statement, a lost register of the rule) and `libs_mem_wrong` (the check "all memory
back", the task's own AllocMem/FreeMem balance of `rwe/rwemem.h`: a
block not freed, a foreign block freed, no allocation seen; and the marks of
`rwe_mem_mark()` that the "old one freed" checks of `systest_runtime` use). The test programs of the original's bugs
(`libs/tests/bugorig.c`) run the C build only and judge the expected
behaviour, like the other bug-orig tests ("bug-orig tests").

`rwe_residents_cd`: the residents `blitzres` writes have the contents
(`blitzres dump`: types, macros, constants without the unused node
bytes) of those blitz2 2.10 of the CD and blitz2-c save with Create
Resident of the same constants as Blitz source (`blitzres source`,
one corpusrun pass with `run=off` and tedstub `resident=`;
`libs/userlibs/rwe/residents.cmake`; skipped without the CD).

### Extensions of blitz2

`blitz2_ID__CASE` (`tests/blitz2/`): the tests of blitz2's own behaviour,
among them the extensions of blitz2 (`docs/blitz2/extensions.md`). They
are tests of the BASIC test model ([Tests that judge
themselves](#tests-that-judge-themselves)), `ID.test.bas` with an optional
`ID.test.toml`, label `emulator` (the cells with the original compiler:
`_originals`, label `originals`). A test of an extension of the port,
where the original refuses or does something else, sets `extension = N`
and declares what the original does as deviations of `compiler=orig195`
([Fixed tests](#fixed-tests)): `asm-short-*` (#1075, the size `.s` of the
branches), `frac-string` (#1064), `literal-stray` and `literal-stray-expr`
(#1018, the original stops with "Token Not Found"), `debug-on` and `debug-off`
(#1226, `#__debug`: "Constant Not Found"); `quick-arith-long`
has `fixed-orig = 1178`.

The tests of the library file (#1368, OpenSpec change
`acidlibs-on-demand`: blitz2 reads the code of `blitz2:acidlibs` when a
compile uses it, checks the file's size and date, and RELOAD ALL LIBS
reloads it) change the file between the start and a compile with
command lines of tedstub (`cli=` in `jobline`, "Command lines between
the jobs" above) and judge the results of the jobs: `libfile-renamed`
(Rename: "Library file not found: blitz2:acidlibs", renamed back it
compiles), `libfile-resized` (Join with eight zero bytes and Copy over
it: "Library file changed"; RELOAD ALL LIBS, `menu=reload|8`, then it
compiles), `libfile-truncated` (a data source cuts 4096 bytes off:
"changed"), `libfile-redated` (SetDate: "changed"; RELOAD ALL LIBS, then
it compiles) and `libfile-readfail` (the compiler through inject, whose
`readfail=acidlibs/1+1` fails the first Read of the second open of the
file, the first read of the driver's compile: "Library file not
readable"). The original (blitz2 1.95) reads the whole file at its start
and compiles throughout: its cell has `compile == ok` as declared
deviations. Out of memory at the read has no test (no memory eater;
`openspec/changes/archive/2026-12-13-acidlibs-on-demand/reports/access-sites.md`).
`helptext-file` asks for the help text of `NPrint` (tedstub's `help=`,
"Help texts between the jobs" above) with the file as loaded (from the
file), renamed away and with another date (none: the editor shows the
name alone), renamed back and after RELOAD ALL LIBS (from the file
again); the original keeps the texts in its list (`list` as declared
deviations). `helptext-readfail` runs the compiler through inject
(`readfail=acidlibs/1+2`: the first Read of the third open of the file,
the help call's read of the header, fails): none. TED-C's side of it is
the `ted_ab` script `36-help-libfile` ("TED A/B").

The tests of the operand-only type system (OpenSpec change
`type-system-rework`, spec `compiler/expression-types`, issue #1235, an
extension of the port) are `expr-tsr-*`: one test per requirement of the
delta, with the values of its scenarios (`expr-tsr-destination`,
`-whole-width`, `-quick48`, `-float`, `-float-top`, `-const-whole`,
`-const-point`, `-deftype`, `-div-whole`, `-div-exception`,
`-div-beside-quick`, `-conv-whole`, `-conv-quick`, `-data`, `-bitop`,
`-bitop-float`, `-shift`, `-shift-count`, `-shift-top`, `-shift-float`,
`-shift-point`, `-print`, `-intrinsic`, `-intrinsic-checked`, `-compare`,
`-fold`, `-mod`, `-div0-trap`, `-div0-checked`, `-div0-const`, `-order`,
`-quick-whole`, `-array-index`, `-const-bitshift`). They set
`extension = 1235` and declare the original's values (blitz2 1.95) as the
deviations of `compiler=orig195`; where the original and the port agree
the test has no key and no deviation. `expr-tsr-const-point` also holds the
two value changes of the CD's sources (`CHECKS.BB2:40`, `WBSNAKE.BB2:45`).
The bugs the rework fixes keep the fix workflow:
`tests/bug-orig/compiler/compiler-point-whole-div` (#1231,
`fixed-orig = 1231`) and `tests/blitz2/select-case-exact` (#1238,
`fixed-orig = 1238`).
The type warnings are judged on the console of `blitz2-compiler`
(`tests/blitz2/compiler-cli`, the cases `warn_*` and `typewarn_*`; the
editor shows none, `warn-types`), not by `expr-tsr-*`. A test on which the original agrees
(`literal-strings`, `literal-include`, `stop-off`) has the same
assertions in both cells, without a key. Where a test judges the printed
output (`output`) or the compile result (`compile`) it is the expectation of the correct
behaviour, not the original's: a fix (of an original bug or of the
port) that changes what such a test shows changes its `ID.test.toml` in
the same commit and names the issue (`#N` in the commit message), like
a [fixed test](#fixed-tests); the program is not edited to avoid the
difference.

The tests of the values of folded constants (OpenSpec change
`constant-fold-pass-values`, spec `compiler/expression-types`, "Constant
expressions") are `const-fold-values*`, each beside the variable form of
its source, split by the cause of a deviation from the original (blitz2
1.95): `const-fold-values` (the cells the original gives alike, so no cell
deviates; the guard `-1.3*l`), `-operand-types` (#1235), `-quick-decimal`
(#1250), `-point-literals` (the fold's decimal values, #1292,
`fixed-orig`), `-compare` (#1293), `-quick-class` (#1289, open),
`-no-value`, `-fallback`, `-long-literal` and `-pi` (values the pass has no
exact decimal value for, or the fallback in FFP: the port only where the
original refuses the source). The values are those the Kickstart ROM's
mathffp gives: the compiler's fallback calls the loaded mathffp, so every
compile of these sources, in the emulator and under volamos, uses the ROM's
library or the port's `mathffp.library` ([The FFP reference
data](#the-ffp-reference-data)); a host compile that used volamos' built-in
mathffp would give other bits (`f=0.1*3*10` in a fallback fold). The data
sources of `const-eval-errors` (`first-*`, `div0-*`) assert the message and
line of "Division by Zero" and of the error it is the first of, by the
moment the error is reported (when the operator is built for a divisor of
whole constants, else at the end of the expression); `div0-point-exact`,
`-quick`, `-mod` and `-sum` are the divisor that is 0 exactly but not in
FFP, which the original compiles. `expr-limits` has the nesting of the
typing pass: the case `nesting_64` (64 levels compile) and the data source
`nesting65` (one level beyond: "Expression too Complex").

The tests of the intrinsics (`intrinsic-*.test.bas`, the library
functions blitz2 compiles inline, `openspec/specs/compiler/intrinsics`)
check the compiled code as well
as the value: the program counts the JSR instructions (`$4EB9`, the form
of every library call) between two labels around the statement
(`jsrs{?a,?b}`, the routine in each test) and checks the count, so the
source says which cases call the library and which do not. Each runs
without and with runtime error checking (the axis `runtime-errors`); a
count that differs between the two is `rv{OFF,ON}`, and the program tells
the cells apart by the debugger's `trap #1` (`$4E41`) in front of a
statement (`runerrs{?a,?b}` in the batch init). So does
`array-index-code.test.bas`. The self test
`blitz2_selftest_intrinsic_selftest_wrong` (`tests/blitz2/selftest/`, a
check of no call for `Int` of a Float) must come out FAILED with the
check in the report (its ctest `PASS_REGULAR_EXPRESSION`: the check
`int_f_calls`, expected 0, actual 1).

`tests/blitz2/literal-include.inc`, the include of `literal-include`, is
tokenised by the build like TED does (`tedsrc tok`) into the test data
(`@TESTDATA@`) and staged as `CORPUS:src/literal-include.inc` by the
test's `files`.

### Tests of AB3 mode

AB3 mode is suspended until it is taken up again: `tests/ab3`, the
programs `blitz2-ab3` and `tedstub-ab3` and the other tests that need
them (`corpus_cd_ab3`, `corpus_cd_ab3_prev`, `basictest_macros_tokens_ab3`,
the host test `blitz2_ab3date`, the case c of `corpusrun_bundle`) are
configured only with `-DBLITZ2_AB3=ON`; what this section describes runs
only then, without a guarantee that it builds. The BB2-mode cases of
`tests/ab3` have their tests without it: the type warnings and the
`*_bb2` errors in `tests/blitz2/compiler-cli` (`blitz2-compiler`), the
model's BB2-mode tests in `tests/blitz2` (`ptr-word-assign`,
`string-backslash`, `dcb-backslash`, `proc-name-fast`). The host tests
of AmiBlitz3's file formats (`xtra_ab3`, `ab3args`, `tokenizer`, `bbsrc
ab3`, testreg's cells) stay registered.

The run-output cases of blitz2-ab3's AB3 mode are tests of the BASIC test
model in `tests/ab3/model/` (change `ab3-test-model`; registered by
`tests/ab3/CMakeLists.txt` with the prefix `ab3_`, the expression matrix's
in `exprmatrix/`). The directory's `tests.toml` gives every test two cells:
`compiler = "ab3"` (blitz2-ab3 of the build from the command line, `-s
DRIVER -e EXE`, the side port, label `emulator`; its cells of default
settings share the bundles) and `compiler = "amiblitz3"` (AmiBlitz3
v3.14.0's compiler, the side `oracle`, one session per case test), both
with `runtime-errors = "on"`: the command line without `-r`, as
`ab3_cli`; a test that needs `-r` sets `runtime-errors = "off"` (or an
axis of both values). The runner stages the `Blitz3:` tree of `cli.cmake`
(the BigLibs, `all.res`, the test library in `UserLibs/`) in the cell's
volume and assigns it again before every AmiBlitz3 compile; AmiBlitz3
runs without its debugger (no `Defaultdbug`), so a test with a cell of
`amiblitz3` has no `!ExpectError` (refused): a runtime error is observed
by the query `requester`, AmiBlitz3's "not checked" is its deviation.
`compile` of such a cell is `ok` if the executable exists, else
`error LINE MESSAGE` from the compiler's error line.

**Representative subsets of long tests.** Some long emulator test groups
run a representative subset, not everything, by the user's guideline "tests
cover the code paths, not every combination" (a coarse spread of the normal
cases and the important special cases, chosen so that the code paths under
test are covered; round `test-runtime`, decision of 2026-12-05). Each has a
checked-in list whose header says how it was chosen, a cache option
(default `OFF`) that restores the full set, and the checks of
`cmake/test-subset.cmake` (a key that names nothing or is listed twice stops
the configuration; tests `test_subset_*`):

| group | subset | full set |
|---|---|---|
| `ab3_bb2_equivalence`, `ab3_bb2_equivalence_runerr`: the sources compiled by blitz2 and blitz2-ab3 and compared (only with `-DBLITZ2_AB3=ON`) | `tests/ab3/equivalence-subset.txt`: 247 of 808 sources (a cover of the functions both compilers enter, of the library tokens the sources use, and the special cases: every family of the bug-orig and expression matrix drivers, the refused cells, which are compile errors) | `-DAB3_EQUIVALENCE_FULL=ON` |
| `ted_ab`, `ted_ab_originals`: the scripts `29-cmp-t02..t13`, one script with another program each | `tests/ted-ab/subset-skip.txt` names the 8 left out (pass key `skip=`, like `filter=`; an exact name in `TED_AB_FILTER` runs it all the same); 4 stay: `t03_str`, `t06_flow`, `t07_pre`, `t11_math` | `-DTED_AB_FULL=ON` |
| `corpus_cd_ab3`, `corpus_cd_ab3_prev`: the CD's sources compiled by blitz2-ab3 (`corpus_cd` and `corpus_cd_prev`, blitz2, stay complete) (only with `-DBLITZ2_AB3=ON`) | `tests/corpus/cd-ab3-subset.txt`: 70 of 724 sources (pass key `only=`: the table to compare with is cut to them; a cover of the functions, two compiled sources per directory of the CD, the 11 kinds of error, the rows with a note) | `-DCORPUS_CD_AB3_FULL=ON` |

A list is chosen with the coverage build (`amiga-cov`, [Coverage](#coverage)):
every source of the full set compiled alone (`AMIGA_EMULATION_COVERAGE`,
one `corpusrun pass` run per source and pass), the functions each enters,
and a greedy cover; the lists' headers give the numbers. After a change of a
compiler the subsets stay valid as long as the compilers enter the same
functions: run the full set to check them, and once in a while redo the
choice.

**Warnings and the return code.** The warnings blitz2-ab3 prints for a
compile, and the return code with them (5 after a warning), are judged
with the queries `compile.warnings`, `compile.warnings.K` and
`compile.rc` ([Assertions](#assertions)): a test of `tests/ab3/model/`
(`warn-datafrac`: the line of the test source, the name, the text, `count`
and `rc == 5`, the values of the run as checks) with
`exclude = ["compiler=amiblitz3"]`, as AmiBlitz3's warnings have another
form. The cases that need `-w` or `-werr` (`datafrac_off`,
`datafrac_werr`), `-r` with `SAME` (`datafrac_r`) or the compile errors
stay in `ab3_cli`: the model has no run setting for the warning sets.

**AmiBlitz3's differences.** Where AmiBlitz3 gives another value, the test
declares it in `[deviations."compiler=amiblitz3"]` with the key `variant`:
the name (in backticks in the first column) of the row of
`docs/ab3/variant.md` that records the difference. Such a deviation needs
no `fixed-orig` and gives no label `bug-orig`; a deviation of the
`amiblitz3` cells without `variant`, `variant` elsewhere and a name that
is no row are refused when the build registers the tests. A case
AmiBlitz3 does not compile is a test of its own (`compile = "contains
..."` with `"end.case"`, `"end.run"` and `rc` `not exists`), so the other
cases still run there. A case that was never asked of AmiBlitz3 (BB2
mode) excludes its cell (`exclude = ["compiler=amiblitz3"]`).

**Writing an AB3 test.**
* Group the cases by the compiler state: `OPTIMIZE`, `SYNTAX` and the
  header hold for the whole driver, so a file holds the cases of one
  state (`proc-opt4.test.bas`); a case whose names are its subject (a
  label, a macro or a procedure named `FAST`), a case that asserts the
  output, one with a header and one AmiBlitz3 does not compile get a file
  of their own. The plain cases without a state of their own stand in
  `plain.test.bas`. The case name is the old `ab3_cli` case name.
* Values are checks (`!CheckEq`, `!CheckStrEq` of a `Str$` built line,
  `!CheckQEq`, `!CheckFltNear`); a case whose subject is printing (the
  escapes of strings, `Print`'s form of a Quick or Float) keeps its
  `NPrint` lines and asserts `output` verbatim. A check argument holds
  no comma (`Chr$(44)`), and no character literal of a byte from `$80`
  (AmiBlitz3: "Syntax error!"): assign it first.
* Procedures and macros of a shared file carry the prefix of their case
  where two clash; a value a procedure computed goes out through a
  shared variable, `SHARED` in upper case (mixed case is "Garbage at End
  of Line" in AB3 mode on both compilers); a `FAST` Statement passes a
  Long, never a string (both refuse strings there), and no check stands
  between two of its calls (a check overwrites its locals on the stack).
  `SHARED` of the main program stands in the batch init.
* `@@` joins lines: testpp joins a check macro continued with `@@` and
  writes it on one line; a case whose subject is `@@` keeps it in its own
  statements (AmiBlitz3 joins in `NPrint`'s list, not in the braces of a
  call).
* The header: the leading comment block with a `; KEY = VALUE` line
  (`; XTRA` … `; /XTRA`) is written first in the driver, where both
  compilers read it.
* Data behind `.label` stands behind the case that reads it: AmiBlitz3's
  `Restore` of a label above it reads nothing. A statement behind a label
  on the same line starts with a token (`.zgo Let a=1`).

### Corpus

The corpus (`tests/corpus/`): `corpus` (71 test programs
without runtime error checking), `corpus_runerr` (135 with), `corpus_req`
(3 with blocking requesters, behind the lock `reqclosetest`),
`corpus_serial` / `corpus_serial_runerr` (a program that talks over the
emulated serial port to a peer on the host; the bytes it sends over the
serial port are compared as well). Every pass is two ctest tests that
compile the same sources in several configurations and run the programs
(the port's compiler as `tedstub-c`, the original's through `tedstub`,
"The prev build"):

* `NAME` (`corpus`, `corpus_runerr`, ...; in `emulator` and `all`):
  clib (blitz2-c with the C libraries of the build) and, with a prev
  build, prev (executable equal to clib's, "The prev build"). No test
  of the original: it runs every program without the CD. The files the
  programs load (the sounds of `t110_audio`, the modules of
  `t111_tracker` and `t112_med`) are generated by the build from text
  descriptions `tests/corpus/data/NAME.spec` (`mktestdata`, the format
  in `tools/lib/mktestdata/mktestdata.h`) and staged by `corpus` and
  `corpus_runerr` as `CORPUS:data/NAME`, the same files for every
  configuration; configuring fails on a `CORPUS:data/NAME` in a source
  without its description and on a description no source names
  (`tests/corpus/check-data.cmake`, tests `corpus_data_broken_source`,
  `corpus_data_broken_spec`, `corpus_data_ok`). A changed description
  changes the programs' output: record them again (with the CD). No
  pass of `all` stages `blitz2:defaultdbug`: the programs are
  executables (CREATE EXECUTABLE), and an executable never contains the
  debugger module, also not with runtime error checking (it links
  `runerrlib` and `rundebuglib`; only COMPILE/RUN from the editor hands
  the module to `dhandlerlib`), so the passes with runtime error checking
  (`corpus_runerr`, `corpus_req`, `corpus_serial_runerr`) run the same
  with and without the CD.
* `NAME_originals` (`corpus_originals`, `corpus_runerr_originals`, ...;
  label `originals`, only in `ctest --preset originals`): ref (original
  blitz2 2.10 = `BLITZ2/BLITZ2` of the CD, libraries of the CD) and port
  (blitz2-c with the libraries of the CD: executable equal to ref's) and
  orig-clib (the original blitz2 2.10 with the acidlibs and deflibs of this
  build: are the C libraries compatible with the original compiler?); the
  serial passes judge ref's serial bytes against committed files
  (`expect/corpus_serial/` and `expect/corpus_serial_runerr/`, a host test
  checks that they stay equal: ref sends the same with and without runtime
  error checking). Skipped without the CD. This is where the
  original stays a reference of behaviour; a fix that makes the port
  differ makes the program's file a pair of cases (below).

The output of every configuration must be the committed expected data
`tests/corpus/expect/PASS/NAME.out` (what the program writes, with the
`rc=N` line behind it; one directory per pass, because some programs
write something else with runtime error checking) and, for the serial
tests, `NAME.serial` (the bytes sent over the serial port), byte by byte
(`expect_dir=` of `corpusrun pass`,
[`tests/corpus/runner`](corpus/runner/README.md); the judge is
`tools/lib/corpusexpect`). Each file is one case of the test model, key
`PASS|NAME|OBS|1` (`OBS` out, serial). Where original and port agree
the file is unqualified; a fix of an original bug that changes a
program's output makes it the **pair** `NAME.orig.out` (the original's
output) and `NAME.fixed-N.out` (the port's after the fix of issue N),
likewise for `.serial`. Each configuration is judged against the file
that applies to it:

| Configuration | Judged against |
|---|---|
| clib, prev (`NAME`) | `NAME.out` or `NAME.fixed-N.out` |
| ref (`NAME_originals`) | `NAME.out` or `NAME.orig.out` |
| port, orig-clib (`NAME_originals`) | `NAME.out`, or either file of the pair: the report says which matched, `output as expected (matched [fixed #6])` |

port and orig-clib mix an original and a ported part (whether a fix
shows depends on the bug), so they accept either file; a port that slips
back to the original's output fails in clib, a changed original in ref.
Against the original only outputs and errors count, not executables
(spec `testing/original-comparisons`): `port` (the configuration
`exeinfo`) is judged by its output like the others, and its executable is
compared with ref's for information: a different one is reported
(`exe differs (informational: HASH, HASH)`, the first 12 digits of each
SHA-256) and does not fail, a missing one (the port does not compile what
the original does) fails. So a change that only touches the code (an
optimization) needs no file and no issue here. The comparison with the
previous commit stays byte-exact: `prev` (`exe:clib`) must write the
executable `clib` writes, a change is named in `PREV_INTENDED`. A
difference names the configuration, the file and the first differing line.
A file of another form (a `NAME.exe`, `NAME.orig.exe` or
`NAME.fixed-N.exe` is an unknown observation: a stale file is refused), an
unqualified file beside a qualified one, two `fixed` files, a pair of
equal files, one file of a pair without the other, and a missing file
fail the pass before any session (exit status 2, with the file names).

A program has one fix pair at most, so a mixed configuration in which an
unfixed bug of one part meets a fix in the other (port: the CD's library
without the fix of #200, the compiler with the fix of #1216) can write an
output that neither file describes. Such a combination is listed in
`CORPUS_UNJUDGED` (`tests/corpus/CMakeLists.txt`), one entry
`PASS:CONFIG:NAME|REASON` (`corpus_runerr_originals:port:t01_int|...`):
the pass does not judge that program in that configuration, the report
says `not judged` and gives the reason, and the program's other
configurations are judged as before. An entry that names no pass fails the
configure step, one that names no configuration or program of the pass
fails the pass before any session (exit status 2), and one whose program
is as expected again is `STALE` and fails the pass, as a stale
`PREV_INTENDED` entry does.

The files are written by two targets, never by a test, and reviewed with
`git diff tests/corpus/expect`:

```
cmake --build --preset amiga --target corpus-expect-record   # from the original; needs Amiberry and the CD
cmake --build --preset amiga --target corpus-expect-update   # from the port; needs Amiberry (and the CD)
```

* `corpus-expect-record` (`tests/corpus/record.cmake`) runs every pass's
  ref twice (`corpusrun pass --observe ref`, the second with a Stack
  16384 bytes larger: another memory layout) and accepts a program only
  if both runs agree (`results corpus-accept`); otherwise it reports
  `test not deterministic: PASS:NAME` with the first differing line and
  leaves the program's files as they are (the target fails). It writes
  `NAME.out` / `NAME.serial`, or the `[orig]` file where the program has a
  pair (the `[fixed #N]` file stays); it writes no executable.
  `-DCORPUS_RECORD_FILTER=PASS` or `PASS:NAME`
  (several separated by `,`) limits it; the others are not touched.
  The proof of determinism is limited to the memory layout.
* `corpus-expect-update` (`tests/corpus/update.cmake`) writes from the
  port: clib's outputs (`corpusrun pass --update-expect clib`), a new
  program's files, a `[fixed #N]` file rewritten; a changed unqualified
  file is refused with the program's name and the first differing line,
  unless `-DCORPUS_UPDATE_FIX=PASS:NAME#N` (several separated by `,`)
  names it: then it becomes the pair, `NAME.orig.out` with the old
  content and `NAME.fixed-N.out` with the port's. It writes no
  executable. On an unchanged tree it leaves every file as it is.

A fix that changes a corpus output names the program in
`CORPUS_UPDATE_FIX`, runs the update, and commits the pair with its
`Fixes #N` line (never the program, to avoid the difference); fix-scope
(`tests/corpus/expect`, each file a case) then sees only its own cases.
With a prev build the configuration prev still gives the old output: the
commit names the program in `PREV_INTENDED` (`corpus:NAME`,
`corpus_runerr:NAME`, ...). The checks have tests with broken input: the
malformed forms without the emulator (`corpus_expect_malformed_*`: both
files, two `fixed`, an unknown qualifier, an equal pair, a lone file, a
missing file, a `.exe` file alone or as a pair),
`corpus_expect_fixed_regressed`
(clib gives the `[orig]` output), in the `originals` preset
`corpus_originals_orig_changed` (ref differs from the `[orig]` file, port
matches the `[fixed #1]` one), `corpus_originals_exe_differs` (port's
executable differs from ref's, the output is as expected: passes with the
difference reported) and `corpus_originals_exe_differs_output` (the same
with a wrong expected output: fails), all on the program
`t01_int` with expected directories made in the build directory; the
targets' scripts in `corpus_record_target` (fake runs: a program not
deterministic, a pair, a filter, a failed run) and `corpus_update_fix`
(refused without FIX, the pair with it). The logic is tested by
`corpusexpect` (`tools/tests`) and `corpus_runner`.

`corpus_cd`: all 724 sources of the CD compiled with blitz2-c (like bb2's
bb2corpus: `.xtra` of the sources, assigns to CD directories, directory
of the relative INCLUDEs) and compared with `tests/data/blitz2-cd.tsv`
(result, error line and message; size and hash with masked trap blocks
are the original's executable, reference data: another executable of a
source that compiles is reported, `executable differs (informational)`,
and does not fail; host tests `cdrun_compare` for the comparison and
`cdtable` for the table update: a different result, error line or message
fails, another executable alone does not). `corpus_cd_ab3` (blitz2-ab3) and
`corpus_cd_ab3_prev` compile 70 representative sources of the 724
(`tests/corpus/cd-ab3-subset.txt`, "Representative subsets of long tests"
in "Tests of AB3 mode"); `corpus_cd` and `corpus_cd_prev` stay complete. The
table is generated by the original blitz2 2.10:

```
cmake --build --preset amiga --target blitz2-cd-reference   # about 35 s
```

A row whose note begins with an issue number (`#940: … (2.10: error 383)`)
is a note row: it holds the port's compile result for an intended
deviation (`docs/blitz2/deviations.md`, kind F: an error the original does
not give, another error line, a source the port refuses), and the note
names the reference's result: `(2.10: error LINE)` where the original
compiler refused the source at line LINE (the result and line fields of
its error row), or its masked hash `(2.10: HEX)` where the original
compiled a source the port refuses. A row gives that result when it is an
error row at that line, whatever its message. A port that compiles a
source to another executable (an optimization) needs no note, no issue and
no row change; an older hash note on a source the port still compiles is
obsolete (`blitz2-cd-update` drops it). Both targets write
the table through `results cd-update` and `results cd-reference`
([`tools/results`](../tools/results/README.md)) and keep the note rows:

```
cmake --build --preset amiga --target blitz2-cd-update      # from the port's result, about 35 s
```

`blitz2-cd-update` rewrites the table from the port's run (after a fix
changed a compile result): a row with the reference's compile result keeps
the reference's size and hash (the report counts the rows with another
executable), a note row keeps its note, and loses it where the port's
result is the reference's again. A row whose compile result changed
without a note is written and reported (`changed without a note`); add
`#NNN: … (2.10: HEX)` or `#NNN: … (2.10: error LINE)` by hand, with the
old result the report names. `blitz2-cd-reference` writes the original's result and
leaves the note rows as they are; a note that names another result than
the original's is an error (stale note) and nothing is written, and so is
a note row without a well formed `(2.10: …)` part. On an unchanged tree both leave the table byte for
byte as it is. `blitz2_cd_reference` (label `originals`) checks the
committed table that way without writing it: the run of the original,
`results cd-reference` into the build directory, and the result must be
the committed table byte for byte.

### The expression matrix

The expression matrix (OpenSpec change `expression-type-matrix`, spec
`testing/expression-matrix`; the generator
[`tools/exprmatrix`](../tools/exprmatrix/README.md)) tests the type rules
of `docs/blitz2/expression-types.md` cell by cell: a cell is a context
(a Byte, Word, Long, Quick or Float destination, a Long, Word, Quick or
Float parameter, `If`, the first or a later array index, `Print`), an
operator, the operand kinds in order (five variables, four constants,
a string) and a value set (A: inside every range with a positive
fraction, B: negative and beyond the Word and Quick ranges); every cell
is one line of a generated test that checks its value under its key.
The description `tests/corpus/tests-exprmatrix/matrix.txt` makes 40,561
cells. Each was measured with 2.10, 1.95, the port with the CD's and with
its C libraries and AmiBlitz3 v3.14.0; the expected value comes from the
model of `tools/lib/exprmatrix/model.c` (the original's rules and the
rules with the fixes, each rule naming its entry in the user's
decisions), the measured values it does not compute (a Float power, the
original's `If` on a Float, AmiBlitz3's values where they differ) from
`tests/corpus/tests-exprmatrix/measured.tsv`.

**The classes.** A cell is looked at once (index cells twice: unchecked,
only where every compiler reads an element of the array, and with runtime
error checking, where a cell outside the array is the runtime error
"Array Subscript out of Range"). Where the original, the expected value
and the port agree the cell is an **agreement** cell (a recorded rule or
the exact result gives the value) or a **baseline** cell: no recorded
rule covers it (an overflow, a bit operator or shift with a Quick or
Float, `MOD` with negative or fractional operands, `^`), so the
original's measured value is kept as a regression check - a fix changes
these cells only where it is meant to, and after the fix the expected
values are regenerated; it is not a decision that the value is right. A
cell whose value an issue's fix changes is **fixed-N** (the port gives
the expected value) or **open-N** (the port still gives the original's);
**noncompile** cells are refused by the originals and the port.

**The tests**, all written by the generator as tests of the BASIC test
model ([Tests that judge themselves](#tests-that-judge-themselves); the
form of the lines: [`tools/exprmatrix`](../tools/exprmatrix/README.md),
"The committed tests"): one case `cells` per source that checks each
cell with a check named by the cell's key, so a failure names the same
key as `left-out.txt`, `measured.tsv` and the classify tables; a
`Print` source prints its cells and the test judges the whole output.

* the agreement, baseline and fixed cells,
  `tests/bug-orig/exprmatrix/CTX-SET[-u|-c]-agree|base|fixN-NN.test.bas`
  (one source of one context, value set, mode and class, at most
  `cells-per-source` cells, 2000: every group is one source): ctest
  `corpus_exprmatrix_ID__cells` (the port with the C libraries, `all`)
  and `corpus_exprmatrix_ID__cells_originals` (the port with the CD's
  libraries, 2.10 with the CD's and with the C libraries, `originals`;
  `tests/bug-orig/exprmatrix/tests.toml`); a fixed source has
  `fixed-orig = N` and the original's values as its deviations; the
  checked index sources (`-c`) run with runtime error checking (a cell
  outside the array is the runtime error, caught by `SetErr`, the check
  sees -1);
* the bug-orig tests of the open cells,
  `tests/bug-orig/compiler/compiler-expr-ISSUES-CTX-SET[-u|-c]-NN.test.bas`,
  whose header names `BUG(orig) (#N)` and the cells, the original's
  values (1.95) their deviations; they come out REPRODUCED until the
  fix, whose commit adds `fixed-orig = N` ([Fixed tests](#fixed-tests);
  the generator writes it when the port's rules have the fix). A test of
  cells that need two fixes (`compiler-expr-1178-1189-...`) fails
  between the two fixes - after the first the port neither reproduces
  1.95 nor meets the expectation -, which is no regression; its header
  says so, and the commit of the second fix marks it fixed;
* the refused cells as data sources of `basic-compile`
  (`ID.test/NAME.bas`, one representative per operator and operand
  classes, each with its error and line asserted): one regression test
  per operator for the cells the originals and the port refuse
  (`tests/bug-orig/regression/compiler-expr-refused-OP`), one bug-orig
  test per issue set for the cells a fix refuses
  (`compiler-expr-N-refused`, the original's compile `== ok` its
  deviation);
* the AmiBlitz3 tests of the agreement and fixed sources and of the
  rework's cells with another value (`compiler-expr-1235-*`, row
  `tsr_matrix`), each without
  runtime error checking (`tests/ab3/model/exprmatrix/ID.test.bas`,
  ctest `ab3_ID__cells` and the oracle's `ab3_ID__cells_oracle`): the
  case `cells` of the corpus test without the cells AmiBlitz3 refuses
  (and the `If` cells on a folded Float constant, where AmiBlitz3's d1
  depends on the line before), `runtime-errors = "off"` (`-r`); its
  checks have the values of blitz2-ab3 in AB3 mode (the port's compiler
  with AmiBlitz3's libraries), AmiBlitz3's measured values are the
  deviations of its cells where they differ, with their `variant` row of
  `docs/ab3/variant.md`.

**Bundles.** The case tests of the side port of the agreement, baseline,
fixed and open sources share emulator sessions in the bundles of their
registration (`corpus_exprmatrix_bundle_N`, `bug_orig_bundle_N`;
[Bundle tests](#bundle-tests)); the `Print` sources (a whole-program
assertion) and the tests of refused cells (data sources) run alone. The
side originals runs unbundled, the cells of a test in one session.

**Left out** (`tests/corpus/tests-exprmatrix/left-out.txt`, with the
reason): cells without an expected value (a question to the user: a
power whose operands a fix changes, so that its value is not measured),
`If` cells on a Float whose original value is what d1 holds and depends
on the libraries (#1187), cells where the port differs, the named cells
with no value to compare (a power the model does not know whose
conversion is not the one before the rework) and the cells where only
2.10 with the C libraries differs (their floor `Mod`, #1197).

**Named cells** (`tests/corpus/tests-exprmatrix/named-cells.tsv`): the
cells whose value the rules of the OpenSpec change `type-system-rework`
(`EM_RULES_TSR`) change against the port's before it, with both values;
the only matrix cells the rework changes.
The matrix tests of #1235 (the rework's issue, an extension of the port:
`extension = 1235`, 1.95's values as the deviations; the classes of the
cells the rework changes, one issue for all of them): the cells with
another value `compiler-expr-1235-CTX-SET[-u|-c]-NN` (the original's value
is the deviation), the cells that compile after the change
`compiler-expr-1235-CTX-SET-now[-u|-c]-NN` (the source is refused by the
original, the compile error is the deviation), the cells refused after it
`compiler-expr-1235-refused` (data sources); a named cell is in no other
test of the matrix, one with no value to compare is in `left-out.txt`. The
forms of the change's spec scenarios are the `expr-tsr-*` tests of
[Extensions of blitz2](#extensions-of-blitz2); the fixed cases of the
earlier fixes stay as
`tests/bug-orig/compiler/compiler-operand-order[-print]` and
`compiler-compare-compound-left` (#1183), whose values are those of the
rework's rules.

**Updating.** The generated files are committed;
`cmake --build --preset amiga --target expr-matrix-update` writes them
from the description and `measured.tsv` (after a change of the
description, the model or a fix's rules; review with `git diff`), and
the host test `exprmatrix_committed` fails when a committed file is not
the generator's (`exprmatrix_committed_broken`: an edited configuration, an
edited data source and an extra file are named). The original's values
are the model's, written as the deviations: nothing is recorded
(`bug-orig-record` has no test of the matrix). A new
measurement goes through `exprmatrix classify`: `-m` writes
`measured.tsv`, `-q` the questions file (one question per class of
cells no recorded rule covers, with example cells, for the user; not
committed).

### Site examples

The website shows Blitz Basic programs in fenced ` ```blitzbasic ` blocks
(`site/src/content`, and the introductions and command descriptions of the
library pages in `site/data`). `tests/site-examples/` compiles every one
of them with blitz2-c and runs those that can be run. The manifest
`tests/site-examples/examples.txt` lists **every block once**, by its file
and its number in the file (`NAME MODE FILE#N [rwe=LIB...] [REASON]`,
[`siteexamples`](../tools/siteexamples/README.md)):

* `run`: compiled and run in the emulator (the launcher `reqtrap`
  answers requesters), the output with the `rc=N` line compared with
  `tests/site-examples/expect/GROUP/NAME.out`.
* `compile`: compiled only; the REASON says why it is not run (it opens
  a screen or a window, waits for input, needs a file, a device, a
  library or a display the test machine does not have, installs an
  interrupt, is a fragment that needs the program around it, or its
  output varies or depends on the system). There is no other way to leave
  an example out: a block of the site without an entry, an entry without
  a block (the example changed its number or went away) and a block
  listed twice fail the build step that writes the sources
  (`siteexamples extract`) and the host test `site_examples_manifest`,
  which also prints the counts (`siteexamples: N examples, R run, C
  compiled only`).
* `rwe=LIB`: the RWE userlibs the example needs (`libs/userlibs/rwe/LIB.c`).
  Examples of one variant of those libraries (`rwe-1999`, `rwe-1999-eval`,
  `rwe-1999-ahi`: `libs/userlibs/rwe/CMakeLists.txt`) form a group of their
  own: its pass uses the variant's acidlibs and deflibs, the userlibs in
  `blitz2:userlibs/rwe` and a token list that has their commands; the
  other examples are the group `default`.

The build step tokenises the sources like TED (`tedsrc tok`) and the
passes run them, one emulator session each: `site_examples_run` and
`site_examples_compile` (and `_rwe_1999`, `_rwe_1999_eval`,
`_rwe_1999_ahi` for the groups that have examples of the kind), label
`emulator`, no CD needed. The run passes are a corpus pass with
`expect_dir=` (clib; with a prev build also prev, whose executables must
equal clib's; not for the groups with userlibs); the compile passes use
the runner's `run=off` with `must_compile=on` (`corpusrun pass`: a source
the compiler refuses fails the pass, the report names the error and its
line), one configuration is enough. The expected files are written by
`cmake --build --preset amiga --target site-examples-expect-update` (the
port's output; a changed output is refused by the runner, a new example
gets its file; review with `git diff tests/site-examples/expect`), never
by a test. An example whose output varies from run to run
(`Rnd`, the date, addresses, the system) is `compile`.

Checks with deliberately broken input: `siteexamples_tool` and
`siteexamples` (host: a block without an entry, an entry without a block,
a block listed twice, an unclosed fence, malformed manifest lines),
`site_examples_run_broken` (a run example with a wrong expected file must
fail with the first line that differs), `site_examples_compile_broken` (a
source that does not compile must fail a compile pass), `corpus_runner`
(the key `must_compile`).

### Examples

The example programs of the release (`examples/`, change `first-release`,
design D12) are text sources; the build tokenises them as TED saves them
(`tedsrc tok`, `build/amiga/examples/NAME.bb2`). `tests/examples/` runs
them in two corpus passes (label `emulator`, no CD needed), each a
session that compiles every example with blitz2-c and the C libraries
(CREATE EXECUTABLE with runtime error checking on, the editor's default)
and runs it through `reqtrap`: `examples_a1200` on the default machine
and `examples_a500` on a 68000 A500 with Kickstart 1.3, OCS and 512 KB
chip plus 512 KB slow memory. Both judge the output with its `rc=N` line
against the same files `tests/examples/expect/NAME.out` (`expect_dir=`;
with a prev build the configuration prev must write the same
executables). A requester (a runtime error) or a crash fails the pass. The
A500 pass leaves out `hello`: its input comes from a file, and the job
script of Kickstart 1.x cannot redirect the input (`input=` is refused
there: the `Execute` of 1.3 takes a `<` for a parameter, and the job
does not start).

The programs get their input and arguments from the pass keys `input=`
and `args=` (`tests/corpus/runner/corpus.h`): `hello` reads its answers
from `data/hello.in` (each line as long as `Edit$` and `Edit` read: from
a file AmigaDOS `Read` does not stop at the end of a line), `mydir` lists
the staged `data/mydir`, `textview` shows `data/text.txt` and saves it to
`RAM:`, `wavegen` prints what its loop finder found for every waveform
and saves the guitar sound as 8SVX; the interactive examples get the
number of seconds after which they end by themselves (`EXAMPLE_ARGS` in
`tests/examples/CMakeLists.txt`). The last source, `showfile.bas` (a
test helper, not shipped), prints the two files: the text line by line,
the 8SVX file chunk by chunk with its VHDR (one-shot and repeat lengths)
and the sum of the BODY bytes.

The expected files are written by
`cmake --build --preset amiga --target examples-expect-update` (the A1200
pass, from the port; review with `git diff tests/examples/expect`), never
by a test. Check with deliberately broken input: `examples_broken` runs
`strings` against an expected file with one line changed and must fail
naming that line.

### TED A/B

`tests/ted-ab/`: the scripts `tests/ted-ab/scripts/*.drv` played with
`teddrive` against TED in the combinations R5 (original TED + blitz2
2.10) and Cc (the port's `ted`, the compiler linked in, started as
`blitz2:blitz2`); every run is checked against the
expectations of the script, and the runs of a script are compared
(result, requesters, screen dumps, files). The requesters are compared as teddrive logged them
when it first saw their window (title and gadget labels), without the
file requester's lines (gadgets with id 0): the requester adds one per
directory entry while it reads the directory, so their number at that
moment depends on the timing (#1021). The list is compared instead as
teddrive logs it at `wait freq`, once the requester is idle (`files TITLE
"LINE" ...` in the report). Two tests:

* `ted_ab` (label `emulator`, preset `all`): Cc with the port's
  libraries (`libs=` of the pass file; Pc on top with the prev build),
  the corpus programs and `defaults.xtra` from the clib run of `corpus`
  (fixture, "Fixtures and the run directory" above). Needs no CD: without it the scripts that read it (`@source
  K`, `@expect cd`) are left out and listed as `NOCD` in the report;
* `ted_ab_originals` (label `originals`): the two combinations
  (`-DTED_AB_COMBOS=R5,Cc`, the reference first) with the CD's libraries
  and the ref run of `corpus_originals` (fixture); needs the CD and the
  reference build of `ted.s`. Against the original only results count
  (`exe_info=1` in its pass file): the executable of the port's compiler
  (`Cc`) that differs from the corpus' (`@expect corpus`), and such
  a file in the pair `R5-Cc`, is reported
  (`informational`) and does not fail; `R5` (the original's
  compiler), every other file, the dumps and the return codes stay strict,
  and so does `ted_ab` (`all`: the port against the port). Tests:
  the cases `exe_info` of `ted_ab_tedab` (`tests/ted-ab/host`).

Selection: `-DTED_AB_FILTER=02-*,29-cmp-*` (the eight `29-cmp-*` scripts of
`tests/ted-ab/subset-skip.txt` stay out, "Representative subsets of long
tests" in "Tests of AB3 mode": name one exactly, or `-DTED_AB_FULL=ON`),
sessions at the same time
`-DTED_AB_PARALLEL=N` (default 5, as far as emulator slots are free);
reports in `build/<preset>/tests/ted-ab/ted_ab.txt` and
`ted_ab_originals.txt`, about 13 minutes for the two combinations.
`-DTED_AB_TIMEOUT=SEC` (default 120) limits a session in wall-clock
time; on a host under load the emulator runs several times slower, and
the limit can hit a script that is still running. A run the limit cuts
off while its log was written within the last 10 s goes again once, in a
session of its own, and the session is reported as slow (`tedab run:
... slow session`, `== session sNNN slow` in the report, `verdict=slow`
in its `@stat` line; #1022); a run whose log stood still, or that is cut
off a second time, is a `TIMEOUT`.
A run that hits #340 (the original TED's `a0toname` splits the file name
by a register of the caller: a layout lottery; teddrive then fails the
wait at once, with `(#340: ...)` in its result) goes again in a new
session, up to 8 sessions in all; so does a run the session's limit cuts
off when an earlier run of that session hit #340 (`tedab_340_cut_again`),
not a `TIMEOUT`.
Known bugs (`; @known REASON` in the script) are not run and are listed
as KNOWN in the report; an exact name in the filter runs them anyway.
A script changes the files of the session with `cli "COMMAND"` (a
command line run as a shell runs it while TED waits, its return code in
teddrive's log, not 0 fails): `36-help-libfile` copies `blitz2:` into the
run's `work/`, assigns `blitz2:` there and renames `acidlibs` in that
copy (the combination's own directory stays as it is for the scripts
after it; the session script assigns `blitz2:` again for every run).
`ted_ab_lint` checks the scripts without the emulator; a script with
`@expect corpus` or `@xtra norunerr` in a pass without a corpus run
(`corpus_out=-`) is a problem (`ted_ab_lint_corpus_dash`, with its twin
`ted_ab_lint_corpus_dash_ok`), and a reader whose corpus run is missing
ends with exit status 2 and names `BB2C_TEST_RUN`
(`ted_ab_fixture_missing`, `ted_ab_fixture_missing_env`). The runner is
`tedab run` (`tedab lint` for the lint; the screen dumps by hand with
`tedab info|text|cmp`):
[`tests/ted-ab/runner/README.md`](ted-ab/runner/README.md).

**A fixed TED bug** (`; @fixed-orig #NNN PAIR...` in the script, NNN the
issue of the bug): once TED-C no longer shows a bug of the original TED,
the runs of the original and of TED-C differ. The commit that fixes the
bug adds the line to the scripts that show it, naming the pairs that now
differ, as the report names them (`R5-Cc`, `Cc-Pc`;
`R5-Cc` is judged where both combinations run, `ted_ab_originals`).
A named pair must differ: FIXED, in the report
`R5<->Cc: FIXED #NNN (differs)` with the differences below it. A named
pair that is the same is BROKEN (the fix does not show, or it was undone:
the directive is stale) and fails the test. The pairs not named are
compared as before: they must be the same. One line per issue, a pair
at most once, and both combinations of a named pair must run (`@combos`);
`ted_ab_lint` refuses anything else. Example
(`tests/ted-ab/lint/fixed/fixed-sample.drv`, checked by
`ted_ab_lint_fixed`; `ted_ab_lint_fixed_wrong` checks scripts broken on
purpose):

```
; Round trip of t08_tokquirk after a fix of TED bug #123 (the issue number
; of the example): the original (R5) and TED-C under blitz2-c (Cc) now
; differ, so the pair R5-Cc must differ.
; @source T t08_tokquirk
; @roundtrip
; @fixed-orig #123 R5-Cc
timeout 10
wait req "OKEE DOKEE"
gad 1
wait screen
dump start
menu 0 2
wait freq "Name to save file as"
freq ok
wait screen
dump saved
menu 0 9
wait exit
```

### The debugger

`tests/debugger/` (label `emulator`; change `debugger-c-port`, design
D8): the debugger module `blitz2:defaultdbug` (`programs/defaultdbug/`)
with the port's TED on the A1200 machine. `session.cmake` stages
`Blitz2:` (the port's `blitz2`, `ted`, `acidlibs`, `deflibs` and the built
`defaultdbug`) and the tokenised program (`tests/debugger/NAME.bas`,
`tedsrc tok`), starts `teddrive` with `Blitz2:blitz2 TEST:NAME.bb2` and
plays `scripts/NAME.drv`; the test passes when teddrive's result is `OK`.
TED brings the Workbench screen to the front while a program runs, so the
module's window opens there: the scripts address it by its title with
teddrive's `win`, `wgad`, `wstr`, `wkey`, `wclose`, `wsize`, `wmouse` and
`wtitle`, and read what it shows with `dbgtext` (the window's text model,
`programs/defaultdbug/src/dbgmodel.h`, in `Window->UserData`; with a text,
teddrive waits until a row holds it). COMPILE AND RUN is sent with
`expectfail menu 4 0`: TED's requester EXECUTING is not idle while the
program runs.

* `debugger_flow`: the line after a `Stop` with its context, `<<` and
  `>>` with "AT END OF BUFFER" at both ends, STP into a subroutine and to
  the second statement of a line, EVL, EXC and "Can't Create in Direct
  Mode", SKP, OVR over a `Return` and a `For` loop, a taller window, the
  help in the title, RUN into the runtime error, the close gadget;
* `debugger_trace`: BRK on an endless loop, TRC, BRK, Esc;
* `debugger_end`: "End of Program", the close gadget, and the same
  program run again (the editor keeps the module loaded and `dhandlerlib`
  starts it anew: it must not keep the state of the run before);
* `debugger_include`: a `Stop` in an included file: the `Include` line
  with "(in an included file)".

Each has a twin `NAME_broken`: the lines of the script with `; @twin
"TEXT"` get TEXT as their text and a time limit of 5 s, so their
`dbgtext` must fail ("no row with this text") soon. On a failure teddrive's rescue presses the window's close
gadget first, which ends the program. `DEBUGGER_TIMEOUT` (default 300)
limits a session.

On Kickstart 1.3 (the a500 machine) `teddrive` does not run: `ks13.cmake`
stages `Blitz2:` and the program as `session.cmake` does and plays steps
of `memdrv` (`tests/memory/memdrv.c`, [Release checks](#release-checks))
instead, `DEBUGGER_KS13_TIMEOUT` (default 500) per session:

* `debugger_trace_ks13`: TRC on the endless loop of `trace.bas`: the
  window grows once from the gadget row and stays inside its screen
  while the program is traced (`memdrv`'s step `onscreen`, ten seconds;
  #1387: Kickstart 1.3 carries out `SizeWindow` later, and the module
  asked for the missing height again at every traced line, until the
  window reached far past the bottom of the screen), shows the traced
  line, and its close gadget ends the program;
* its twin `debugger_trace_ks13_broken`: the lowest bottom edge allowed is
  30 pixels, so `onscreen` must fail ("the window is outside its screen").

The release checks cover the module on Kickstart 1.3 too
(`release_start_a500`: `memdrv`'s step `dbgtext` at the runtime error).

### The launcher tests

`tests/blitz2/program-start/` tests `blitz2`, the launcher the user starts,
as the spec `editor/program-start` says: it runs `Blitz2:ted` (the editor
with the compiler), or `Blitz2:blitz2-compiler` for an argument line whose
first argument begins with `-`, in a process of its own, from the CLI and
from the Workbench. `ctest -R blitz2_program_start` (label `emulator`): one
session per machine, `blitz2_program_start_a500` (68000, Kickstart 1.3) and
`blitz2_program_start_a1200` (Kickstart 3.1), and a twin with broken input
per case, `blitz2_program_start_broken_CASE` (on the A1200: the check must
fail, `PASS_REGULAR_EXPRESSION` names the failing line). The script is
`program-start.cmake` (its head comment lists the cases and their twins); it
writes the session script in the syntax of AmigaDOS 1.3 (the redirection
right behind the command name, the return code by `rcput`), so that one
script runs on both machines, and compares the file `TEST:out/CASE.txt` of
every case with `CASE.expect` (`results match`).

| Case | What it checks | Twin |
|---|---|---|
| `cli-file` | `Blitz2:blitz2 FILE` from the CLI with `Stack 30000`: the version requester (`OKEE DOKEE`), the file in the editor (the screen title `File: ...`), the program run from the editor (COMPILER/COMPILE & RUN) has a stack of 30000 bytes (`tc_SPUpper - tc_SPLower`, `startcli.bas`), `blitz2` returns only after PROJECT/QUIT (`command running: yes` before, then `command returned rc=0`) | another file is started |
| `wb-project` | the Workbench way with a project icon whose default tool is `Blitz2:blitz2` (icon stack 8000): the editor opens with the project, the program run from it has the stack of `Blitz2:blitz2.info` (20000), the launcher replies the message when the editor ends | `Blitz2:blitz2.info` says 30000 |
| `wb-tool` | the Workbench way from the icon of `blitz2` itself: the editor opens without a file | a project is started |
| `ted-missing` | `Blitz2:ted` missing: `blitz2: cannot load Blitz2:ted` on the console, return code 20 | `Blitz2:ted` is there, `blitz2 -h` |
| `compiler-missing` | `Blitz2:blitz2-compiler` missing, `blitz2 -h`: the same for it | the compiler is there |
| `compiler-line` | `Blitz2:blitz2 -s ok.bb2 -e RAM:..`: no editor, console output and return code as `blitz2-compiler`'s, the same executable byte for byte | `blitz2-compiler` compiles another source |
| `compiler-error` | the same with a syntax error: `syntax.bas:12: Syntax Error`, return code 10, no executable | the source without the error |

The editor is driven by `launchdrive` (`launchdrive.c`, linked with libnix13
like `reqtrap`; usage in its head comment, `launchdrive -h`): it starts the
program the way the CLI does (`launchdrive [-stack BYTES] SCRIPT LOG COMMAND
ARGS`: `LoadSeg` and a call in its own process, d0/a0 = the line, the stack
size at 4(sp), `cli_Module` set, as `run13` of `reqtrap`) or the way the
Workbench does (`-wbtool SCRIPT LOG TOOL`, `-wbproject SCRIPT LOG PROJECT`:
the default tool of `PROJECT.info`, a process of its own made with
`CreateProc` with the stack of the icon, a `WBStartup` message with the tool
and the project, put into the process's port at once; the driver waits for
the reply). A second process plays the script against the program's windows
with synthetic IntuiMessages as `teddrive` does (`click LABEL`, `menu M I`,
`waitfile`, `file`, `title`, `running`, `wait screen|idle|exit`), but with
only what Kickstart 1.3 has (`teddrive` needs Kickstart 2.0). Every result is
a line of the log, without times, so that the log is compared with an
expectation; a failing step logs `FAIL step N` and a rescue ends the program.
The icons and the program sources are made in the build (`mktestdata` from
`*.info.spec`, `tedsrc tok` from `start*.bas`).

### Reference build of the RWE sources

`rwe_refbuild` (fixture `rwe_refbuild`, about 20 s; `corpusrun cd`,
[`tests/corpus/runner/README.md`](corpus/runner/README.md), with
`source=` lines over the staging directory, `RWE_REFBUILD_PARALLEL`,
`RWE_REFBUILD_TIMEOUT`; table
`build/<preset>/libs/userlibs/rwe/refbuild.tsv`) compiles the source of
every `RWE_LIBS` entry and fails if one does not compile.
It does not start the emulator again while nothing changed: after a
successful run, `corpusrun cd` (`cache=` of the pass) writes a record of the
digest of its inputs (the staging directory with the sources, the
residents and `LIBNUMS.BB`, the CD's `blitz2` and libraries, the pass
file, the `corpusrun` executable with `amiga_emulation` and its templates)
and the hashes of its outputs to
`build/<preset>/libs/userlibs/rwe/refwork/inputs.sha256`; the next
run with the same digest and all outputs unchanged ends at once
("no emulator run"). Anything missing or different means a full run
(host test `cdrun_cache`). `CDRUN_FORCE=1 ctest …` runs it anyway, e.g.
after changing the ROM, the hardfiles or Amiberry, which the digest
does not cover.

`rwe_refbuild_NAME`: the result equals the CD binary byte for byte, for
every entry of stage A (not for those in `RWE_REFBUILD_NEWER`, whose
reference is a newer binary); `rwe_refbuild_selftest` takes the dry
entry `RWE_REFBUILD_SELFTEST` (REFERENCE `refbuild`) through the
declaration comparison. These tests have the label `originals`; the
tests of other presets that need the reference build (the declarations
of a `refbuild` entry, `libs_emulator_originals`, the bug-orig tests of
such a library) require the fixture, and ctest starts a fixture's setup even
for a test outside the label filter.

### The benchmark

`perf` (labels `perf` and `emulator`, `ctest --preset perf`;
`tests/perf/`, spec `testing/performance-budgets`) measures what each
command of the C libraries costs in 68000 cycles and fails when one is
slower than its budget. Only the preset `perf` runs it. It is one test per
program (`perf_bmath`, `perf_bstr`, ...), each in an emulator session of its
own; the preset runs them side by side (`jobs` 8), about 15 s in all. The
cycle values do not depend on the host's load or on what else runs
("Speed" below), so the tests need no `RUN_SERIAL`.

* **The programs:** `tests/perf/bench/*.bas`, one per area (`bmath`,
  `bstr`, `bgfx`, `binput`, `bmisc`, `bdisp`, `bmod`, `bproc`, `brec`, `bbblit`, `bstc`, `banim`, `bfns`, `bchunky`, `bmapshapes`, `bsnow`, `bzone`, `bcmp`, `bcompilerlib`, `bq48`, `bexpr`, `bfx`, `bbomb`, `bcopfx`, `btrk`, `blist`, `bpoly`), tokenised by
  `tedsrc tok` like the corpus. In Blitz mode each runs one
  `For i=1 To N ... Next` loop per command (`N` = 2000 for most) and times
  it with a 32-bit counter of the two CIA-B timers: timer A counts the E
  clock over its full range (latch `$FFFF`, continuous) as the low word,
  timer B counts timer A's underflows as the high word. The E clock is
  the CPU clock divided by 10 (500 PAL frames measure 7105076 units,
  142101.5 cycles per frame against 142102), so one unit is 10 CPU cycles
  (0.005 cycles per call at `N` = 2000). The subroutine `tod` of each
  program reads the counter: timer B (high byte, then low byte), timer A
  (high byte, low byte, high byte again; the low byte read again if the
  high byte changed), timer B again; it reads anew if timer B changed in
  between or timer A is within 8 ticks of its underflow (where timer B
  may take the underflow a tick before or after timer A reloads). Both
  timers count down, so the reading is -1 minus the 32-bit value; the
  time of a loop is the difference of two readings, a Long taken modulo
  2^32, which is right across the counter's wrap as long as the loop
  takes less than 2^31 units (21 billion cycles, 50 minutes of the A500);
  a larger value would print as a negative number, which `results perf`
  refuses. Back in Amiga mode it prints one line per loop,
  `TEST T N PER` (`T` units, `PER` calls per iteration or `frame`). Its
  first loop, `empty`, costs 126 to 130 cycles per iteration; that is
  subtracted, so a value includes the call and argument code the compiler
  generates, and for blits the wait for the blitter. `emptylong` (the
  empty loop again, 150000 iterations) must come out at 0. `bmod.vblmod`
  is the empty loop while PlayModule plays: its value is the cycles per
  PAL frame (142102 cycles) the interrupt takes. In `bmod` the `empty` loop is
  the very loop the module plays under (the subroutine `lp`, 147350
  iterations, run after a `VWait` while it plays), so the value does not move
  with the code layout of the libraries. The settle pattern (#1257): after `BLITZ` the OS's
  vertical-blank handling runs a start-up transient (every frame costs 70 to
  300 cycles more for the first 25 to 110 frames, a length that differs
  between snapshots), which inflated the baseline when `empty` was the first
  loop and moved the value by 5 to 12 %. `bmod` therefore waits 300 frames
  (`VWait 300`) after the timer set-up, measures `empty` last (after the final
  `StopModule`, with no module playing: a playing module slows the loop by
  0.23 %) and prints it first, and has the guard line `settle` (a loop right
  after the wait, printed per frame: 0 while the transient is over, 70 to 300
  if it still runs; budget 5): a longer transient fails the test instead of
  shifting the level. The count 147350 is the middle of a plateau of the
  counts that give the same number of interrupts in the window (147150 to
  147550; at 150000 a loop sits on a step of 30 to 80 cycles). The values
  of fresh snapshots now spread by less than 2.5 (tolerance 8). The other
  programs still have `empty` first.
  `bproc` has the string procedure loops (a Statement and a Function with a
  string parameter and a local string, and a Statement whose local string
  grows: memlib's locfree) in a program of their own: every call
  allocates the local string with exec's AllocMem and frees it again, and
  AllocMem and FreeMem walk a free list whose shape is the history of the
  program's allocations, so in `bstr` they moved by up to 2 % whenever a loop
  was added there (and differed by 375 cycles between a session of the program
  alone and the session of all programs). Its targets are measured the same
  way, in a session of its own (the pass `perf_bproc.pass`, tag `orig`), not
  in `perf-original`'s one session; keep its setup as it is. `brec` is the
  same for a recursion: a Statement with a string parameter that calls itself
  from depth 20 down to 0, 21 calls per iteration, the value per call; its
  target too comes from its own pass (`perf_brec.pass`, tag `orig`).
  `bbblit` measures every command of an RWE userlib (`bb_blitlib`: the
  per-frame blits and the set-up commands). Its header line `; @rwe NAME...`
  names the libraries, as in a bug-orig test ("A bug of an RWE userlib"):
  the program is tokenised with a token list of blitz2-c, the libraries'
  variant and the named libraries; `clib` gets the variant's acidlibs and
  deflibs and the C build in `blitz2:userlibs/rwe/`, `orig` the CD's
  libraries and the library's reference. Such a program is not in
  `perf.pass`; its targets come from its own pass (`perf_bbblit.pass`,
  tag `orig`) after the reference build (`ctest -R rwe_refbuild`).
  `bmulbb2` measures `LMulBB2` and `QMulBB2` (bb2mullib, #1036) with the
  inputs of `bmath.lmul` and `bmath.qmul`. Its header line `; @port-only`
  marks a program that calls commands only the port has: it is tokenised
  with the token list of this build's compiler and libraries and is not in
  `perf.pass` (`perf-original` could not compile it); the targets of its
  loops are the original's equivalent loops, here the operator `*` of
  `bmath.lmul` and `bmath.qmul`, as `budgets.txt` says.
  `bstc` measures the S404 decruncher of `ristcdecrunchlib` (shared with
  `ristonecrackerlib`) on real data: one `STCDecrunch` of ancient's
  `test_C1.pack410` (152089 bytes of text) per loop, and the call on a
  file of one byte. A header line `; @file DEST|PATH` gives a program a
  file, `CORPUS:DEST` in the session (`@ANCIENT@` in PATH: the files of
  ancient that `cmake/fetch-originals.cmake` fetches, `@CD@` the CD's
  directory `archive/cd/ultimate-blitz-basic-2.1`); without the file
  the program is left out (configure says so).
  `banim` measures `RINextAnimFrame` of `rianimlib`, the per-frame call of
  a game: an ANIM5 of the CD (`BUI9/SHED/IFF/INTRO.ANIM`, 320 x 256 x 3,
  its frames 3 to 14 a hundred times) and an ANIM7 the program builds in
  memory (320 x 256 x 5, long data, 2400 longs per frame); the value is
  the cycles per frame. Its loop `nextframe` is `NextFrame` of acidlibs'
  `animlib` on the same INTRO.ANIM (`LoadAnim` in Amiga mode, `InitAnim` on
  a 320 x 256 x 3 bitmap), per frame.
  `bfns` measures `FNSPrint` and `FNSLength` of `rifnslib` (a score or
  a message printed per frame): the built-in font, a text of 32
  characters, a 320 x 256 x 3 bitmap; the value is the cycles per call.
  Behind them `shadowprint` (`FNSShadowPrint` of the same text),
  `fnswidth` (`FNSWidth`) and `fnsclipped` (`FNSPrint` under `FNSClip
  48,103,256,106`: the text crosses both x edges and most of its rows are
  outside).
  `bchunky` measures `richunkylib`: `RaycastSky`, a ray caster's call per
  screen column, with the heights 1, 10, 100 and 200, and `ChunkyToPlanar`
  of a 320 x 256 chunky bitmap into a 320 x 256 x 8 bitmap (4 calls per
  loop). `PlanarToChunky` has no loop: the command has no code (an `RTS`,
  in the original too).
  `bmapshapes` measures `rimapshapeslib`: `BlitMapShape` (a map editor's
  call per tile) of a 16 x 16 and a 32 x 32 map shape, `BlitMapShapeSize`
  and `BlitGroup` of four members, into a window on the Workbench screen.
  Blitz mode owns the blitter, and `BltBitMapRastPort` waits for it: the
  program gives it back (`DisownBlitter_`) for its loops. It has no
  targets: the original library's init calls `AllocVec` (exec V36), so
  on Kickstart 1.3 the program crashes with it at start-up (#1141; the
  original's values on an a600 are in the comment of `budgets.txt`).
  `bsnow` measures `LDoSnow` of `risnowlib`, the call per frame of a snow
  field, on two fields of 500 points: snowfall (an empty 320 x 256 x 3
  bitmap, a flake per row falling) and snowpile (a ground and obstacles,
  flakes move aside and stop); 200 calls per loop.
  `bzone` measures `Zone` and `ZoneTest` of `rizonejoylib` (a game's
  per-frame test of a point against the zone table): table 0 with 12
  rectangles and 4 circles in its first 16 of 256 zones, a point in none
  of them, in a rectangle and in a circle, and `ZoneTest` of the 16 zones
  and of one zone; the A500's 68000 runs the library's 68000 mode. Behind
  them the joystick reads of the same library: `JFire`, `JVert` and
  `JHoriz` of port 1 and `AllFire`.
  `binput` measures the joystick, keyboard and mouse reads (`Joyx` to
  `Joyr`, `RawStatus`, `Inkey$`, `MouseX` to `MouseXSpeed`) and the sound
  calls (`Sound`, `Volume`, `LoopSound`); behind them `Gameb`,
  `MouseYSpeed` and `BlitzKey`.
  `bdisp` measures displaylib on a CopList shown in Blitz mode
  (`DisplayBitMap`, `DisplaySprite`, `DisplayPalette`); behind them, on two
  CopLists that are only written in memory (an ECS list with smooth
  scrolling and a per line custom area of 8 longs, and one with 20 custom
  instructions): `dispscroll` (`DisplayScroll` of two Quick arrays, a move
  triple per line), `disprainbow` (`DisplayRainbow` from a palette of 256
  colours, a move per line), `disprgb` (`DisplayRGB` of one line),
  `customcolors` (`CustomColors` of 8 colours) and `dispcontrols`
  (`DisplayControls`).
  `bmisc` measures shape sizes, `Handle`, the palette commands, `VPos`,
  `NTSC` and `InFront`; behind them `red` (`Red` of the slice), `agapalrgb`
  (`AGAPalRGB`), `cyclepalette` (`CyclePalette` of a cycle of 7 colours that
  steps on every call), `mixpalette`, `duplicatepalette`, `dofade` (one
  `FadeIn` under `ASyncFade On` and its 16 `DoFade` steps, the value per
  step), `xflip`, `scale` (`CopyShape` and `Scale` of a 16 x 16 shape by
  2), `rotate` (`CopyShape` and `Rotate` by an eighth turn), `infrontf`,
  `getasprite` and `qangle`. `AGARGB` has no loop: it is Amiga mode only
  and calls `LoadRGB32` (graphics.library V39). Palette 3 gets the end mark
  of its cycle table by a `Poke` before `SetCycle`: the original's
  `InitPalette` writes none (#229), and its `CyclePalette` runs behind the
  table without it (the session ends with a FreeMem alert).
  `bstr` measures the string functions, `Read`, the lists of linklistlib
  and `Sort`; behind them, with their set-up after the older loops (the
  AllocMem-bound lines keep the allocation history they had): `Replace$`,
  `LCase$`, `StripLead$`, `LSet$`, `Centre$`, `Mkl$`, `Cvl`, `Peeks$`,
  `Str$` of a Quick (`strq`) and of a Float under `Format` (`strfmt`),
  `Sort` of a Word array (`sortw`) and of a string array (`sorts`, sorted
  after the first call, as `sort201`), `PrevItem` (a walk back over the 50
  items), `LastItem`, `AddLast` with `KillItem`, `PushItem` with `PopItem`
  and `SortList`.
  `bcmp` measures no library but the code blitz2 writes for comparisons
  with a default-typed (Quick) variable (a Long against a Quick in both
  orders, `If n/2=Int(n/2)`, a constant on the right, a `While`
  condition; #1177): its targets are the values of the original's code,
  measured with the prev build (`budgets.txt`), not by `perf-original`.
  `bcompilerlib` times compilerlib's 48.16 routines (`$D603`-`$D60E`)
  and its conversions (`$D612`-`$D614`: `q48sat`, `f2l`, `f2q`)
  alone: inline assembler loads the operands
  into d0-d3 and calls each with `SysJsr`; its `load` loop is the loads
  alone, so a routine's own cycles are its value minus that one. No
  targets: the original has no such routines.
  `bq48` measures the code blitz2 writes for the expressions the
  operand-only type system computes in 48.16 (a Long beside a Quick
  under a Long and a Quick, a chain, `If`, a `Select` with constant Cases,
  `Mod` with a fraction, a division under a Quick; a `/` at the top and a
  constant with a point under a Word, a Byte and a Long; a 48.16 quotient
  converted to a Float, `fqdivbaddf`, compilerlib's `q48tof`), the
  routines it calls included. No targets: the original computes these in
  other types.
  `bexpr` measures the forms of expression the code of the single
  expression emitter (OpenSpec change `single-expression-emitter`, the gate
  of its design D8) changes; the emitter's steps tighten these budgets. One
  loop per form, in this order, `q`, `f`, `l`, `c` Quick, Float, Long and
  Long variables, `w1`, `w2` Words, `l1`, `l2` Longs, `a2` a Long array
  of two dimensions: `qconst` (`q=0.9`), `fconst` (`f=0.5`), `fnegconst`
  (`f=-2.5`), `lconstf` (`l=1.9`: a constant with a point under a Long),
  `lmulf` (`f=l*f1`), `qaddf` (`f=x+f1`, `x` a Quick), `idx2`
  (`c=a2(w1,w2)`), `idx2c` (`c=a2(1,2)`), `idx2l` (`c=a2(l1,l2)`), `idx2e`
  (`c=a2(w1+1,w2+1)`), `wneg` (`l=-1`), `wplusl` (`l=w1+l1`), `lmod256`
  (`c=l MOD 256`), `qparm` (`q=QLimit(0.9,0,1)`), `fmul2` (`f=2*f1`) and
  `idx2w` (`c=a2(1,jw*kw)`, a Word product as index), and for the whole
  division by a constant (#1285, `ln` a Long and `wn` a Word, both -1000,
  `w` a Word) `ldiv16` (`c=ln/16`), `wdiv16` (`w=wn/16`), `wldiv16`
  (`c=wn/16`) and `wldiv10` (`c=wn/10`), and, with `sa$`, `sb$` strings
  and `bb` a Byte, `strcmpq` (`q=(sa$<sb$)*1.5`: a string comparison as a
  leaf of the typing pass, times a Quick constant) and `bytemulq`
  (`q=bb*1.25`: the 16.16 operation where the range of the values is
  known). The Word and Byte
  `Mod` by 16 are `bmath.wmod16` and `bmath.bmod16`. Its targets come from
  `perf-original` like those of `bmath`; `strcmpq` and `bytemulq` have no
  target (`-` in `tests/perf/budgets.txt`).
  `bgfx` measures blits (Blit, Block, ClipBlit, BBlit, QBlit), the
  collision commands, drawing, Print and NPrint on a bitmap, Show and
  RGB. Behind these (`sblit` to `printf`, 320 x 256 x 3 second bitmap
  with its stencil, a dual playfield slice made after the older loops):
  `SBlit` and `Stencil` of stencillib, `BBlit` of four objects with
  `ShowStencil` and `UnBuffer` (`bblitst`), `BlockScroll` of scrolllib,
  `CopyBitMap` of bitmaplib, `ShowF` and `ShowB` in the dual playfield
  slice, `ShapeSpriteHit` of collslib, and `Print` of a Quick and of a
  Float.
  `bfx` measures the CPU loops of `rifxlib` and `rigfxlib` (a game's
  per-frame effects over a whole 320 x 256 x 3 bitmap; header `; @rwe
  rifxlib rigfxlib riamosfunclib`, rigfxlib's token table needs
  riamosfunclib): `ZoomX2`, `ZoomX4` and `ZoomX8` (160 x 128, 80 x 64 and
  40 x 32 source pixels into the second bitmap), `ZoomXY` 2,2, `ReduceX2`,
  `Derez` with the value 4, `ClearBitmap` and `FadeInBitmap` with a delay
  of 1 (0 is a busy loop of 2^32 turns, #669: the delay counts turns, not
  frames), `CPUCls`, `MergeBitplanes` (its target is a bitmap object whose
  word 62 is set to 0 before each call) and `PalAdjust` of 32 colours; the
  value is the cycles per call.
  `bbomb` measures `blitzbomberslibtwo`, the four drawing routines of a
  space invaders game: `DrawStarField` of a table of 64 stars (built in
  memory) on a plane of a 320 x 256 x 4 bitmap, `DrawBullet` and
  `EraseBullet`, `KillInvader` of four sprite images of 8 rows. Its
  targets come from the reference build of the source (no binary on the CD:
  `ctest --preset originals -R '^rwe_refbuild$'` first).
  `bcopfx` measures `ricopperfxlib` on a CopList with a custom copper space
  of 4096 instructions (`InitCopList`, no display shown): `DoColSplit` of
  50 lines after `CopperReset` (the split appends to the space, so the
  space starts again per call), `RedoColSplit` of 50 lines and `CopperMove`.
  `btrk` measures the module players of `ciatrklib` (`PlayTracker`) and
  `ritrackerlib` (`TrackPlay`) per call, one tick of the play routine, on
  `t111_song.mod`, read by the program (the program calls them itself:
  `ChangeTrackerVBlank` removes ciatrklib's CIA interrupt, whose CIA timer
  is the benchmark's), and `ciaint`, ciatrklib's CIA interrupt itself
  (`StartTracker` before `ChangeTrackerVBlank`) per frame, as bmod's
  `vblmod`: the empty loop `lp` (150200 iterations) runs while the interrupt
  plays the module. It has the settle pattern of `bmod` (`VWait 300`, the
  guard line `settle`, `empty` last, after `StopTracker`); the interrupt is
  installed from the start of the program, so `settle` measures the idle
  interrupt (about 1220 cycles per frame, the original 1315) and its budget
  `1222~25` fails 70 or more above that. The second `BLITZ` (before
  `TrackPlay`) waits 300 frames too. The original's ciatrklib ends at its
  start on the A500's 68000 (its init reads a long at the odd address 1:
  #450), so the targets come from the original with exactly that fix: the
  header line
  `; @orig-patch ciatrklib 0xc8a 203900000001 70004e714e71 (#450)` gives the
  orig pass a copy of the reference `ciatrklib.obj` with the 6 bytes of the
  read replaced by `MOVEQ #0,D0` and two `NOP`s (the play routine is
  untouched). `tools/bytepatch` makes the copy (target `perf_orig_patched`,
  after the reference build) and refuses a reference whose bytes at the
  offset are not the expected ones. The target is the original with one named
  fix, as `budgets.txt` says.
  `bmod` measures the module players: `vblmod` and `vblfx` are the cycles
  per frame of the PlayModule interrupt, for the corpus module
  `t111_song.mod` (no effects) and for `bmod_fx.mod`
  (`tests/perf/data/bmod_fx.mod.spec`: a note in every voice of every
  row, the effects 0 to 4 and A, and a row with F, D and B), `playmed` is
  `PlayMed` per call.
  `blist` measures `rilinkedlistlib` and `riamosfunclib` (header `; @rwe
  rilinkedlistlib riamosfunclib`): a list of 50 copies of a NEWTYPE of two
  Longs, `NextListItem` from the first node (per call), `GetListItem`,
  `AddListItem` with `DelListItem` (`addlistitem`; the original's
  `DelListItem` frees a wrong address, #729, so its target is that of the
  defect), `CopyLong` of 1000 longs, `FillMem` of 4000 bytes and `Min` and
  `Max` (`minmax`, per call). Its targets come from its own pass after the
  reference build.
  `bpoly` measures `polylib`, the polygon fill of a 3D game's frame:
  `BitMapPoly` of a triangle of 210 lines and of a quadrangle of 180 lines
  on a 320 x 256 x 3 bitmap, `RenderPoly` of the triangle after
  `RenderToBitmap`, and `ChunkyPoly` of a triangle in a 64 x 48 copper
  chunky area (`CustomChunky` of a CopList that is not shown: the a500
  builds the area in memory, its display needs AGA).
* **The run:** `tests/perf/perf.cmake` (through `cmake/with-workdir.cmake`)
  runs the configuration `clib`, this build's `blitz2` with its C
  libraries, of the pass `build/<preset>/tests/perf/perf_NAME.pass` (the
  one program NAME) with `corpusrun pass --observe`: the machine `a500`
  (68000, Kickstart 1.3, ECS) with cycle-exact CPU, memory and blitter
  (`cpu_cycle_exact`, `cpu_memory_cycle_exact`, `blitter_cycle_exact`,
  `cycle_exact`, `cpu_speed=real`) in warp mode (`warp=true`), runtime
  error checking off. Then `results perf --budgets` (`tools/lib/perfbudget`)
  computes the cycles per call, prints the table and judges it; with
  `-DPROGRAM=NAME` `perf.cmake` keeps the lines `NAME.*` of `budgets.txt`
  (a program without a line fails). `perf.pass` (all programs in one
  session) is for the target `perf-original`.
* **Speed:** the emulated machine waits for the real time by default, so
  one session of all seven programs took 168 s. Two things make it faster
  and leave the values as they are (measured on 2026-11-15, 127 commands,
  several runs of each setup; the values of one setup differ from each
  other by as much as those of different setups do):
  * *Warp mode* (`uae=warp=true`: Amiberry's turbo emulation; only the
    wait for the host's clock goes, the cycle-exact CPU, chipset and
    blitter run as before): one session of all programs takes 30 s, one
    program 5 to 13 s. `cpu_speed=max` is not this: it speeds the CPU up
    against the chipset (values 10 to 40 % lower, the same 165 s), and
    `turbo_emulation=true` in the configuration file does nothing.
  * *One session per program*, side by side: the CIA timer counts emulated
    cycles, so a loaded host (24 busy loops on 16 cores) gives the same
    values. A program run alone differs by a few cycles per call from the
    same program in the one-session run (the memory layout of the run
    moves the timer phase); that is as much as two runs of either differ.

  A repeated run differs by up to 3 cycles per call for the commands the
  CPU alone does; loops that wait for the blitter or follow the frame vary
  more (Cls by 0.6 %, `bgfx.poly3` by 0.4 %, the PlayModule frame value by
  8 %). The first run after a session slot's snapshot was made anew (the
  first session of a configuration in a slot, or `amiga_run
  --purge-snapshots`) gives other values for `bmod.vblmod`, `bgfx.cls`,
  `bgfx.poly3` and `bmisc.ntsc`. A loop that varies by more than its
  plain budget's margin carries its own tolerance in `budgets.txt`
  (below). Without Amiberry or the emulation data the test is skipped
  (77).
* **The budgets:** `tests/perf/budgets.txt`, one line per command,
  `PROGRAM.TEST BUDGET TARGET LOOP`. `BUDGET` is the highest allowed
  value: the measurement of the build that set it (the larger value of
  two runs) plus 1 %, rounded up, plus 3 cycles. A loop whose repeated
  runs differ by more than 1 cycle per call and by more than that margin
  absorbs (it waits for the blitter or follows the frame: Cls, Circle,
  BBlit, QBlit, Print, PlayModule, ...; also a few small loops whose
  runs differ by 2 to 3 cycles) is written `B~T`: `B` the highest value
  of at least five runs (the current table: 38 runs, ten with the snapshots of the slots
  made anew) of the setup of the test, `T` the tolerance, twice the
  spread of those runs (rounded up); `B + T` is
  the highest allowed value (a failure names both: `budget 200 + tolerance
  16`). The table marks such a command `(varies, tolerance T)`. A step that
  changes such a loop measures five runs again and sets `B` and `T`
  anew. `TARGET` is the original's value (the same programs with
  the CD's `ACIDLIBS` and `DEFLIBS`), the goal: shown with the factor to
  it, never judged. A command over its budget fails the test with its
  name and both values (`bmath.peekb: measured 217.0 cycles per call,
  budget 130`); so do a measured command without a budget and a budget
  without a measurement.
* **Changing a budget:** a step that makes a command faster sets its
  budget anew in the same commit (the new measurement plus the
  tolerance) and names the cycles before and after; a budget that goes up
  is a decision named in the commit. A new loop needs its line in
  `budgets.txt`.
* **The original's values:** the target `perf-original` (not a test;
  needs the CD and Amiberry) runs the same pass with the CD's libraries
  (configuration `orig`) and prints its table without budgets: the
  `TARGET` column.
* **The checks:** `perf_budget_broken` judges the committed observation
  `tests/perf/selftest/obs` (Peek.b at 217.0 cycles per call) against a
  budget of 130 and must fail with the command and both values;
  `perf_budget_ok` judges it against the right budget and must pass (no
  emulator, both in `host` and `all`). `perf_budget_program_ok`,
  `perf_budget_program_bstr` and `perf_budget_program_bdisp` check the
  filter of one program on two programs' budgets (`selftest/budgets-two.txt`):
  bmath passes, bstr has a budget without a measurement, bdisp has no
  line. The host test `perfbudget`
  (`tools/tests/test_perfbudget.cpp`) covers the arithmetic, the judge and
  the malformed observations and budget files.

## The prev build

The acceptance rule of CLAUDE.md (a rework changes no result; a fix
changes only the results it names) is a test: the project can build the
Amiga side of the previous commit next to the current build and compare
the results of both. It builds the project a second time (about 30 s on
16 cores), so it is only made on request:

```
cmake --preset amiga -DBLITZ2_PREV=ON   # once: the option stays in the cache
cmake --build --preset amiga            # also builds build/amiga/prev/
ctest --preset all                      # compares
```

`BLITZ2_PREV` is `ON` (the commit before `HEAD`, `HEAD~1`: the first
parent of a merge), any revision (`-DBLITZ2_PREV=HEAD~3`, a hash, a
branch), or the absolute path of a build directory of another commit
(then nothing is built). A revision is taken from `git archive` into
`build/<preset>/prev/src`, so the checkout and its uncommitted changes
are untouched, and built there by the ExternalProject `blitz2_prev`; its
results are in `build/<preset>/prev/blitz2/` like those of the current
build. Every `cmake --build` follows the revision: after a commit the
previous commit is another one, and `prev/` is built afresh. Without the
option nothing of this is configured.

The prev build needs no network: it takes the snitch source of the
current build (the one its configure fetched into `_deps/snitch-src`, or
the `FETCHCONTENT_SOURCE_DIR_SNITCH` it was given) if the commit pins the
same snitch (the `URL_HASH` in `cmake/Snitch.cmake`). Its configure gets it
as `FETCHCONTENT_SOURCE_DIR_SNITCH`, which the top-level `CMakeLists.txt`
passes on to its host ExternalProject. Older commits do not pass it on
and their `cmake/Snitch.cmake` looks for it at
`../../ab3c/build/amiga-release/_deps/snitch-src` relative to its own
directory, so `prev/ab3c/build/amiga-release/_deps/snitch-src` links to
it. A commit that pins another snitch downloads its own; the build says
so (`prev: ... pins snitch SHA256=...`). CLI11 (`cmake/CLI11.cmake`) is
passed on the same way. snitch and CLI11 are the build's only
`FetchContent` dependencies; every build other than a prev build
downloads them into its own `_deps`. The originals (`archive/cd`, ...)
are linked from the checkout.

The port's compiler runs a job list in one of two forms, chosen by what
its directory holds (`corpusrun`, `corpus_direct` in
`tests/corpus/runner/corpus.h`; design D10 of the change
`compiler-static-library`): with `tedstub-c` next to `blitz2` (or
`tedstub-ab3` next to `blitz2-ab3`, with `-DBLITZ2_AB3=ON`) that test program - the compiler
library with tedstub's job logic on the direct binding of
`shared/edstub` - is staged as `blitz2:blitz2` and started with the job
list, and no `blitz2:ted` is staged (the direct form); without it, as
in the build of a commit before the change, `blitz2` and `tedstub` are
`blitz2:blitz2` and `blitz2:ted` (the old form, the original
compilers' too). So a prev build of the old form is compared with the
current build of the direct form, and every executable must be the
same. A pass that removes `blitz2:ted` (a case of the compiler without
its editor) keeps the old form.

The comparisons of one source with the prev build (`PREFIX_ID_prev`,
`NAME_prev`, their selftests) carry the pass key `host_compile=on`: with
a usable volamos both configurations compile on the host instead of in
two emulator sessions, or both in the emulator ("Running them",
"Compiles on the host"). The batches (`compiler_prev`, `corpus_cd_prev*`,
`ab3_bb2_equivalence*`, the corpus passes, `ab3_cli_prev_*`) compile in
the emulator.

What is compared (without a prev build `prev_results` is skipped, not
passed; "without" means `BLITZ2_PREV` unset or `OFF` - a leftover
`build/<preset>/prev/` from an earlier prev build is ignored, tests
`prev_stale` and `prev_stale_broken`, `cmake/prev-stale-test.cmake`; and the corpus, `ted_ab` and the others below run without their prev parts):

* `prev_results` (host test, `results prev`,
  [`tools/results`](../tools/results/README.md)): `blitz2/acidlibs`,
  `blitz2/deflibs` and every library file (`libs/**.obj`,
  `variants/**.obj`: acidlibs, deflibs, their variants, the userlibs; not
  the copies in `CMakeFiles` or in the run directories `run-*` of test
  runs)
  byte by byte. A difference fails and names the file. A file the
  commit adds is counted, not judged. Intended differences (a fix names
  them in its commit): `-DPREV_INTENDED=ON` lets every file differ, or
  `-DPREV_INTENDED="libs/acidlibs/2dlib.obj;blitz2/acidlibs"` lists the
  files (paths relative to `build/<preset>`; each listed file must
  differ: a stale entry fails like a difference). The other entries of
  the list (below) are only checked for their syntax by `results prev`. The
  tool and its tests with broken input: `prevcmp_*` (`tools/tests`, small
  build directories) and `test_prevcmp`.
* the corpus: a fourth configuration `prev` (`config=prev|exe:clib|…`:
  the previous commit's blitz2 with its libraries) must write the
  executable that `clib` writes and give the expected output (like every
  configuration, "Corpus"), so that a changed code generation or library
  shows as `prev: EXE DIFFERS` or `prev: ... OUTPUT DIFFERS` in the report
  of `corpus`, `corpus_runerr`, `corpus_req` and the serial passes.
  `exe:BASE` / `output:BASE` in a `config=` line of the pass file
  compares with the configuration BASE instead of the reference (with
  `expect_dir=` the output is compared with the expected file).
* `ted_ab`: the combination `Pc` (TED, blitz2 and libraries of the
  previous commit) is added to `Cc` and compared with it (the pair
  `Cc-Pc`, reported like the others). A change of what TED does shows
  there.
* the sources of the compiler tests, compiled (not run) by the previous
  commit's compiler as well: its executable, or its error, must be the one
  this build's compiler gives, like the corpus's `prev` configuration but
  with `run=off` and without an expectation (what the program does is the
  test's own check). The compile-only passes have `exe:clib` as the corpus
  and use no emulator time for running. Every one works in a run directory
  of its own (`corpusrun pass` and `corpusrun cd`: `work=/run-XXXXXX`;
  `ab3_cli*` and `corpus_cd_prev_check` through `cmake/with-workdir.cmake`):
  two runs at the same time do not share files, a run that passes leaves
  nothing, a failed one stays and is named:
  * `corpus_cd_prev`, `corpus_cd_ab3_prev` (with `-DBLITZ2_AB3=ON`): the 724 sources of the CD
    (`corpus_cd`, `corpus_cd_ab3`) compiled with the previous commit's
    `blitz2` / `blitz2-ab3` and the CD's libraries; their table is
    compared row by row with the one `corpus_cd` / `corpus_cd_ab3` wrote
    (`corpus_cd_ab3_prev` for the 70 sources of its subset: pass key `only=`,
    a `PREV_INTENDED` entry for another source is not stale there;
    `corpusrun cd`, pass key `current=`; `cdcmp_prev` in `tests/corpus/runner/cdcmp.h`): result,
    line, message, size and the hash of the executable with the trap
    blocks zeroed, unlike the comparison with the original, where the
    executable is information only. They run after the test they compare
    with (fixtures `corpus_cd_table`, `corpus_cd_ab3_table`) and need the
    CD and Amiberry. `corpus_cd_prev_check` (CD and Amiberry, no prev
    build) is their test with broken input: tables made from one source
    (the same, a changed hash, a listed difference, a stale entry, a row in
    one table only) and `cdrun_source` the malformed pass keys.
  * `site_examples_run`, `site_examples_compile` and their variant groups
    (`site_examples_run_rwe_1999` ...): the prev configuration is in every
    group, with the variant's libraries and userlibs below the prev build
    directory.
  * `compiler_prev`: every compiler bug-orig test (`tests/bug-orig/compiler`, the compiler's port
    regression tests `regression/compiler-*`) that needs nothing special
    in its pass (no `@pass` lines for the compile, no runtime error
    checking) in one pass: one session per configuration for all of them.
    A test that has them (a userlib or `inject` wrapper, joblines, other
    machines, an include, runtime error checking) has its own pass and
    test `NAME_prev` (`bug_orig_ID_prev`, `regression_ID_prev`,
    `blitz2_ID_prev`: `cmake/prev.cmake`, `prev_compile_test`), configured
    by the same keys as the test itself (the lines for a program run are
    left out). A test with a Compile/Run job (`jobline=run=...`) compiles
    with runtime error checking on (blitz2's start options; its defaults
    cannot be saved) although its pass does not say so: its pass gets
    `mask_traps=on`, the trap blocks of the executables are zeroed before
    the comparison as with runtime error checking. Not compared, with the
    reason in the CMake file:
    `compiler-maxs-libjsr` (#335: addresses of the compiler's memory in the
    executable) and three tests where the compiler gives up before the job
    (no result: `compiler-optreqprep-allocmem`, `compiler-wb-info-progfile`,
    `compiler-wbexit-returncode`); the tests with `@rwe` userlibs are left out (their variants' libraries).
    `compiler_selftest_*_prev` (no prev build needed) are their tests with
    broken input: a source whose include differs between `clib` and `prev` fails
    and names the source and the line to quote; the same one passes; a
    listed difference passes as `(intended)`; a stale entry and an entry
    for a source that is not in the pass fail.
    A prev session that ends without a result (timeout, crash of the previous
    compiler) does not fail the pass by itself: the sources without a result
    differ like any other and are judged against `PREV_INTENDED` (named: passes,
    `(intended)`; unnamed: fails; a named source with a result stays STALE); a
    lost session without any differing source fails. The other sessions still fail
    the pass, and every configuration keeps its own session, so a crash hangs
    nothing else. Tests with broken input: `compiler_selftest_lost_intended_prev`
    and `_unnamed_prev` (prev's compiler is `hangstub`, a program that never ends).
  * `PREFIX_ID_prev` of a test of the BASIC test model (`ID.test.bas` in
    `tests/blitz2`, and in `tests/bug-orig` those of `compiler/` and
    `regression/compiler-*` but the five above; `cmake/prev.cmake`,
    `prev_compile_model_test`; change `basic-test-runner` D10): the build
    writes the driver of all cases of the source (`corpusrun case
    --write-driver`, in `model-drivers/` of the directory's build
    directory), and the test (`corpusrun case --prev`) compiles it once
    per combination of `runtime-errors` and `overflow-check` among the
    cells without original material, with `clib` (the cell's compiler and
    libraries) and `prev` (`exe:clib`), the test library of this build
    staged for both: the compile `ID` without runtime error checking,
    `ID-runerrs` with it, with overflow checking `-overflow` appended
    (`ID-overflow`, `ID-runerrs-overflow`).
    An entry of the test that names no compile of it is stale. A test with
    RWE user libraries is not compared (refused). Tests with broken input,
    without a prev build (`selftest/model-prev.test.bas`, one compile):
    `blitz2_selftest_model_same_prev` (the same compiler: passes),
    `_differs_prev` (prev's compiler `hangstub`: fails naming the
    compile), `_intended_prev` (the same, named: passes), `_stale_prev`
    and `_unknown_prev` (an entry without a difference, one for
    `model-prev-runerrs`: fail, STALE); `blitz2_model_driver_all_cases`
    (the driver calls every case) and `blitz2_selftest_model_driver_broken`
    (the command of the build step fails on a source whose driver cannot
    be written). The data sources of the test's own data (`ID.test/FILE` of
    the action `basic-compile`, change `basic-test-local-data`) are compiled
    in the pass of their settings of `runtime-errors` and `overflow-check`
    (the cell's, or the ones their options fix; a pass of their own when
    no cell of the side has them), named `ID/FILE` and, with runtime error
    checking, `ID/FILE-runerrs`, with overflow checking `-overflow`
    appended, with debug info `-debuginfo` after those (`debug-info = "on"`: a pass of its own, no cell has it) (`selftest/model-local-data.test.bas`:
    `blitz2_selftest_model_local_data_prev`, and with `hangstub` and the
    driver's compiles named `_differs_prev`: fails naming the data
    sources).
  * `ab3_cli_prev_N` (with `-DBLITZ2_AB3=ON`): the cases of the block `ab3_cli_N` compiled by the
    previous commit's `blitz2-ab3` (`tests/ab3/cli-prev.cmake`, `cli.cmake`
    with `COMPILE_ONLY`; two emulator sessions at the same time): the
    executables (`results exe-same`: the trap blocks zeroed, as in the
    corpus) and the console output of every case must be the same. The
    tests with broken input are `ab3_cli_prev_same`, `_differs` (prev's
    `blitz2-ab3` is another program), `_intended`, `_stale`, `_second` (the
    case of the second source is compiled in both sessions) and `_unreadable`
    (a case whose source cannot be read fails)
    (`cli-prev-test.cmake`, no prev build needed); `ab3_prev_entries_ok` and
    `_unknown` check the configure-time test of an `ab3_cli_prev:CASE` entry
    (`check-prev-cases.cmake`).
  * `ab3_ID_prev`: the driver of all cases of a test of `tests/ab3/model/`
    compiled by the current and the previous commit's `blitz2-ab3`, once
    per value of `runtime-errors` among its `ab3` cells (the compiles `ID`
    and `ID-runerrs`; a test with `source-mode = "bb2"` staged as `ID.bb`);
    AmiBlitz3's cells are not compared (it never changes).

A fix changes results on purpose: its commit names them (CLAUDE.md), the
differences that report must be exactly those, and `-DPREV_INTENDED`
names them for all of these comparisons with one rule: a listed difference
must really exist (a stale entry fails), an unlisted difference fails, and
`ON` allows every one. The entries (`;`-separated, no blanks):

| Entry | Meaning |
| --- | --- |
| `libs/acidlibs/2dlib.obj` | a library file (`prev_results`), path relative to `build/<preset>` |
| `corpus:NAME` | the source `NAME` (without `.bb2`) in the pass `corpus`: its `prev` configuration may differ from `clib` (executable) and from the expected output or serial data |
| `corpus_runerr:NAME`, `corpus_req:NAME`, `corpus_serial:NAME`, `corpus_serial_runerr:NAME` | the same for the other corpus passes |
| `ted_ab:CASE` | the `ted_ab` case `CASE`: the pair `Cc-Pc` may differ, it must |
| `ted_ab:CASE:Cc-Pc` | the pair, named |
| `corpus_cd_prev:PATH`, `corpus_cd_ab3_prev:PATH` | the CD source `PATH` (below `ultimate-blitz-basic-2.1`, as in `tests/data/blitz2-cd.tsv`): its row may differ from the one of `corpus_cd` / `corpus_cd_ab3` in any field (`corpus_cd_ab3_prev` with `-DBLITZ2_AB3=ON`) |
| `compiler_prev:ID`, `bug_orig_ID_prev:ID`, `regression_ID_prev:ID`, `blitz2_ID_prev:ID` | the compiler test source `ID` in that compile-only pass (`compiler_prev` for the tests without special needs, else the test's own pass `NAME_prev`): the executable or the compile result of `prev` may differ from `clib`'s |
| `blitz2_ID_prev:ID`, `blitz2_ID_prev:ID-runerrs` (and `bug_orig_`, `regression_`, `corpus_exprmatrix_`) for a test of the BASIC test model | its driver of all cases compiled without, with runtime error checking: the executable or the compile result of `prev` may differ from `clib`'s; with `overflow-check = "on"` the compile `ID-overflow` or `ID-runerrs-overflow` |
| `blitz2_ID_prev:ID/FILE`, `blitz2_ID_prev:ID/FILE-runerrs` (and `bug_orig_`, `regression_`, `corpus_exprmatrix_`) | a data source `ID.test/FILE` of the test compiled without, with runtime error checking: the same |
| `site_examples_run:NAME`, `site_examples_compile:NAME`, `site_examples_run_rwe_1999:NAME` ... | the site example `NAME` in that pass (the ctest name of the pass, `_` for `-` in the group) |
| `ab3_cli_prev:CASE` | the case `CASE` of `ab3_cli` (any block; a name that is no case is refused when CMake configures; with `-DBLITZ2_AB3=ON`) |
| `ab3_ID_prev:ID`, `ab3_ID_prev:ID-runerrs` | the driver of the test `ID` of `tests/ab3/model/` compiled by blitz2-ab3 without, with runtime error checking: the same (with `-DBLITZ2_AB3=ON`) |

The part before the first colon is the ctest name of the test, so an
entry says which comparison it is for: the same source is listed once per
pass it differs in (`corpus` and `corpus_runerr` run the same sources),
and a source that is not in the pass (a typo) is stale. Entries without a
colon are library files, others are checked for their syntax by every
runner (an unknown test, an empty name, a pair that is not `Cc-Pc` are errors). For the tests of the compile-only comparisons the
configure step checks the name as well: the test part of an entry must be a
corpus pass, `ted_ab` or a comparison that is made (`prev_register` in
`cmake/prev.cmake`; a mistyped name or a test that is left out, like
`bug_orig_compiler_maxs_libjsr_prev`, is a CMake error naming the entry;
tests `prev_entries_*`).
`PREV_INTENDED` is passed to the runners as `intended=ENTRY` lines of
their pass files; a `ted_ab` run with `TED_AB_FILTER` does not call a
case it did not run stale. In the reports a difference reads
`prev: EXE DIFFERS (intended)` (corpus) or `Cc<->Pc: INTENDED` (`ted_ab`),
a stale entry `STALE corpus:NAME: ...`, and every run with differences
ends with a line to quote in the commit message:

```
prev differs in: PREV_INTENDED="corpus:t01_int;corpus:t02_float"
```

Configure again after changing the list, and set it back to `OFF` for the
next commit. The parsing and matching is `tools/lib/previntended`, tested
by `test_previntended` (listed and different, listed and the same, not
listed and different, `ON`, a pair, malformed entries), the pass file keys
by `corpus_runner` and `ted_ab_tedab`.

### The size gate

A change that should make no executable larger (the compiler's code
generation reworked, design D8 of the change `single-expression-emitter`)
turns on the size gate:

```
cmake --preset amiga -DBLITZ2_PREV=<commit> -DPREV_NOTLARGER=ON \
      -DPREV_INTENDED="corpus:t01_int;compiler_prev:compiler-x" \
      -DPREV_GROW="compiler_prev:compiler-x"
```

With `PREV_NOTLARGER` on (default `OFF`), the corpus passes, the
compile-only comparisons (`compiler_prev`, `NAME_prev`, `PREFIX_ID_prev`,
`corpus_cd_prev`) and the site examples' passes fail for an executable of
this build that is larger than the one the prev compiler writes for the
same source and configuration, unless `PREV_GROW` lists it. The entries of
`PREV_GROW` have the form of those of `PREV_INTENDED` (`TEST:NAME`, the
same tests and names) but name an executable: `ON`, a library file and a
`ted_ab` entry are refused when CMake configures, as is an entry whose
test does not compare with the prev build and `PREV_GROW` without
`PREV_NOTLARGER` (tests `prev_entries_grow_*`); the runners refuse a
malformed entry as well. A listed executable that is not larger is
stale: the pass fails. The gate is judged besides the difference: a
larger executable differs from prev's, so it is listed in
`PREV_INTENDED` too. A smaller one passes the gate.

The report line of a differing executable gives both sizes, the gate's
verdict behind it, and a run with growths ends with a line to quote:

```
compiler-x  compiles; prev: RESULT DIFFERS (ok 9632 / ok 9572), EXE DIFFERS (clib 9632, prev 9572 bytes) (intended), GROWN by 60 bytes (not in PREV_GROW)
larger than prev: PREV_GROW="compiler_prev:compiler-x"
```

(listed: `grown by 60 bytes (intended: PREV_GROW)`; `corpus_cd_prev`:
`size 9572 -> 9632; ...` in its row, the size column of its table). A
stale entry reads `STALE grow=compiler_prev:compiler-x: ...`. The options reach
the runners as the pass file keys `notlarger=on` and `grow=ENTRY`
(`corpusrun pass`, `corpusrun cd` with `current=`) and as `--notlarger`
and `--grow ENTRY` of `corpusrun case --prev`. Tests with broken input:
`compiler_selftest_grown_prev` (clib's include makes a larger executable,
listed in `PREV_INTENDED` only: fails, naming the source and both sizes),
`compiler_selftest_grow_prev` (listed in `PREV_GROW` too: passes),
`compiler_selftest_grow_stale_prev` (the same executable, listed: fails,
STALE), `compiler_selftest_grow_malformed_prev` (`grow=ON`: refused before
any session); `corpus_cd_prev_check` (the cases `grown`, `grow`,
`growstale`); the host tests `corpus_runner`, `cdrun_compare`,
`corpusrun_caserun` and `test_previntended`.

### The size check of "make smallest code"

CREATE EXECUTABLE compiles twice: the first pass of "make smallest code"
only measures the four object buffers (code, libraries, data1, data2),
the second writes the executable into buffers of exactly those sizes. The
measuring pass reads no library code (change `acidlibs-on-demand`,
design D15), so a wrong measurement does not always show in the
executable: too small a size fails the compile, too large a one is
invisible to the prev comparison. The size check catches both. The
configure preset `amiga` (and `amiga-cov`, which inherits it) sets the
CMake option `BLITZ2_SIZECHECK` to `ON`; outside the presets its default
is `OFF`.

With `BLITZ2_SIZECHECK` on, `tedstub-c`, the compiler of
the test runs, links `blitz2_core_sizecheck`, the core compiled with the
define `BLITZ2_SIZECHECK` (`programs/blitz2/src/sizecheck.h`); `ted` and
`blitz2-compiler` always link `blitz2_core` without it. After a compile
whose pass after the measuring one ended with other sizes than were
measured, the job's result is `RESULT ID failed sizecheck: code W/G libs
W/G data1 W/G data2 W/G` (W measured, G at the end; word-rounded) and its
executable is deleted, so every test that compiles through `tedstub-c`
fails on it (behind a run from the editor the line follows the run's
lines). The one exception, accepted silently: a 48.16 Select's constant
Case evaluated under `nomemleft` in the measuring pass gets the longer
general comparison (`selq48case`), so that pass may measure more code than
the next writes; the other three sizes must still be equal. The test with
broken input, registered only with the option: `blitz2_sizecheck_skew`
(`tests/blitz2/sizecheck/`, tedstub-c's job list key `sizeskew=2` adds 2
bytes to the measured code size: the case fails naming the check's
result).

## bug-orig tests

Tests of original bugs (`BUG(orig)`). A bug-orig test whose program runs
is a test of the BASIC test model (`ID.test.bas`, `ID.test.toml`; [Tests
that judge themselves](#tests-that-judge-themselves)); `fixed-orig = N` in
its configuration makes it a fixed test. The sections below that speak of
`ID.bas`, `ID.expect`, `ID.orig` and `; @fixed-orig #N` describe the **old
form**, which is left **for now** for the TED tests, the compile-only
tests, the generated expression-matrix tests and a few single tests; they
are categorised, with what would let them move, in
[docs/testing-old-form.md](../docs/testing-old-form.md). Original bugs are fixed
deliberately (CLAUDE.md "Original bugs are fixed deliberately"); the
tests check the *correct* (expected) behaviour. As long as the bug is
not fixed the test **fails** (REPRODUCED); the failure message names the
bug. Label `bug-orig`: `host`, `emulator` and `all` exclude it, only the
preset `bug-orig` runs these tests. A test whose issue was closed with
the label `as-designed` (the original tests the input only with runtime
error checking, BB2 style, or a behaviour of an extension of the port is
no bug; the code note reads `By design (#N)`) may
stay: it comes out REPRODUCED and documents the behaviour without the
check. **A fix turns its test into a fixed
test in the same commit** (header `; @fixed-orig #N`, [Fixed tests](#fixed-tests)):
it then runs in `emulator` and `all` and must come out FIXED there.
The TED scripts (`tests/bug-orig/ted/`) have their fixed form too
(`; @fixed-orig #N` without a pair, [bug-orig tests of TED](#bug-orig-tests-of-ted)).
The snitch tests of `libs/tests/bugorig.c` have no fixed form yet
(OpenSpec change `expected-results-testing`); a fix of such a bug names
its test in the report. Naming: ctest `bug_orig_ID` (ID with `-` as `_`),
snitch test case `ID`; the issue names the test. In the snitch programs they carry the hidden tag `[.bug-orig]`,
so a plain run of the program skips them too (`libs_tests "[bug-orig]"`
or the name runs them). Tests in the emulator also have the label
`emulator` and are skipped (77) without Amiberry. So far
(`libs/tests/bugorig.c`, in Amiberry, only the C build of the
libraries, no CD needed, one emulator run each, time limit
`LIBS_BUG_ORIG_TIMEOUT`, default 60 s):
`bug_orig_cliargs_parpath_cli` (ParPath$ of a CLI argument: lock 0 to
NameFromLock), `bug_orig_crunch_implode_overread` (Implode reads
behind its data: the data end at the end of the highest memory region,
Amiberry logs the accesses to the unmapped memory behind it,
`log_illegal_mem`; `emulator.cmake -DILLEGAL_WATCH=ON` evaluates the
log), `bug_orig_crunch_decrunch_corrupt` (Deplode, CrMDecrunch,
PPDecrunch with corrupt data write outside the destination; guard
bytes), `bug_orig_crunchlib_crm_minsecdist`,
`bug_orig_crunchlib_crm_overlap_4gb`, `bug_orig_crunchlib_crm2_readtab`,
`bug_orig_crunchlib_pp_readd1` (one bug of the decrunchers each, #115
to #118), `bug_orig_debuglib_dout2_length` (dout2, the string output
of the debugger's evaluate, called directly; #126, fixed: it passes),
`bug_orig_debuglib_findoff_flags` (#127, fixed: it passes),
`bug_orig_sortlib_word_pivot` (Sort of a one element word array reads
behind it, the array at the end of the highest memory region as for
Implode; #275, fixed: it passes).

### With a Blitz program

**bug-orig tests with a Blitz program, old form** (`tests/bug-orig/`; the
tests left in it: [docs/testing-old-form.md](../docs/testing-old-form.md);
the compile-only and generated ones here, the model tests are run by
`corpusrun case`; runner of the old form:
the corpus runner, `corpusrun pass` with `expect=`; verdict in
`tests/corpus/runner/bugorig.h`): a program that triggers the bug is
compiled and run in Amiberry by the port (port: blitz2-c with the
libraries of the CD, clib: blitz2-c with the C libraries), one emulator
session each (in parallel). The original (blitz2 1.95 with the libraries
of the CD, the reference `ref`) does not run in the normal test: what it
did is committed as `ID.orig`, recorded once ([Recorded
originals](#recorded-originals)). Without the CD the configuration `port`
is not judged and the run goes without `blitz2:defaultdbug` (also with
runtime error checking, `; @pass runtime_errors=on`: the programs are
executables, which never contain the module); the CD is still needed by
one whose source names `BB2:` (the volume is mounted only for those), and by one that
mounts it with `; @pass mount=BB2|@CD@` because its crash depends on the
memory layout, which the volume changes (`blitzcoplib-maxslice-zero`: a
time out with it, a halt of the CPU without). A fixed test: only clib,
nothing of the CD, [Fixed tests](#fixed-tests). What a
configuration shows (the *observation*) are sections: `[session]`
(`done`, `timeout` for a hang or a crash the crash check does not see,
`halt` for a crash that halted the emulated CPU, `crash` for one the
crash check ended: an untrapped exception or a dead-end alert; a test
whose job goes on after a crash: `; @pass crash_check=off`; one that
waits at a recoverable alert: `; @pass end_on_alert=any`), `[compile]` (`ok`,
`error LINE MESSAGE`, `none`), `[run]` (output of the program with
`rc=N`), `[blitz2]` (what the compiler or the wrapper writes besides
the log, with `rc=N`), `[log]` (the log of tedstub). The expectation is
the **correct** behaviour, given only for the sections that matter
(`[session]` not given: `done`); a line ending in `*` matches by
prefix, a line `...` any number of lines. Verdict per configuration:
FIXED (matches the expectation), REPRODUCED (shows what the original
shows, that is `ID.orig`: the normal state, the test fails), DIFFERS (neither:
the port does not reproduce the original). **A valid bug-orig test** is one
whose original does *not* match the expectation; if it does, the test
is BROKEN (the original does not have the bug, or the expectation
describes the bug) and fails with that message, checked on `ID.orig`
before any session starts. The test passes only
when every configuration is FIXED. Exit status of `corpusrun pass`: 0 FIXED,
1 REPRODUCED, 2 error (also a missing `ID.orig`), 3 BROKEN, 4 DIFFERS.
`bug_orig_verdict` (host) checks the
verdict with inputs from memory, REPRODUCED, DIFFERS and BROKEN against
an observation that was written to a file and read back, without a
reference (among them an expectation equal to the
buggy output); `bug_orig_selftest_broken` (label `emulator`, not
`bug-orig`) runs such a broken test on a recorded file and must come out
BROKEN (it needs no session). Reports: `build/<preset>/tests/bug-orig/ID.txt`, the
observation of each configuration in `.../ID/run-XXXXXX/TAG/observation`
(a test that fails keeps its run directory and prints it).
Helpers (`tests/bug-orig/amiga/`): `inject` runs the compiler with
faults (no free signal, failing AllocMem of a size, also only after
SKIP of them, Read or Write error (a Read also of a file that
OpenFromLock opened from a Lock of the name), failing Examine, failing
OpenLibrary or OpenDevice of a name, failing CreateProc, failing OpenWindow
(the N-th, `openwindowfail=N[/COUNT]`; self test `inject_openwindow`), an UnLock of a
lock that a file owns after OpenFromLock counted and not done
(`ownedunlock`), DisplayAlert answered at once, exec's Alert of the process recorded and not shown (`alertlog`:
e.g. the AN_SemCorrupt that exec raises for one ReleaseSemaphore too
many and would otherwise show later, at a random moment; a dead-end
alert stops the process, the session ends by its time limit),
recorded allocations and FreeMem of another size than allocated (a block
that another task frees, e.g. `input.device` the window data of a
requester, leaves the record, and the report names how many: `inject:
track: N allocations freed by another task`; self test `inject_track`; the
table is accessed under
Forbid);
with `doslist` whether the DOS list can be locked for writing after the
program (a read lock left behind is reported and released, so the
session goes on: `ridoslib-doslist-locked-at-end`);
with `freefill=XX` every block of the process is set to XX at its
FreeMem, as a memory checker does (a read after the FreeMem finds XX,
`animlib-freeanim-after-free`);
with `pad` 64 zeroed bytes behind every allocation, also a hunk of
LoadSeg, a FreeMem inside an allocation is reported and not done, and
one whose 64 bytes are no longer zero is reported (written behind); with
`guard` the 64 bytes get an address-dependent pattern instead, checked
at FreeMem and at the end: writes behind a block are reported; with
`pad=SIZE` or `guard=SIZE` SIZE bytes (decimal, up to 1048576) instead
of 64, chip memory too, so that a write far behind a block lands in
memory of the process (`guard=65536` for the up to 64768 bytes the
original writes behind a shape's data in
`shapeslib-anim-delta-bounds-nodlta`; every block costs SIZE bytes more;
self test `inject_padsize`); with
`guardseg` also 32 KB behind the hunk of the command itself, which is
otherwise loaded before the patches (a data block of a library overrun
at the end of a Blitz program, `freqlib-64-lines`; self test
`inject_guardseg`); for the
compiled programs with `runwrap=@INJECT@|...`) and reports what the
command leaves behind (library opens minus closes of the process, its
current directory and whether it unlocked the start lock; with
`libs=PATH` the directory PATH is in the `LIBS:` assign while the command
runs, for a library the Workbench does not have, e.g. the real
`req.library` of the rireqlib tests, `@REQLIB@` (`archive/aminet/ReqLib28`,
`cmake -P cmake/fetch-originals.cmake`; `file=libs/req.library|@REQLIB@`
stages it, the test is skipped without it); with
`cacheflush=NAME` whether the task that starts a process NAME flushed
the caches after its last AllocMem, paths still in
use); it also gives a program input while it runs: gadget clicks as
synthetic IntuiMessages (`click=TITLE/TEXT`, a `_` in TITLE or TEXT also
matches a blank, TITLE `*` any window that has the gadget, also one
without a title, which is then reported as `click window: "TITLE"`;
optionally while the DOS list is locked for writing; with `undobuf` it
reports whether a click changed the UndoBuffer pointers of the window's
string gadgets) and
several RAWKEY events in one call of
the input handlers at controlled times (`keys=`, an input handler with
a clock of its own). The `|` of `@INJECT@|...` only separates the helper
from its options; several options are separated by blanks
(`runwrap=@INJECT@|guardseg click=FQ/CANCEL`); the text after the `|`
reaches the command line as it is. A `|` between two options joins them
into one word, without a message: `openlibfail=graphics.library|track`
fails an OpenLibrary of the name `graphics.library|track`, and `track` is
not set. `wbrun` starts the compiler
(`wrap=@WBRUN@|...`) or a program (`runwrap=@WBRUN@|...`) like the
Workbench and reports the current directory at the end, how often the
process opened minus closed dos.library (`dosopen`: exec's OpenLibrary,
OldOpenLibrary and CloseLibrary are patched while it runs; the patches are
trampolines of `patchblock.h` in a block that is never freed, and the
removal waits for the tasks inside; self test `wbrun_race`: the option
`racehold` holds a helper process inside a patch while the patches are
removed, 0 calls inside after the removal; `wbrun_race_broken`:
`racehold=nowait` removes without waiting, the check must fail with 1 call
inside) and files left in use; with
`timeout=SEC` it waits at most SEC seconds for the reply and says
whether a tool that did not answer ended or still runs (self test
`wbrun_timeout` with `wbtool`, a tool that answers late or never;
`wbrunt` is `wbrun` with a default of 5 s, `runwrap=@WBRUNT@` starts the
program of a test like that: `regression/wbstartuplib-without-wbstartup`
and `-end`, a program without WBStartup. The Kickstart 3.1 ROM stops such
a program with the requester "Software Failure" (error 87000004, gadgets
"Suspend" and "Reboot"): at its first DOS call that waits for a packet
(the first test, `Lock_`: wbrun then waits for the end, the session ends by
the hang check), or, if it makes none, at its exit, when DOS frees a lock
(the second test: wbrun says "no reply, the process ended", the exit hook
has run, and the requester comes before that line). The launcher `reqtrap`
records the requester and answers "Suspend"; both tests expect that line.
Every test is its own emulator session, the suspended process and the
requester are gone with it);
with `freeseg` it overwrites and frees the seglist right after the reply, as
a memory checker would (a Blitz program
needs the command WBStartup, as from the real Workbench; what it
prints is lost), `userlib.c` is a library for
`blitz2:userlibs` (function `BugOrigUserLib`, token in
`userlib.tokens`). tedstub also runs menu items
(`menu=ID|ITEM|ANSWER`) and logs the busy pointer after them;
`run=ID|SOURCE|CONSOLE|PANIC` runs a source with COMPILE/RUN as from
the editor (the program in a process of its own created by blitz2, the stop requester
open; its console is the file CONSOLE, the output goes into the log),
optionally with !PANIC! hit PANIC ticks after the program started, and
logs the requesters left open;
`strbuf=N` sets the string buffer of the default options (strings
longer than 10240 bytes), `macrobuf=N` their macro buffer, `objbuf=N`
their object buffer, `libbuf=N` their libs buffer, `warnings=off|on|errors` their warnings setting
(word +24 of the `.xtra`; the compiler's default is on),
`max=LIB|N` the object maximum of the library number LIB (e.g. 160 =
bitmaplib: more BitMap objects);
`resident=ID|SOURCE|RESFILE` (up to 8) compiles SOURCE before the first
job with the start options, saves it as the resident RESFILE (Create
Resident) and enters RESFILE in the resident list of the default
options, so the test program is compiled with the residents
(`resident=ID|SOURCE|RESFILE|defaults`: SOURCE is compiled with the
default options, without the resident list, so `macrobuf=` and the other
settings apply to it too);
`job=ID|SOURCE|OUTPUT|DIR|keep` compiles SOURCE without loading options
(no `.xtra`, no defaults): the options and the residents stay as the
previous job left them, as TED compiles a source again without loading a
file (DIR may be empty, the source's directory; the log says `XTRA ID
kept`; `compiler-resident-const-redefine-cerr`);
`bitmap=BMAPMUL|GUARD` gives the compiler a bitmap of BMAPMUL bytes per
row with GUARD bytes before and after it and logs after every job the
progress calls, the stripe and the guards (`PROGRESS`, `STRIPE`,
`GUARD` lines, `shared/edstub/edstub.h`); `progress=on|off` (in the
order of the jobs, e.g. before a further `job=`) announces TED-C's
progress call to an original compiler or not (#980,
`compiler-racing-stripe-wide`; `tedstub-c` accepts it without effect:
the port's compiler always calls it). All as
`; @pass jobline=...`.

### Adding a test

*Adding a test of the old form* (a test whose program runs is written as
a test of the model instead: [Tests that judge
themselves](#tests-that-judge-themselves); no shared list, a glob finds
the files): two files in
an area directory (`compiler/`, `libs/` ...), named after the bug ID of
the issue: `ID.bas` (the program as text; in its header comment
`; @pass KEY=VALUE` for extra lines of the pass file, see
`tests/corpus/runner/corpus.h`: `file=`, `dir=`, `remove=`, `wrap=`,
`runwrap=`, `runargs=` (arguments of the program, a CLI start), `launcherargs=` (options
of the launcher: `-harden`, below),
`uae=KEY=VALUE` (a change of the emulator configuration), `jobline=`,
`floppy=N|SRC` (a disk image in drive DFN, cold boot, below),
`timeout=`, `runtime_errors=on`, `serial=on` (the remote end of the
serial tests on the emulated serial port, `tests/corpus/runner/serial.h`:
canned replies, among them `N` with a byte count and `S`, an XOFF that
holds the program's writes), `rtg=on` (the RTG variant of the emulator,
`amiga_emulation_rtg`: the uaegfx board and the Workbench hardfile with
its monitor, for a screen taller than the native modes), with `@USERLIB@`,
`@INJECT@`, `@WBRUN@`, `@CD_BLITZ2@`, `@TESTDATA@`, `@ANCIENT@` (the files of
ancient that `cmake/fetch-originals.cmake` fetches: real S404 data); `; @configs port` restricts the
configurations judged; `; @rwe NAME...` for the RWE userlibs, below) and `ID.expect` (the correct behaviour; a line
beginning with `[` is a section header, so the program's output must
not begin with `[`). Test
data (sounds, pictures, modules) is generated, not checked in: a
description `NAME.spec` in an area directory (`tools/mktestdata`:
bytes, words, longs, texts, labels, IFF chunks with their lengths filled
in; `tools/lib/mktestdata/mktestdata.h`) becomes
`build/<preset>/tests/bug-orig/testdata/NAME`, passed to the program
with `; @pass file=DEST|@TESTDATA@/NAME` (the program reads
`CORPUS:DEST`); NAME begins with the ID of the test. The exception is a
CD image for `uaescsi.device` (`; @pass uae=cdimage0=@TESTDATA@/NAME.cue,image`):
one image per library, shared by all its tests and named after the
library (`rwe/ricompactdisclib.cue.spec` with its tracks
`ricompactdisclib-t1.bin.spec`, `-t2.bin.spec`), so that the emulator
keeps one snapshot configuration for them. A further Blitz
source (e.g. the source of a resident) is a text `NAME.src`, tokenised
like `ID.bas` to `testdata/NAME`. The expectation is the correct
behaviour (from the documentation of the command or the issue), not
what the original does; the observation of the configurations
(`.../ID/run-XXXXXX/TAG/observation`, kept when the test fails) gives its format. Then record the original
(needs Amiberry and the CD): `cmake --preset amiga
-DBUG_ORIG_RECORD_FILTER=ID` and `cmake --build --preset amiga --target
bug-orig-record` write `ID.orig` next to `ID.expect` from two agreeing
runs; read it (it is what the original did; a line that varies gets a
wildcard with its reason, [Recorded originals](#recorded-originals)) and
commit it with the test. Run
`ctest --preset bug-orig -R bug_orig_ID`: an open bug comes out
REPRODUCED (not BROKEN: `ID.orig` shows the bug); check the
expectation if possible with a temporary fix in the port (then FIXED);
name the test in the issue. The commit that fixes the bug adds
`; @fixed-orig #N` to the header ([Fixed tests](#fixed-tests)); a header
line moves the program down one line, so a compile error line in the
expectation grows by one.

### Recorded originals

**Recorded originals** (`ID.orig`, next to `ID.bas` / `ID.drv`): the
observation of the original, committed, so that the tests need no session
of it; in the terms of the shared test model (`docs/testing.md`) the
`[orig]` value of the test, `ID.expect` the expected value (the
`[fixed #N]` value once the bug is fixed). Every bug-orig test of the
old form has one, open or fixed; port regression tests have none, and
neither has a test of the BASIC test model (`ID.test.bas`), whose
expectation is in its source and configuration: `bug-orig-record` never
runs or writes one. Format: the sections of
the observation as above (`[session]`, `[compile]`, `[run]`, `[blitz2]`,
`[log]`), raw, with a first line `# NOTE` that says which original it is
(blitz2 1.95 built from `blitz2.s`, or the CD's 2.10 for `; @rwe`
tests); the TED tests: `[state]` and `[problems]`
([bug-orig tests of TED](#bug-orig-tests-of-ted)). The normal run of an
open test judges `port` and `clib` against `ID.expect` (FIXED) and
`ID.orig` (REPRODUCED, else DIFFERS); the run of every test, open or
fixed, first checks that `ID.orig` does not meet `ID.expect` (BROKEN,
before any session). Only the sections of the expectation count, as with
a live reference. A test without `ID.orig` fails with exit status 2 and
the hint to record it.

**Varying lines.** A line that varies from run to run for a reason
outside the tested behaviour (an address, a time, the way a crash ends)
is a wildcard line of the expectation's kind (`*` at the end of a line,
`...` for any number of lines) directly behind a comment line
`# varies: REASON`; the wildcard covers only that line, and the comment is
no part of the section. A wildcard line without its reason, or a reason
without a wildcard line behind it, is an error of the runner (exit status
2, file and line; `bug_orig_wildcard_noreason`,
`bug_orig_ted_wildcard_noreason`). The lines are matched against the
port's observation as the lines of an expectation are (`bugorig.h`, the
matcher of `tools/lib/bugorigcmp`). Where a whole section varies with the
memory layout, the test pins the layout (`; @pass mount=BB2|@CD@`, as
`blitzcoplib-maxslice-zero` does) where that helps, and otherwise gets the
wildcard with its reason.

**The compare test** `bug_orig_record_ID` (label `originals`, preset
`originals` only; it needs the CD and the reference builds) runs the
original alone (pass key `record=check`, `ID-record.pass`) and compares
its observation with `ID.orig`, wildcard lines included: it fails naming
the section and the first differing line (`DIFFERS: [run] line 2:
recorded "...", observed "..."`) and writes no file of the source tree. It
detects a changed original (another CD) and a recording that is not
deterministic. `bug_orig_record_changed` and `bug_orig_ted_record_changed`
check it with a recorded original whose line was changed.

**A hanging original ends early.** A test whose `ID.orig` has
`[session]` `timeout` (the original hangs, or crashes into an alert that
reboots the machine, which then runs the job again and crashes again) would
wait the whole session limit (`BUG_ORIG_TIMEOUT`, 30 to 120 s) in the
compare test and in every recording run. The configure step therefore adds
the pass key `hang_after=N` (`BUG_ORIG_HANG_AFTER`, default 6 s, 0 = off) to
the passes of the compare test and the recording runs of such a test
(`bug_orig_record_ID`, `bug-orig-record`): the session ends as a timeout
when the job has changed no file of its volumes and of `TEST:` for N
seconds (`tools/lib/amiga_emulation/README.md`, "Session states"). What it
leaves is what a run to the limit leaves, because the hang is silent: the
alert of a crash stays about 10 s before the reboot, and the observation is
taken inside it. The sessions of the port and clib in the normal run have
a check of their own, below. A
test whose hang the recording does not know yet (no `ID.orig`) waits the
whole limit once. A test that computes silently for longer than N seconds
before it hangs would be cut early (the compare test then fails with the
differing section): such a test sets the key itself, `; @pass hang_after=N`
for the normal run, and a larger `BUG_ORIG_HANG_AFTER` for the recording.
The key is the pass file's (`corpus.h`, `hang_after=`).

**A hanging program ends early in the normal run.** The port's and clib's
sessions of the normal run (open, fixed and regression tests) get
`hang_after=N` with `hang_from=run` (`BUG_ORIG_RUN_HANG_AFTER`, default 8 s,
0 = off; not for a `run=off` test). The silence counts from the first program
run, from the file the gate or the first program creates
(`amiga_emulation_params.hang_arm`), never from the start of the job: the
compile is silent for long on a loaded host (23 s seen), and a session is
never ended in it. A program that hangs ends as a timeout after N seconds,
the observation of a run to the limit. A program that crashes (an untrapped
exception, a dead-end alert) ends its session by the crash check about 2 s
after the crash, before the silence ends it, with the observation `crash`
(the recorded `ID.orig` says `crash` where the original's wait was a crash;
the verdicts are those of a run to the limit). A compile that hangs keeps the
whole limit: no sign separates it from a slow compile. A program that
computes silently for longer than N seconds sets `; @pass hang_after=N`,
`; @pass hang_from=run` stays. The
verdict of every test is the same as with the limit alone (checked against all
tests of the preset `bug-orig`).


**Recording** is the build target `bug-orig-record` (not ALL, not a
test; `tests/bug-orig/record.cmake`):

```
cmake --preset amiga -DBUG_ORIG_RECORD_FILTER=ID1,ID2   # IDs or globs; empty: all
cmake --build --preset amiga --target bug-orig-record
git diff tests/bug-orig                                 # review
```

`BUG_ORIG_RECORD_FILTER` is a cache variable: an environment variable of
that name has no effect and is refused by the target; the target's comment
shows the active filter.

It runs the original twice per test (`corpusrun pass` / `tedab run` with
the pass key `record=write`, the observation into the build directory);
the second run has another memory layout: its Stack is 16384 bytes
larger (pass key `layout=stack` of corpusrun, `stack=` of tedab), so that
what the compiler, the program or TED allocate lies elsewhere, and nothing
else of the run changes. `results bug-orig-accept`
writes `ID.orig` only if both runs agree; otherwise it reports `test not
deterministic: ID` with the differing sections and lines and leaves the
file as it was, and the target fails at the end. The wildcard lines of
the committed file are kept where both runs match them and reported
where one does not; a line of the original that would read as a wildcard
is refused. The tests the filter leaves out are not touched, and a test
whose runs are skipped (no Amiberry, the reference build of an RWE
library missing: `ctest --preset originals -R rwe_refbuild`) is reported
as skipped. The proof of determinism is limited to the memory layout
(date, time and emulator timing are not varied). The orchestration is tested with fake runs (`bug_orig_record_target`), the
acceptance with files (`bug_orig_accept`). When the original is wrong in
a way that is not the bug, the test is not valid.

A **fixed test keeps its `ID.orig`**: configuring stops with an error
naming a test with the header `; @fixed-orig #N` (`.bas`) or the directive
`; @fixed-orig #N` (`.drv`, TED) that has none
(`tests/bug-orig/check-fixed-orig.cmake`; ctest
`bug_orig_fixed_orig_broken` checks the check on a fake tree,
`tests/bug-orig/selftest/fixed-orig/`). The marker's old name, the line
`; @fixed #N`, is refused the same way, with the new name (read as a
comment it would turn a fixed test into an open one; ctest
`bug_orig_fixed_old_name_broken`, `tests/bug-orig/selftest/fixed-old-name/`;
the directive `@fixed` of a TED script: `tedab` refuses it, ctests
`ted_ab_lint_fixed_wrong` and `bug_orig_ted_fixed_wrong_lint`); `results
fix-scope` still reads it, as the base of a run may be an older tree that
has it. Its compare test
`bug_orig_record_ID` runs in `originals` as an open test's does, and its
validity check (BROKEN) in every run (`bug_orig_fixed_equal_broken`,
`bug_orig_ted_fixed_equal_broken`).

### Fixed tests

**Fixed tests** (`; @fixed-orig #NNN` in the header of `ID.bas`, NNN the
issue of the bug; pass key `fixed=NNN`): the bug is fixed in the port.
The commit that fixes the bug adds the line and keeps `ID.orig` (the
`[orig]` side of the pair, compared with the original by
`bug_orig_record_ID` in `originals`; configuring stops if it is
missing). The test then has no reference session and uses nothing of
the CD (no `BB2:` volume, no
`blitz2:defaultdbug`; a test that needs them names them with
`; @pass mount=BB2|@CD@` or `; @pass defaultdbug=@CD_BLITZ2@/DEFAULTDBUG`
and is skipped without the CD); only `clib` (blitz2-c with the C
libraries, as the port ships) is judged, against the expectation alone:
FIXED, or REGRESSED (the configuration does not show the expected
behaviour: the fix is undone); before that its `ID.orig` must not meet
the expectation (BROKEN, as for an open test). The test passes only when it is FIXED
(exit status of `corpusrun pass`: 0 FIXED, 1 REGRESSED). A test that
checks a case the original already gets right (the boundary of a fix:
the longest text that still fits, a word offset that still fits) is no
fixed test, since its `ID.orig` would meet the expectation (BROKEN), but
a [port regression test](#port-regression-tests) whose comment names the
fix (e.g. `regression/compiler-object-index-below`, #939).
ctest `bug_orig_ID`
as before, label `emulator` only: it runs in the presets `emulator`
and `all`, not in `bug-orig`, and it is declared directly, not in the
order of the bug-orig tests (it passes, ctest learns its cost).
`ctest --preset all -N` lists it, `ctest --preset bug-orig -N` does not.

**An extension of the port**: a test of behaviour the port adds where
the original refuses or does something else, not of an original bug, is
a test of the BASIC test model with the key `extension = NNN` in its
`ID.test.toml` (NNN the issue of the extension; user decision
2026-11-23, change `bug-orig-basic-tests` D5a): its declared deviations
are what the original does instead, for the cells with the original's
part (`libs=cd` for a library), and are required (`extension` without
one is an error naming the test); it is judged and labelled like a test
with `fixed-orig` (the cells with that part pass with the deviations,
the others without; label `emulator`), and fix-scope counts the key as
the case `ID|extension||1 [fixed #NNN]`. At most one of `fixed-orig`,
`fixed` and `extension`. The first:
`libs/shapeslib-loadshape-anim-interleave.test.bas` (#1166, ANIM
interleaves that the original refuses with "Illegal ANIM interleave
value"). The old form has no marker for an extension.

### Moving a bug-orig test to the model

The instructions for the rounds that move the bug-orig tests whose
program runs from the old form (`ID.bas`, `ID.expect`, `ID.orig`, the
header `; @fixed-orig #N`) to the BASIC test model (change
`bug-orig-basic-tests`, design D2); written from the pilot round, which
moved six `libs/shapeslib-*` tests (`anim-frames-maximum`,
`loadshape-plane-step`, `-plane-64k`, `-depth-zero`, `-height-zero`,
`-width-zero`; all six are fixed bugs) and the extension
`shapeslib-loadshape-anim-interleave`. Not moved, for now: the TED tests (`.drv`), the tests whose correct
result is a compile result only (`.expect` without `[run]`), the
generated expression-matrix tests and a few single tests; they keep their
form, categorised in [docs/testing-old-form.md](../docs/testing-old-form.md). Read [Tests that judge
themselves](#tests-that-judge-themselves) first, and the moved tests as
examples (`libs/shapeslib-*.test.bas` with their `.test.toml`).

**What the old files become.** The test keeps its ID (the file names
`ID.test.bas`, `ID.test.toml`; the ctest names change from `bug_orig_ID`
and `bug_orig_record_ID` to `bug_orig_ID__CASE` and
`bug_orig_ID__CASE_originals`). `ID.bas`, `ID.expect` and `ID.orig` are
removed in the same commit that adds the new files, so that the test is
never in both forms (the registration would take the old one).

| In the old form | In the model |
|---|---|
| the header's "Here ... Correct ..." text | the header comment stays; "Here" becomes the setup of the case (data the program builds, `!Require` for what must hold before the act), "Correct" the checks |
| the program's statements | batch init (data every case reads), one case per behaviour, procedures; the data file the program builds is written in the batch init or in the setup of the case |
| `ID.expect`, `[run]` | every printed observation that the expectation judged becomes a check (`!CheckEq`, `!CheckStrEq` ...) with the value of the expectation, named; a line that only marks progress ("before", "after") is dropped, or kept as `!Check{0,"after"}` that the configuration expects to be `not-run` |
| `ID.expect`, `rc=N`, `[session]`, `REQUESTER:` | the assertions `rc`, `session`, `requester` (defaults: `rc == 0`, no requester, the case and the run end); an expected runtime error is announced with `!ExpectError` |
| `ID.orig`, the lines that differ from `ID.expect` | declared deviations in `[deviations."libs=cd"]` (a library bug) or `compiler=orig195` (a compiler bug), see below |
| `; @fixed-orig #N` | `fixed-orig = N` (another bug than an original one: `fixed = N`; an extension of the port: `extension = N`) in `ID.test.toml`; the checks and the deviations stay as they are |
| `; @configs clib` | the `tests.toml` of the directory: `exclude = ["compiler=orig195,libs=clib"]` and `[matrix]` with `compiler = ["port", "orig195"]`, `libs = ["cd", "clib"]` (`libs/tests.toml`): the cells `port,cd`, `port,clib` and `orig195,cd` |
| `; @pass runwrap=@INJECT@\|pad` | `pad = "on"` |
| `; @pass runwrap=@INJECT@\|OPTIONS` | `runwrap = "@INJECT@\|OPTIONS"` |
| `; @pass file=DEST\|SRC`, `dirs=`, `remove=`, `mount=`, `floppy=` | `files`, `dirs`, `remove`, `mount`, `floppy` (the same values, a list of strings) |
| `; @pass timeout=N`, `hang_after=N`, `crash_grace=N`, `crash_check=off`, `end_on_alert=any`, `runtime_errors=on`, `serial=on`, `rtg=on`, `uae=`, `jobline=`, `runargs=`, `launcherargs=` | `timeout`, `hang-after`, `crash-grace`, `crash-check = "off"`, `end-on-alert = "any"`, `runtime-errors = "on"`, `serial`, `rtg`, `uae`, `jobline`, `runargs`, `launcherargs` |
| `; @rwe NAME...` | `rwe = ["NAME", ...]` |
| `; @pass jobline=run=r001\|CORPUS:src/ID.bb2\|RAM:con` (the program run from the editor) | `editor-run = "on"`: the driver runs from the editor instead of from the shell; the old shell run (`runargs` and a `NumPars` branch that only printed a line) goes; `[log]`'s `OUTPUT r001 ...` lines become `output`, the console of the run |
| `; @pass defaultdbug=PATH` | `defaultdbug = "PATH"` (with `editor-run = "on"`) |
| `; @pass jobline=job=j001\|CORPUS:src/ID.bb2\|...` (the test's own source again) | `jobline = ["job=j001\|@DRIVER@\|..."]` |
| `[blitz2]`, the `inject:` lines of a compiler run through inject (`wrap=@INJECT@\|...`) | `"compile.inject" = "== \"inject: rc=0\ninject: ...\n\""` (or `contains`); the deviation the `.orig`'s lines |
| `[log]`, lines of tedstub's log | `"compile.log" = "contains \"LINE\nLINE\n\""`: one `contains` over the consecutive lines (TOML `\n` and `\t`); `RESULT ID ok SIZE` is `RESULT ID ok` there (the size removed), a line that holds an address cannot be inside it; the lines of several jobs: one `"compile.log.JOB" = "contains ..."` per job |
| `CORPUS:src/bNNN.bb2` in a `jobline` element (a data source's staged source) | `@DATA:FILE@` (`FILE` the data source in `[data]`) |

**What the cells are.** The old test judged the port with the C libraries
(`clib`: against the expectation) and, in the compare test, the original
alone (the compiler 1.95 with the CD's libraries) against `ID.orig`. The
model runs the same program in the cells of the matrix: `orig195,cd` is
the recorded original, `port,clib` the port, and `port,cd` is new (the
port's compiler with the original's libraries; it shows whether the bug is
in the library, not the compiler). Everything the test has to say about
the original is declared for the cells with the original's faulty part
(`libs=cd`, they form the side `originals`, label `originals`); the other
cells must pass without any deviation. The deviations replace the
default assertion of their query in those cells; the further ones
(`.actual`) validate the value of the failing check.

**Which deviation a difference of the `.orig` becomes.** Compare the run
section of `ID.orig` with that of `ID.expect` line by line; each
difference is one declared deviation, and nothing else of the `.orig` is
carried over (the session log of the batch run and the `[blitz2]`
section describe the environment):

| The `.orig` shows | The deviation |
|---|---|
| another value in a line a check judges | `"check.CASE.NAME" = "== fail"` and `"check.CASE.NAME.actual" = "== VALUE"` (the number the original printed; `$` for hex); a string: `== "TEXT"`; a value that varies: `matches "PATTERN"` (`*` any characters, `#` a number) |
| a check passes in the original, though the program is wrong | no deviation of its own; the bug shows in another check or in `output` |
| an `inject:` line (`guard`, `pad`: written behind an allocation) | `inject = "contains \"written behind an allocation of 8 bytes\""` in the cells with the CD's libraries, `inject = "not contains \"inject: guard\""` in `[asserts]` for all the others (the query `inject` holds inject's report lines when the program runs through inject; `output` keeps them too, so an older test that asserts them on `output` stays valid) |
| a `REQUESTER:` line, a runtime error the correct run does not have | `requester` (`contains`, `matches`, `count`) |
| another runtime error than the one the port announces with `!ExpectError`, or none | the announcement named (`!ExpectError{"MESSAGE","refused"}`) and declared failed for the original, `"check.CASE.refused" = "== fail"`, with its `requester` (`contains "OTHER MESSAGE"`, or `count == 0`) and the end it then has (`"end.case" = "not exists"`, `rc`) |
| the program ends early, hangs or crashes | `"end.case" = "not exists"` (and `end.run`), `session = "== timeout"` or `"== halt"`, `rc`; the checks behind the crash count as not run, so name the checks before it and leave the others to the default (not-run checks are not failures); if the end is a consequence of corrupted memory (a wild write or copy, a jump into data, a free of memory the program does not own), the general abnormal end `abnormal = ["any"]` of "An original that corrupts memory" under Alternative ends instead: its end is not defined |
| an end that varies with the memory layout (returns or hangs, a crash or not) | `[ends."libs=cd"]` with a `reason` and one named alternative per end, each a list of `QUERY PREDICATE` (`returns = ["session == done", "rc == 0", ...]`, `hangs = ["session == timeout", "rc not exists", "end.case not exists", "end.run not exists"]`) |
| a line only a `# varies:` wildcard matched | the pattern of the validator, or, if the line is not the tested behaviour, no assertion about it |

A test of a compiler bug whose cause is in a library (the compiler
calls the library the same way in every cell) declares its deviations by
`libs=cd`, not `compiler=...`: the cells `port,cd` and `orig195,cd` then
show them and the port's own library does not
(`compiler-pow-negative-base`, #1189).

**An open bug.** A test without `fixed-orig`/`fixed`/`extension` is an open
bug: the cells without the original's faulty part (`port,clib`) are judged
like the cells with it, they must show exactly the declared deviations
(REPRODUCED, label `bug-orig`, so `ctest --preset bug-orig -R ID`), and
a cell that passes all its checks fails the test ("passes without a fixed
issue"). So an open bug's move is checked by running `ctest --preset
bug-orig -R bug_orig_ID` and `ctest --preset originals -R
bug_orig_ID`: both REPRODUCED, never BROKEN, and the deviations of
`libs=cd` are the lines of the old `.orig`. The side port fails with it
on purpose (exit status 1 of `corpusrun case`, preset `bug-orig`); the
side originals passes (exit status 0, `REPRODUCED (as declared, side
originals)`), since the original showing its bug is what it must do. A
cell of the side originals that does not show its declared deviations
fails that side too. The test has no `fixed-orig`; the fix commit adds that one key
([Fixed tests](#fixed-tests)). A bug-orig test without any deviation is
BROKEN. (The pilot moved fixed bugs only; the open-bug path is the
runner's `testjudge` rule, host test `testjudge`, "an open original
bug".) A test of an open bug fails on purpose, so it takes its place in
the [order of the bug-orig tests](#order-of-the-bug-orig-tests) by a
`COST` the registration gives it (the sum of its cells' session limits);
it needs no `cost` key.

**What happens at the fix.** Nothing else of the test changes: the key
`fixed-orig = N` is added, the case then carries the label `emulator`
and runs in `all`; fix-scope reports exactly one case, `ID|fixed-orig||1
[fixed #N]`. A moved test is already in that state when its bug is
already fixed: set the key at once, as the pilot did, and run the three
cells.

**The pitfalls the pilot met.**

* **Output-only observation.** The old tests print lines and the
  expectation judges the text. Print nothing: read the value into a
  variable and check it, with the name of the line ("behind", "shape_width").
  The 64 bytes that the old test printed as a hex string are one
  `!CheckStrEq` of the whole string (128 characters were not cut); the runs
  of a guard area ("guard 000000AA x 40000") likewise one string built by
  the program.
* **An error that is the correct result.** The old test catches it with
  `SetErr` and prints from the handler, then `End`. The pilot keeps that
  form where the state after the error is the observation (the shape is
  still empty): the handler holds the checks and `End`; the case never
  reaches its end entry, so the file says `[asserts] "end.case" = "not
  exists"`, and a check behind the faulty statement
  (`!Check{0,"not_refused"}`, reached only if no error is raised) is
  asserted `"== not-run"`. Where only the error matters use
  `!ExpectError{"MESSAGE","NAME"}` and `runtime-errors = "on"`
  (`tests/blitz2/array-index-div0`); the case ends in the requester, which
  the runner matches. `!ExpectError` stays in the test for the port also
  when the original shows another error (here "Can't Read File" instead
  of "Illegal Shape Depth") or none: the named announcement is the query
  `check.CASE.NAME` (`ok` the error came, `fail` it did not, `not-run`),
  and the cells with the original's faulty part declare it
  `"check.CASE.NAME" = "== fail"` with the original's `requester`
  (`tests/blitz2/selftest/model-expect-error.test.toml`). After an
  announced error the runner lets the case go on (the port's `end.case`
  exists), but the original's error is an unannounced requester that ends
  the program: its deviation needs `"end.case" = "not exists"` (and `rc`
  where the end differs). The form without
  `!ExpectError` (the requester, `end.case` and the check behind the
  faulty statement spelled out) is only for a case where the port itself
  raises no error.
* **The cells of a side share one emulator session**, so `RAM:` and the
  memory. A file the test writes goes to `CORPUS:` (each cell has its
  own `CORPUS:`), not to `RAM:`: the CD's libraries leave the file behind
  after their error, it stays in the shared `RAM:`, and the next cell cannot
  write it (the first run of the pilot failed that way: the precondition
  "file_written" was broken in `orig195,cd`; with `CORPUS:` it passed). An original that writes far behind a
  block (`plane-64k`: 66560 bytes behind a block of 1032) wrecks the
  memory of the session, and a second cell with the CD's libraries ends in a
  Software Failure. Give such cells a session of their own:
  `isolate = ["libs=cd"]` (or `isolate = "on"` for every cell) in the
  `.test.toml`, with the reason in a comment; their memory and `RAM:` are
  then shared with no other cell's program. The same setting avoids the
  double run when the first cell with the CD's libraries hangs (the hang
  ends the shared session, and the second cell runs again), and keeps a
  state the original leaks (an open font that stays in the session's
  list, `fontlib-loadblitzfont-not-closed`) out of the next cell. Cells whose bug writes only a
  few bytes (the three `-zero` tests) can stay together. A cell whose
  compiler or program hangs, crashes, halts the CPU, keeps the blitter
  owned (`OwnBlitter`) or leaves memory contents behind needs `isolate`
  for the other cells' sake; so does a test in which every cell halts
  (`isolate = "on"`).
* **Helpers and their output.** `runwrap = "@INJECT@|guard"` runs the
  program through inject; its report lines (`inject: rc=0`, `inject: guard:
  written behind ...`) are the query `inject` of the assertions, and stay
  in the `output` of the run (the pilot asserted them on `output`, which
  stays valid). Assert on `inject`. Of a cell that does not run through
  inject the query is not captured, and an assertion on it fails so. The
  old expectation's line `inject: rc=0` is no check of the new test:
  assert the guard line only.
* **Cases are subroutines.** `Dim` and top-level statements do not stand
  outside the blocks: arrays and the setup go into the case (or the batch
  init), helpers (`Statement`, `Function`) stay outside. Cases share the
  globals; each sets up what it uses. Arrays that a helper `Function`
  uses and `Data` do not go into a case ([Writing a test
  source](#writing-a-test-source)).
* **A test whose bug does not show in a check.** `shapeslib-loadshape-width-zero`
  prints the same shape width with the original; only inject's guard line
  differs. It keeps the check (it is the observation the old test judged)
  and declares the `output` deviation alone: a deviation is required, a
  failing check is not.
* **Lines that vary (`# varies:`).** A wildcard line of the `.orig` is a
  value that depends on the memory layout (an address, the memory the bug
  points into). In `anim-frames-maximum` the 128 hex digits of the memory
  behind the shape table hold addresses from the 33rd digit on: the validator
  `"check.anim_into_last_shape.behind.actual" = "matches
  \"00100004000100020102000000000001*\""` takes the stable first part. A
  `.orig` that is a crash, a stray return code or a different ending
  depending on the layout (`blitzoslib-selectbox-range`, #82;
  `rigtmenulib-createmenustrip-unchecked`, #689: "returns or hangs
  depending on the memory behind the table") has an end that varies:
  declare its ends as named alternatives in `[ends."libs=cd"]`, with the
  required `reason` and one alternative per end, each a list of `QUERY
  PREDICATE` that must hold wholly (`returns = ["session == done", "rc ==
  0", "end.case exists", "end.run exists"]`, `hangs = ["session ==
  timeout", "rc not exists", "end.case not exists", "end.run not
  exists"]`; the queries an alternative names leave the other assertions
  and the defaults, so name every one the end changes); the report names
  the alternative that held (`tests/blitz2/selftest/model-varying-end`).
  An end that no such set describes is still reported, not weakened:
  the alternatives are stricter than the old wildcard lines, keep them
  so.
* **An original that corrupts memory** (a wild write or copy, a jump into
  data, a free of memory it does not own) has no defined end: its test
  declares the general abnormal end `abnormal = ["any"]` of "Alternative ends"
  ("An original that corrupts memory"), not a requester text, a halt or a
  single timeout. A specific end stays only where the end is the bug
  itself (an odd address, a V36 call on Kickstart 1.3, a loop that never
  ends).
* **Hang tests.** A program that hangs ends by the hang check
  (`hang-after`, at least 1, the runner's default 8 s of silence; `timeout` the
  limit; a hang during the compile keeps the whole `timeout`, the check
  does not apply there): the deviation is `session = "== timeout"` and the missing end
  entry; the checks behind it are not run. Set `hang-after`/`timeout` in
  the test's configuration where the old one had `; @pass
  hang_after=`/`timeout=`. Declare `session == timeout` only for a
  program that really hangs. A program that crashes (the guru, "Software
  Failure", a dead-end alert) ends by the crash check about 2 s after the
  crash: declare `session = "== crash"` (and, where the crash is the bug
  itself, `crash.vector` or `crash.alert`); a job that goes on after a
  crash (a child crashed, the program waits suspended and the job runs
  on) sets `crash-check = "off"` and keeps its old end; one that waits at
  a recoverable alert's requester sets `end-on-alert = "any"`.
* **Slow originals.** The old form had no hang check unless the `.orig`
  said timeout; the model ends a run after 8 s without output. An
  original that computes for longer (`stringfunclib-mid-overflow` copies
  2 GB; `menuslib-menuchecked-sub-loops` walks about 2^32 reads for
  item 1, subitem 1) needs `hang-after` and `timeout` above its time, and
  then declares only the check that differs. A test that is merely slow
  under load gets a `hang-after` margin (`seriallib-closeserial-abortio`:
  30 s; alone it takes 4 s, but a loaded host went silent for more than
  8 s once).
* **A crashed original loses result lines.** The result file is
  buffered; after a crash a check that ran can show as `not-run`. A check
  that a crash can hide is asserted `!= ok` instead of a fixed verdict
  (`palettelib-stopcycle-cycon`, check `second_cycle`).
* **`macrobuf` larger than 8192.** The original compiler hangs at its
  exit with a larger size: it frees its macro buffer with that size and
  corrupts exec's free list (#336), so the originals side of such a test
  shows `session == timeout` (with `isolate` and a `timeout` of its own);
  a smaller size only leaks the rest of the buffer and ends normally. The
  port is fixed. The old observation "Macro too Big" is not
  reproducible in the model: that message and the compile hang (alert
  8100 0005) are one memory-dependent original bug (#965), at the default
  size too, so a deviation on the compile result (`compile == none`) is
  that bug's outcome, not the buffer's.
* **An original that does not compile.** `compile = "contains \"Syntax
  Error\""` declares the original's compile error for the cells that
  show it (`brexxlib-playwait-noarg`).
* **Selectors and keys the declarations use.** A deviation table takes
  `compiler=` selectors too (`[deviations."compiler=port,libs=cd"]`,
  `[deviations."compiler=orig195"]`) for cells of one side whose end
  differs by code layout, and `[asserts."libs=clib"]` limits an assert
  to those cells. The alternatives of `[ends]` cannot name `inject`: use
  `output contains`. `jobline` is a list of strings (`["strbuf=150000"]`),
  as the other list keys.
* **A check named only by its `.actual`** (`"check.CASE.NAME.actual"`
  without `"check.CASE.NAME" = "== fail"`) is not required to pass or
  fail: a mutation check of the deviations removes both lines.
* **The original's end follows the link layout.** What an original does
  after its bug (returns, hangs, crashes at the exit) can depend on what
  the linker places behind the faulty library, which is the layout of the
  test program including `testlib` and the driver
  (`wbstartuplib-clistring-overflow`: the 52 bytes beyond the argument
  buffer land in the head of the next library; the original crashes at its
  start). A change of `testlib` or the driver can change such an end, so
  the declaration names this in its `reason`.
* **Tests that start themselves.** An old test that runs its own
  executable as a child process (`dos Execute` of itself with an argument
  or redirected input, a second program at once) cannot be written as a
  model case with itself as the child: the model's program is the
  driver, so a child would run the whole driver again. It moves with a
  child program of its own, see **A test that starts a program** below;
  do not rebuild it with a workaround (an argument given as the cell's
  `runargs` instead of a child changes the observation).
* **A result that depends on the program's layout or a source line.**
  The driver's code changes the layout (the end address, the first
  library, the last code-generating statement) and the source line
  numbers, so an original whose result depends on them (an error line, an
  address, a size) cannot be declared as its old value: the test can
  declare only `!=` the correct value in the cells with the faulty part.
  Where that observation is the point of the test, it uses a child
  program (`ID.test/`, `!RunProgram`: the child is compiled alone, without
  the driver) or stays in the old form.
* **Prev comparison.** The `_prev` tests of the model (`PREFIX_ID_prev`)
  exist for the tests of `tests/blitz2`, and in `tests/bug-orig` for
  `compiler/` and `regression/compiler-*` only
  ([The prev build](#the-prev-build)): a moved `libs/` test has none, as
  the old one had none (the library files are compared byte by byte).
  Nothing to do for a `libs/` move; a `compiler/` move gets the `_prev`
  test from the registration and needs a `PREV_INTENDED` entry only if its
  driver differs from prev's.
* **fix-scope.** A move is no fix: `cmake --build --preset amiga --target
  fix-scope` lists every case of the old test as removed and every check,
  key and deviation of the new one as added (the pilot: 68 removed,
  70 added, nothing changed in place) and fails without a `Fixes #N`
  line; name the moved tests in the commit message instead. A case the
  move changes in place (an old case with the same key whose value
  differs) is the one to look at.
* **A test that starts a program.** An old test whose program runs
  itself as a child (`NumPars`, `Par$`, dos `Execute` of its own name from
  `GetProgramName`) moves with its child as test-local data: the child's
  part of the program becomes `ID.test/child.bas` (the action
  `basic-compile` in the table `data`; a file it reads becomes a `copy`
  file), and the case starts it with `*r.TLRun=!RunProgram{"@TESTDIR@/child
  <NIL:","child"}` ([A started program](#a-started-program)). The child
  prints as before; the case checks `*r\rc` and `*r\printed` (the whole
  output as one `!CheckStrEq`, the shell's line `CMD failed returncode N`
  included), and the deviations declare the original's values with
  `.actual`. The child's requesters, crash or hang are the case's: its
  `requester`, and for a child that does not return `"run.CASE.child" =
  "== open"` with `run.CASE.child.output`, `session`, `end.case`. What the
  parent did around the start (a patched exec version, a moved VBR, a
  trap vector of its own, a second program in the background with `Run`)
  stays in the case around the `!RunProgram`; assembler and its data
  stand in the case behind a `Goto`. On Kickstart 1.x the system gives no
  return code (`*r\rcknown` 0). The moved examples:
  `libs/editlib-edit-eof` (input from `NIL:`), `libs/rundebuglib-ctrlc-edit`
  (input from a `copy` file, return code 20), `libs/rundebuglib-supertrap-d0-lost`
  (a trap handler of the case), `libs/rundebuglib-two-programs` (a second
  child in the background; the original's run stays open),
  `libs/palettelib-make4bitrgbs-lowbyte` (exec's version patched),
  `libs/multi-68010-vbr` (Kickstart 1.3, the original's child crashes) and
  the case `end_of_program_run` of `libs/rundebuglib-printerr-numeric-code`
  (a child that runs off its end).

**A `regression/` test** (a bug of the port, [Port regression
tests](#port-regression-tests)) moves like the others, with these
differences: the directory has no `tests.toml` and the test needs no
declared deviation (there is no original to deviate; the cells are the
port's with the C libraries); the ctest prefix is `regression_`
(`regression_ID__CASE`), and a compiler test (`regression/compiler-*`)
also gets `regression_ID_prev` ([The prev build](#the-prev-build)).

**An RWE userlib test** (`tests/bug-orig/rwe/`, [A bug of an RWE
userlib](#a-bug-of-an-rwe-userlib)) takes its matrix from
`tests/bug-orig/rwe/tests.toml`: `compiler` `port` and `orig210` (the CD's
blitz2 2.10; 1.95 never loads a library of `blitz2:userlibs/DIR`, #2),
`libs` `cd` and `clib`, the cell `orig210,clib` excluded. The test sets
`rwe = ["LIB", ...]` (the libraries the program uses). The cell `port,cd`
runs the C build of the user library and must pass like `port,clib`, so
the deviations are declared for `compiler=orig210`, not for `libs=cd`.
The cells with the original compiler need the fixture `rwe_refbuild`
(the reference build of the library; the registration requires it for
every `orig210` cell, `cmake/basic-test-model.cmake`).

**Checklist for a move.**

1. Read the old test (`.bas` header, `.expect`, `.orig`) and the issue:
   what is the bug, which side shows it, is it fixed (`; @fixed-orig #N`)?
2. Write `ID.test.bas`: header comment, procedures, batch init,
   case(s); one named check per judged value, with the value of the
   `.expect`; `!Require` for the setup; files to `CORPUS:`.
3. Write `ID.test.toml`: `fixed-orig = N` (fixed) or nothing (open), the
   run settings of the old header, the assertions the test needs, the
   deviations of `libs=cd` / `compiler=orig195` from the difference of
   `.orig` and `.expect`. Settings that every test of the directory has go
   to its `tests.toml`.
4. `git rm` the `.bas`, `.expect`, `.orig` of the test (and move
   `NAME.spec` data files only if they were the test's: they stay where
   they are, the key `files` names them as before). The old test's lines
   in `tests/data/test-costs.txt` can stay: the build ignores entries of
   tests that do not exist, and the next full refresh drops them
   ([The measured COST](#the-measured-cost)).
5. Build (the registration lists the new tests; `ctest -N -R ID`), run
   `ctest --preset all -R ID` and `ctest --preset originals -R ID`: all
   cells pass (a fixed test), or, for an open bug, `ctest --preset
   bug-orig -R ID` shows REPRODUCED. Run them twice.
6. The check on broken input: change an expected value and a validator
   (a wrong value after `== `, a wrong text in `contains`) and see the
   `all` cell, respectively the `originals` cell, fail naming the
   assertion; restore.
7. `cmake --build --preset amiga --target fix-scope`: only the old
   cases removed and the new ones added; `ctest --preset host`; a build
   without warnings.
8. One commit per round topic: the new files and the removed ones
   together; the message names the tests and any cell left out.

### A bug of an RWE userlib

*A bug of an RWE userlib* (`libs/userlibs/rwe/NAME.c`): the same, in
`tests/bug-orig/rwe/ID.bas` with the header line `; @rwe NAME...` (the
libraries the program uses, e.g. also one that NAME calls). The
"original" is the library's reference (`RWE_LIBS`: the CD's or
AmiBlitz3's binary, or the reference build `rwe_refbuild` - then the
test requires that fixture, ctest runs it first, about 20 s): ref is
blitz2 2.10 of the CD (1.95 never loads a library of
`blitz2:userlibs/DIR`, #2) with the CD's libraries and the reference
in `blitz2:userlibs/rwe/`; port (blitz2-c, the CD's libraries) and clib
(blitz2-c with the acidlibs/deflibs of the library's variant,
`variants/rwe-1999`) get the C build there (the pass file's
`file=DEST|SRC|TAG`: a file for one configuration). The source is
tokenised with a token list of blitz2-c, that variant and the named
libraries (`bbsrc tokens`, `tests/bug-orig/tokens/ID.txt` in the build
directory). The libraries of one test must have the same variant
(rievallib has its own, `rwe-1999-eval`, whose polylib number the CD's
acidlibs give to polylib: its tests need a ref with other acidlibs,
not done yet).

### A bug on a 68000/68010 or Kickstart 1.x or 2.x

*A bug that only shows on a 68000/68010 or Kickstart 1.x or 2.x*: the
header line `; @machine NAME` (pass key `machine=`) runs every
configuration on that machine, `a500` (68000, Kickstart 1.3, Workbench
1.3.5), `a500-68010` (`AMIGA-EMULATION-SETUP.md`, "A500 machine"),
`a500-204` (68000, Kickstart 2.04, Workbench 2.1; "A500+ machine") or
`a600` (68000, Kickstart 3.1); compiler and program run there, as on
the A1200 (e.g. `libs/multi-68010-vbr`, #42;
`rwe/risortlib-finit-closelibrary-unchecked`, #824). Several names,
`; @machine a500 a500-204 a1200`, run the same test on each machine: one
ctest per machine, `NAME_MACHINE` (`-` as `_`, e.g.
`bug_orig_ID_a500_204`), each with its own pass file and work directory
`ID-MACHINE`, all judged against the one `ID.expect`; the recorded
original (`ID.orig`, its compare test `bug_orig_record_ID_MACHINE` and
the recording runs) is that of the first machine, so a test whose
original behaves differently per machine needs a file per machine
instead (`tests/bug-orig/machines.cmake`; its test `bug_orig_machines`
with broken input: a bad name, a name twice, no name; and the self test
`regression_selftest_machines_a1200`/`_a500_204`). On Kickstart 2.x
(`a500-204`) everything of the A1200 runs: the session script in 2.0
syntax, the gate of corpus_req, `@INJECT@`, `@WBRUN@`, the snapshot
mode, the reference blitz2 1.95 and the CD's 2.10 (checked 2026-11-20);
not what needs Workbench 3.0 or newer. On
Kickstart 1.x the session script is in AmigaDOS 1.3 syntax (the
redirection right behind the command name; no `$RC` and no `>>`:
`rcput` - `tests/corpus/amiga/rcput.c` - appends the `rc=N` of the
command before), tedstub (with the edstub frame) uses only Kickstart
1.2 functions, and `reqtrap` patches only AutoRequest there and calls
the program itself (LoadSeg, as the 1.3 CLI calls a command: only
machine code programs, not the BCPL commands of `C:`). reqtrap and
rcput are linked with libnix13 and libgcc (libnix20, the toolchain's
default, does not start on Kickstart 1.x); `cmake/checklink-ks13.cmake`
checks their link maps after every link like blitz2's (ctest
`corpus_helpers_checklink_broken`). The reference blitz2 1.95 and the
reference TED 1.1 are assembled with `-kick1hunks` (HUNK_RELOC32:
Kickstart 1.x's LoadSeg knows no HUNK_DREL32). Not there on Kickstart 1.x: `gate=`
(reqclosetest, reqclose), `@INJECT@`, `@WBRUN@` (V36 functions).
blitz2-c starts there since #936 (linked with libnix13). A crash on Kickstart 1.3 ends in the requester
"Software error - task held", which reqtrap answers with Cancel: a
Guru that waits for the mouse, the session runs into its timeout.

**The handlers of reqtrap** (`tests/corpus/amiga/ctxwrite.h`). The
hardening below is an option: `reqtrap -harden COMMAND ...` (the first
argument; `reqclose` the same) and `inject ctxwrite alerts ...`
(with `alerts` or `alertlog`). Without it the tools behave as they did
before the hardening: no writer process (nothing is allocated before the
program runs, so the memory layout of a run is that of the program alone,
which the recorded originals depend on), every handler writes its line in
the context of the caller and every requester gets the rightmost answer
(0; `AutoRequest` FALSE), also "Software Failure" ("Reboot", which halts
the machine); the guard against a re-entry works only with the writer (it
needs the writer's message, so it is part of the option). The corpus
runner passes the launcher option with the pass key `launcherargs=-harden`
(`CORPUS:run -harden ...`; the two `regression/wbstartuplib-without-wbstartup*`
tests set it with `; @pass launcherargs=-harden`), `reqtrap-test.cmake` with
`-DLAUNCHER_ARGS=-harden`. Use it for a test that starts a program the
Workbench way without WBStartup (wbrun) or that needs the requester
"Software Failure" answered; a test without it sees the old output and
layout.

With the option: a handler
runs in the context of the task that raises the requester, and that can
be inside DOS: a program that leaves its WBStartup message in its process
port gets the requester "Software Failure" from the packet wait of its
next DOS call (or of its exit), and every DOS call of the handler (a
`Write`) takes that message for a late reply again and raises the
requester again, every level costing about 360 bytes of stack, until the
CPU halts. The handlers therefore make no DOS call: they collect the
line in memory and send it to the writer, a process of reqtrap
(priority 1), with a message and wait for the reply with exec calls only,
so that the order of the lines against the output of the program stays
(the writer is not started on Kickstart 1.x, where the command runs in
reqtrap's own process and the handler writes itself). A task that is
already inside a handler, and the writer itself, record nothing and are
counted (`reqtrap: N requesters not recorded (a task already inside
one)` at the end). The requester "Software Failure" is answered with
"Suspend" (`-> answered 1`): "Reboot", the rightmost gadget the other
requesters get, halts the machine, "Suspend" stops only the process.
`reqclose` is the same program (checked: its closer process makes its
DOS calls in its own process, never in the context of the program).
`inject` had handlers of the same kind, the alert patches (`alerts`:
DisplayAlert answered at once, `alertlog`: the dead-end alert of exec): they
write through the same writer, started only with the option `ctxwrite` (a
line `inject: N alerts not recorded ...` at the end if any was skipped;
without it they write in the caller, as before);
its other patches only count and write at the end. The writer takes the
signal SIGB_SINGLE when the task has no free signal left (`signals`).
Tests (label `emulator`, `reqtraptest`: a helper process with an unreplied
message in its port calls `Lock`): `reqtrap_stray` and `reqclose_stray` (one
`REQUESTER:` line, answered 1, then the helper is stopped inside `Lock`; all
with `-harden`),
`reqtrap_stray_broken` (`reqtrapdirect`: reqtrap built with `-DCW_DIRECT`,
the old handlers, the caller writes, at most 2 levels deep: the line comes
twice and the count of the one not recorded, what the check for one line
must not accept); `inject_alert_stray` (`reqtraptest alert` as the COMMAND
of inject, which has the unreplied message in its own port while it calls
DisplayAlert: the line of the alert, then the program's, no requester) and
`inject_alert_stray_broken` (`injectdirect`, the old patch: the alert line,
then the requester that reqtrap answers with "Suspend", the process stays
suspended, the run ends by its time limit of 20 s, which that test expects).

**The patches of reqtrap and teddrive** (`tests/corpus/amiga/patchblock.h`,
one source for both). Both patch system functions for the time of a run
(AutoRequest and EasyRequestArgs; CloseWindow and dos Open), and a task
that is inside a patch when it is removed must not run into the freed
memory of the tool. The stub of every patch and the data it uses (the
ring of closed windows teddrive reads) are therefore copied into an
`AllocMem` block that is never freed (about 100 bytes per run) in chip
memory: the programs under the tool take public (fast or slow) memory, and
a block there would shift every address of the program, with the cycle
counts of the perf tests (cycle-exact) and the garbage and the allocation
order that recorded original bugs depend on; every call
counts itself in before it looks at the stub's `active` flag, and the
removal clears `active`, restores the vector and waits (up to 10 s) for the
calls still inside; later calls jump to the original function. Tests:
`patchblock` (label `emulator`, `patchblocktest`: a helper process of a
higher priority is inside a patched `Delay` while the main process removes
the patch; the removal must wait for it, and the helper returns into the
stub) and `patchblock_broken` (the same with a removal that does not wait:
the check "removed" must fail, exit status 5).

`inject` (`tests/bug-orig/amiga/inject.c`) uses the same mechanism for its
about 20 patches, among them the system-wide AllocMem, FreeMem and
OpenLibrary: its stubs decide in C and stay in the program, so each patch
gets a trampoline of `patchblock.h` (`PB_THRU`) in a block that is never
freed. While the patch is active the trampoline counts the call and calls
inject's stub as a function; once it is removed it jumps to the old
function and touches nothing of the program. The removal restores all
vectors (newest first) and then waits up to 10 s for the calls inside
(`inject: N calls still inside a patch after 10 s` otherwise). Self test:
the option `racehold` holds a helper process inside a patch (`Read`) when
the patches are removed; `inject_race` (the removal waits: 0 calls inside
after it, the helper returns) and `inject_race_broken` (`racehold=nowait`,
no waiting: the check must fail with 1 call inside).

A floppy disk: `; @pass floppy=N|SRC` puts the image SRC into drive DFN
(0 to 3, once per drive; the other drives stay empty, the templates have
one drive, DF0, and the key switches DF1 to DF3 on). Tests of
ritrackdisklib use DF1 and leave DF0 empty. SRC is a generated test image,
e.g. `@TESTDATA@/ritrackdisklib-blank.adf` from
`rwe/ritrackdisklib-blank.adf.spec` (`tools/mktestdata`; a DD disk is 901120
bytes, an all-zero ADF reads as 1760 valid sectors of zeros, AmigaDOS sees no
DOS disk; marks in sectors 0, 11 and 1759). Every configuration gets its own
writable copy `WORK/TAG/emu/dfN.adf` (the image itself stays as it is), so
a write of the program is seen by that configuration only. A session with a
floppy boots cold, without a snapshot: the snapshot key holds the identity
of every medium (path, inode, time), and the copy is new in every run, so
every session would save a state that is never used again. Consequences: a
session takes the boot (about 3 s on the A1200 and the a500-204) and there
is no hang check (it works in snapshot mode only), a
test sets `timeout=`. The key comes before the `uae=` changes: `uae=floppy1wp=true`
write protects the disk. A disk in DF0 without a boot block is skipped by the
boot (DH0 boots). The session runs with `floppy_speed=0` (turbo floppy):
Amiberry 8.5.0 sets the drive's write protect flags when a write DMA starts
within 16 bits after the index, and trackdisk then returns error 28 about
once in 6300 written tracks (#1322). Example and check of the key:
`regression/ritrackdisklib-floppy-key` (a500, a500-204 and a1200), and the
disk tests `rwe/ritrackdisklib-disk-*`; the key's parser and the copy have host
tests with broken input (`corpus_runner`).


**Port regression tests** (`tests/bug-orig/regression/ID.bas`, same
files and header lines): a bug of the port, not of the original, that
needs what only this runner gives (an RWE userlib, `uae=` such as a CD
image, `@INJECT@` ...). They are expect tests like those of
[Extensions of blitz2](#extensions-of-blitz2) (pass key
`regression=on`): no reference session and nothing of the CD (as a
[fixed test](#fixed-tests): no `BB2:` volume, no `blitz2:defaultdbug`,
with `; @rwe` no reference library; a test that needs the CD names it in
its `; @pass` lines and is skipped without it); only `clib` is judged
unless `; @configs` names others, against the expectation alone: FIXED
or REGRESSED, and the test passes when every configuration is FIXED.
The expectation is the correct behaviour (for a port bug usually what
the original does, checked once when the test is written). ctest
`regression_ID`, label `emulator` only (not `bug-orig`: it must pass in
the presets `emulator` and `all`); `regression_selftest_wrong` (an
expectation the port does not meet) must come out REGRESSED. ID is
named after the issue of the port bug. A fix that changes the expected
behaviour changes `ID.expect` in its commit and names the issue, as in
the extensions' suite.

### bug-orig tests of TED

**bug-orig tests of TED** (`tests/bug-orig/ted/ID.drv`): a TED A/B
script (`tests/ted-ab`, directives in `runner/tedab.h`) whose
expectations are the correct behaviour. `tedab` in its bug-orig mode
(pass key `bugorig=1`) plays it with the port's `ted` (Cc, with the
libraries of the build: pass key `libs=`) in an
emulator session of its own and gives the verdict like corpusrun (FIXED,
REPRODUCED, BROKEN, DIFFERS; same exit status) against the recorded
observation of the original TED 1.1 under blitz2 2.10 (R5, the
reference): `ID.orig` next to `ID.drv`, pass key `orig=`
([Recorded originals](#recorded-originals)). The
observation of a run is its result (OK, `FAIL step N ...`, `TIMEOUT`
for a hang or a crash the crash check does not see, `HALT` for a crash
that halted the emulated CPU, `CRASH` for one the crash check ended) and the expectations it misses
(file: `[state]` and `[problems]`, the problem lines as the report has
them); REPRODUCED needs the same observation (the A/B comparison of the
whole run directories, which a live R5 run allowed, is gone: the
expectations are what counts). `ID.orig` says OK without a problem: BROKEN
before any session. The compare test `bug_orig_record_ID` (label
`originals`, pass key `record=check`) plays R5 only and compares it with
`ID.orig`; the target `bug-orig-record` records it (pass key
`record=write`, two runs, the second with a larger Stack). Made for these tests: `; @file NAME "DATA"` (a file in `work/`,
`"..."` with `\n`, `\t`, `\xHH`, repeated lines append), `; @source F
NAME` (that file is loaded), `; @command ARGS` (instead of
`blitz2:blitz2 FILE`: e.g. `blitz2:ted @FILE@`, which starts the file `ted`
without the launcher: in R5 TED alone, in Cc the whole program (the
version requester and the libraries load there, as under `blitz2:blitz2`;
a script that needs the same steps in both starts `blitz2:blitz2`), or with
`TEDAB:tools/inject`/`TEDAB:tools/wbrun` in front, or `Execute` of a
script made with `@file`), `; @expect data NAME "DATA"`, `; @expect
[no]stdout "TEXT"`, `[no]log` (teddrive's log), `[no]screen DUMP
"TEXT"` (the decoded dump), `[no]file NAME "TEXT"`, and the crash check's
`; @crash-check off` (a run that goes on after a crash) and `; @end-on-alert
any` (a run that waits at a recoverable alert ends as `CRASH`). ctest `bug_orig_ID`,
report `build/<preset>/tests/bug-orig/ID.txt`, the runs in
`.../ID/run-XXXXXX/sNNN/vol/runs/ID/{R5,Cc}` (kept when the test fails); `bug_orig_ted_lint` (host) checks
the scripts, `bug_orig_ted_selftest_broken` (label `emulator`) must come
out BROKEN on a recorded file. Adding a test: `ted/ID.drv`, found by a
glob, and `ted/ID.orig` from the target `bug-orig-record`
(`-DBUG_ORIG_RECORD_FILTER=ID`).

**The gates, once per ctest run.** Every TED session starts with gate 0
(`tedprobe`: the screen the emulator gives) and gate D (`teddrive` against
`teddrivetest`, twice, one script failing on purpose): about 8 s of a
10 s test, and the same for every test, because they check the emulator's
environment and the tools, not the TED under test. The fixture `ted_gates`
runs them once: its setup test (`ted_gates`, label `emulator`, pass key
`gates_only=1`) is one session without a test; when both gates are OK it
publishes its run directory as `ted_gates` in the run directory
(`rundir.h`) with the file `gates-ok`, and `ted_gates_cleanup` removes it
after the last reader. Every TED bug-orig test (open, fixed,
`bug_orig_record_ID`, the self tests) requires the fixture, stays one ctest
entry and has `gates_from=ted_gates` in its pass file: with `gates-ok`
its sessions run no gate D and do not evaluate gate 0 (the session log
says `GATES checked before`, the report `gates: checked before ...`);
`tedprobe` still runs in every session, unchecked: the tests that fail
allocations depend on the memory layout it leaves (#340: TED's `a0toname`
splits a file name by the low byte of an address), and without it seven of
them fail in every session. Started by hand without the fixture the
sessions run the gates as before. A failing gate fails `ted_gates`
(exit status 1, nothing published, an older mark removed first) and ctest
does not run the tests that require it ("Not Run"), so the run fails
visibly. `ted_gates_broken` (label `emulator`) runs the same pass with a
gate D that fails on purpose (`selftest/gates-broken/`) and needs exit status
1; the session script without the gates is checked on the host
(`test_tedab`, "session script without the gates"). `ted_ab` keeps the gates
in its sessions.

**A fixed TED bug-orig test** (`; @fixed-orig #N` in the header of
`ted/ID.drv`, N the issue, **no pair**; pass key `fixed=1`): the commit
that fixes the bug in TED-C adds the line, keeps `ID.orig` (configuring
stops if it is missing; `orig=` is only checked against the script,
BROKEN before any session) and keeps the script's expectations, which
are the correct behaviour. The test then runs TED-C
only, no session of the original, and is judged by the script's
expectations alone: FIXED (exit status 0: the run is OK and no
expectation is missed) or REGRESSED (1: the report says `bug-orig Cc:
REGRESSED: bug #N is fixed, but the expected behaviour does not show` and
lists what is missing). ctest `bug_orig_ID` (label
`emulator` only: it runs in `emulator` and `all`, not in `bug-orig`)
runs Cc, the port's `ted` with the libraries of the build (pass key
`libs=`), and needs no CD. Its compare test `bug_orig_record_ID` (label `originals`) runs R5 as
an open test's does. The directive with a pair
(`@fixed-orig #N R5-Cc`, the `tests/ted-ab` form) and the one with a
combination (`@fixed-orig #N Cc`) are refused in
`tests/bug-orig/ted`, and the form without a pair outside it (`tedab`
parses the scripts of a `bugorig=1` pass in the bug-orig form,
`bug_orig_ted_lint` too); a `fixed=1` pass over a script without
`@fixed-orig`, and a pass without `fixed=1` over a fixed one, end with exit
status 2 before any session. Self tests: `bug_orig_ted_fixed_selftest_fixed`
(an expectation that holds of TED-C: FIXED) and
`bug_orig_ted_fixed_selftest_regressed` (one that does not: REGRESSED,
naming the bug; label `emulator`), the refusals
`bug_orig_ted_fixed_open_script`, `bug_orig_ted_open_fixed_script`,
`bug_orig_ted_fixed_with_record`, `bug_orig_ted_fixed_no_bugorig`,
`bug_orig_ted_no_orig_no_fixed`, `bug_orig_ted_record_no_to`,
`bug_orig_ted_record_bad` and `bug_orig_ted_fixed_wrong_lint`
(scripts of `selftest/ted-fixed-wrong/`: a pair, a combination, twice, no
`#`, the old name `@fixed`; host),
`bug_orig_ted_fixed_equal_broken` (a fixed test whose `ID.orig` says OK:
BROKEN; host); the
verdicts in the host test `tedab_bugorig_verdict` ("fixed bug-orig test"
case of `tests/ted-ab/host/test_tedab.cpp`).

### Order of the bug-orig tests

**Order of the bug-orig tests:** ctest with several jobs runs the
tests that failed in its last run first, in declaration order and
without regard to `COST`, and the bug-orig tests fail on purpose. So
all of them are declared in one list sorted by their `COST`, the largest
first (`cmake/bug-orig-order.cmake`): the tests of the old form (those of
`libs/tests` too) are recorded with `bug_orig_add_test` (`COST` the
session limit times the sessions), `bug_orig_declare_tests` at the end of
`tests/bug-orig/CMakeLists.txt` writes them to an order file, and the
build step that registers the tests of the model (`tools/testreg --order`)
declares them together with its tests of open bugs, whose `COST` is the
sum of their cells' session limits. ctest `bug_orig_order` (host) checks
the order, `bug_orig_order_broken`, `bug_orig_order_model_late` and
`bug_orig_order_model_nocost` the check with a wrong one (a model test
out of order, one without a `COST`).

**Order of the long tests of the all suite:** the longest tests
(`ted_ab`, the ab3 equivalence passes, `libs_emulator`, the corpus
passes, ...) get a `COST` (rounded seconds, `cmake/test-cost.cmake`), so
that a cold run, without `CTestCostData.txt`, starts them first and does
not end with one of them alone.

## bug-port tests

Tests of known defects of the port itself (not of the
original), each with an issue. The test checks the *correct* behaviour
and **fails** until the defect is fixed; the fix removes the label from
the test. Label `bug-port` (with `emulator`): `host`, `emulator` and
`all` exclude it like `bug-orig`; the preset `bug-orig` runs both
(`ctest --preset bug-orig -L bug-port`: only these; with no open
defect the label has no test, and ctest reports "No tests were found"
with success). `tests/bug-port/` (`bug_port_lsclear(... BUG ...)` sets
the label). #963 (fixed) has no program to check any more: ted has no
stored tail, its entry stubs clear the bss and `hunkcheck start` checks
their bytes. `lsclear`
(`amiga/lsclear.c`, no libc) dirties all free memory with `$AA` on the
`a500` machine (Kickstart 1.3), loads the program with `LoadSeg` and
checks that every byte between a hunk's stored block and its header
size is 0 (Kickstart 1.x clears only `HUNK_BSS`; a baserel program
without startup code has its `.bss` in the data hunk). The checker has tests of its own (label
`emulator`, they pass): `lsclear_selftest_a500` / `_a1200` (generated
load files with an unstored tail, a stored zero tail and a `HUNK_BSS`:
on Kickstart 1.3 only the first is FAIL, with counted bytes; all PASS
on Kickstart 3.2), `lsclear_selftest_wrong_*` (wrong expectations must
fail), `lsclear_ted_a1200` (control: `ted` passes on Kickstart 3.2).

A defect of AB3 mode that the program's run shows is a test of
`tests/ab3/model/` with `labels = ["bug-port"]` (both cells; [Tests of
AB3 mode](#tests-of-ab3-mode)); a defect of the compile step (an error
message, a warning, the console) is a one-case `ab3_cli` session of its
own (label `bug-port`), its expectation checked by a one-case
`ab3_cli_ref` session (label `oracle`) against AmiBlitz3's compiler; the
fix moves the case into the lists of the `ab3_cli`/`ab3_cli_ref` blocks
and removes both sessions (#1068, the size suffix `.s`: now the case
`asm_short_s` of `tests/ab3/model/plain.test.bas`).


## Release checks

`tests/release/` (change `first-release`, spec `testing/release-checks`):
the checks of the release packages that the target `release-packages`
writes to `build/amiga/release/` (`cmake/release.cmake`, `docs/release.md`).
They need the packages, so they carry the label `release` and run only in
the preset `release`; `host`, `emulator`, `all` and `coverage` leave
them out:

```
cmake --build --preset amiga --target release-packages
ctest --preset release
```

Without the packages each test fails with a message that names the
target `release-packages`.

Host tests (the programs in `tests/release/host/`, built by the host side,
run with the paths of the m68k build in the environment):

* `release_packages` reads both ADFs with `tools/lib/hdf` (the logic of
  `hdftool check`, `list`, `cat`: a raw `DOS\0` image of 1760 blocks with
  the volume `BB2C` or `BB2C-Extras`, a clean file system) and the LHA with
  the toolchain's `lha` (`t`, then unpacked into the test's work
  directory), and compares every file with the staged one
  (`build/amiga/release/stage/`); `blitz2`, `ted`, `blitz2-compiler`,
  `acidlibs` and `deflibs` with `build/amiga/blitz2/`, the icons with
  their sources in `archive/sources/` (`blitz2.info` unchanged; the icons
  `tools/wbicon` makes, read with its library: type, default tool, tool
  types and the images: those of the pixel grids in
  `cmake/release/icons/` for `ReadMe.info`, `Examples.info` and
  `Disk.info`, whose label must be the image of `blitz2.info`; that of
  the original ReadMe icon for `Install.info` and `Install-Shell.info`), the licence files on
  both disks with the repository's, the drawer `Examples` with the
  examples of the build (`build/amiga/examples/NAME.bb2`, each with a
  project icon, default tool `blitz2:blitz2`, the image of
  `archive/sources/ted-1.1/src.info`; nothing else in the drawer). The
  archive's `Blitz2/` must be the
  work disk without `Disk.info` plus `blitz2-compiler` and `Extras/` (the
  three RWE sets); no ADF may
  hold `Extras`, an RWE file, an AB3 program, `tedstub-c`, the online help
  or a file `Installer`. A missing, extra or different file fails the test
  with its name.
* The broken twins run the same comparison on a damaged copy and must fail
  naming the file: `release_packages_broken_adf` (one byte of the first
  data block of `deflibs` changed on the work disk),
  `release_packages_broken_extras` (an Extras disk without
  `blitz2-compiler`), `release_packages_broken_lha` (the archive without
  `Blitz2/ted`), `release_packages_broken_icon` (the original ReadMe icon,
  default tool `blitz2:blitz2`, on the work disk),
  `release_packages_broken_drawer` (the drawer icon `Examples.info`
  without its selected image), `release_packages_broken_example` (another example as
  `Examples/hello.bb2`).
* `release_readme` checks the `ReadMe` as the target configured it: lines
  of at most 76 characters of printable ASCII (`More` on 1.3), no
  `@NAME@` of the template left, and what the spec asks it to name;
  `release_readme_broken` checks a text with a long line and a left
  `@VERSION@`.

The checks of the target's own steps (`cmake/release/pack.cmake`), each a
run of that script:

* `release_no_fetched_inputs`: no input of the staging lies under a
  directory that `cmake/fetch-originals.cmake` fills;
  `release_stage_fetched_broken` names a file of the CD as an input and
  must fail naming it.
* `release_floppy_full_broken`: `blitz2-compiler` added to the work disk
  must fail with the disk and the blocks missing, and leave no ADF;
  `release_no_lha_broken`: an `lha` that does not exist must fail naming
  its path.

Emulator tests (labels `release` and `emulator`,
`tests/release/emulator.cmake`; the work disk in `DF0:` and the Extras
disk in `DF1:` as read-only copies, so nothing is written to a floppy,
which the test checks by their SHA-256; `Blitz2:` assigned to `BB2C:`).
The driver is `memdrv` of the memory test (`tests/memory/memdrv.c`): it
runs on Kickstart 1.3, which `teddrive` (`tests/ted-ab`) does not; for
these tests it has the steps `type`, `window`, `gadget`, `press`,
`windows`, `dbgtext` (a row of the debugger window's text model, as
teddrive's `dbgtext`), `onscreen` (a window stays inside its screen for
some seconds; `debugger_trace_ks13`), `wclose` (the close gadget of a window), `icon` (an icon as `icon.library` reads it), `wbrun` (the
default tool of an icon started as Workbench starts a project: the tool
loaded, a process, a `WBStartup` message with the tool, the project and an
optional argument; the icon of a tool started as Workbench starts a tool,
the message with the tool alone) and `wbdone` (the end of that tool).

* `release_start_a500`, `release_start_a1200`: blitz2 started from the
  work disk, the version requester answered, a three-line program typed
  (it writes `BB2C release` to `TEST:out.txt`; a program run from the
  editor prints into TED's CLI window, which the test cannot read), saved
  to `TEST:`, COMPILE AND RUN; a program with a runtime error typed and
  run with runtime error checking on (the default): the window `Blitz
  Debugger` of `defaultdbug`, loaded from the work disk, must open and
  show the line `a(i)=1`, and its close gadget ends the program (the first
  program's "End of Program" too); QUIT. Then
  `BB2C-Extras:blitz2-compiler` compiles `hello.bb2` (`hello.bas`,
  tokenised in the build) into `TEST:` and the program must print `BB2C
  release`. Time limits (design D10 of `first-release`): the start to the
  idle editor 145 s, each COMPILE AND RUN 200 s, the session
  `RELEASE_TIMEOUT` (400 s). The measured times are in
  `build/amiga/tests/release/NAME.txt`.
* `release_start_broken` (a work disk without `acidlibs`) must fail;
  `release_start_nodebugger_broken` (without `defaultdbug`) must fail with
  no debugger window: the program ends silently at its error, which is
  the limitation the module removes.
* `release_install_a500`, `release_install_a1200`: `icon.library` must
  read every icon of both disks with its type and default tool
  (`ReadMe.info` `SYS:Utilities/More`, `Disk.info` `SYS:System/DiskCopy`,
  `Install.info` `SYS:Utilities/Installer` with the tool type `APPNAME`,
  `Install-Shell.info` `C:IconX`, `blitz2.info` a tool), and the default
  tools must be on the machine's Workbench (the Installer only on the
  A1200). `S:` assigned to `TEST:s` with a copy of the startup files,
  `Install-Shell` runs twice from `BB2C:` into `TEST:Blitz2`: in a CLI
  (`execute Install-Shell TEST:Blitz2`, started with `Run`; `memdrv`
  waits for the file its wrapper writes at the end), then, the assign
  removed, from its icon as Workbench starts it (IconX, `TEST:Blitz2` the
  argument of a second icon). The drawer must hold the work disk's files
  without the installation files (`Disk.info`, `DrawerIcon`, `Install`,
  `Install-Shell` and their icons) and with `blitz2-compiler` (copied from
  `BB2C-Extras:`); `TEST:Blitz2.info` must be a drawer icon (copied from
  `DrawerIcon`), and `Blitz2:` must be assigned to it after each run; on the A1200
  `S:User-Startup` must hold exactly one `Assign Blitz2:` line and
  `Version` of the copied `blitz2` must read `2.10-c1`; on 1.3
  `S:Startup-Sequence` stays as it was and no `S:User-Startup` is written,
  and `Version exec.library 36`, the test `Install-Shell` makes, must take
  its 1.3 branch (the line it prints goes to the console: AmigaDOS 1.3
  cannot redirect the output of a script's commands).
  `release_install_broken`: an `Install-Shell` without its `Search` must
  fail (no line added); `release_install_icon_broken`: the original ReadMe
  icon on the work disk must fail (its default tool is `blitz2:blitz2`).
* `release_installer_a1200`: `Install` started from its icon as Workbench
  starts it (the Installer of Workbench 3.1, `SYS:Utilities/Installer`);
  `memdrv` presses Proceed in the Installer's first window (the user level
  Novice: the Installer's own destination, `TEST:`). The Installer makes
  the drawer `TEST:Blitz2` with its icon, copies the files and
  `blitz2-compiler` and assigns `Blitz2:`; its `startup` step writes the
  boot volume's `S:User-Startup` (also with `S:` assigned elsewhere),
  which the read-only Workbench hardfile refuses: `memdrv` cancels that
  request and closes the Installer's last window. The drawer must hold
  the files as for `release_install_*`, `TEST:Blitz2.info` must be a
  drawer icon and `Blitz2:` must be assigned to `TEST:Blitz2`. The
  `startup` entry is not checked (`first-release`,
  `reports/installer.md`). `release_installer_broken`: an `Install`
  without its `makeassign` must fail (no assign).
* `release_autoassign_a500`, `release_autoassign_a1200`
  (`tests/release/autoassign.cmake`; #1376, an extension of the port):
  the work disk alone in `DF0:`, no `Blitz2:` at the start (checked).
  blitz2 is started from a CLI (`Run >NIL: BB2C:blitz2`), on the A1200
  also through the path (`Path BB2C: ADD`, `Run >NIL: blitz2` in
  `TEST:`), and from its icon as Workbench starts a tool (`memdrv`'s
  `wbrun`); each time the editor must reach its version requester and
  its idle main window, and the assign list after QUIT must name
  `Blitz2` with `BB2C:` (then the assign is removed). `Blitz2:` assigned
  to the empty `TEST:empty`: `BB2C:blitz2` must print only `blitz2:
  cannot load Blitz2:ted` and leave the assign as it was. On the A500
  `blitz2` found through the path (1.3 knows no directory for it) must
  print that line and the hint `blitz2: Assign Blitz2: to the drawer of
  blitz2` and make no assign. The session's limit is
  `RELEASE_AUTOASSIGN_TIMEOUT` (600 s). `release_autoassign_broken` (on
  the A500, `Blitz2:` assigned to `TEST:empty` before the starts) must
  fail: no assign to `BB2C:`, no hint.

The packages built in a fresh clone without fetched material must have
the same contents as the checkout's; that is a step of `docs/release.md`,
not a test.

## The memory test

`tests/memory/` (spec `testing/memory-measurement`): the port's `blitz2`
and the CD's original BB2 2.10, each started from the CLI on the `a500`
machine with 512 KB chip and 512 KB slow memory (Kickstart 1.3, booted
cold), load a source and CREATE EXECUTABLE it; the driver `memdrv`
(`memdrv.c`, linked with libnix13) samples the free memory. Two sources:
the committed `memsrc.bas` (tokenised in the build) and the CD's
`BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2` (21,564 bytes; the port's lead over
the original is smallest at the lowest point of its compile, 1.3 to
1.7 KB). `ZOMBIES.BB2.XTRA` names `df0:ZOMBIES`
as the executable path, which raises a "No disk present" requester; the
sessions get a copy of it that `bytepatch` makes with `RAM:` there (it
checks the bytes it replaces; the CD file stays). Three tests, label
`originals`:

* `memory_a500_run` (the fixture of the other two) runs the four sessions
  (two sources, port and original) and writes the samples to
  `build/amiga/tests/memory/` (`memory-SOURCE-port.log`,
  `memory-SOURCE-orig.log`, SOURCE `memsrc` or `zombies`, and the table
  `memory.txt`): after boot, after the start (`started`), with the source
  loaded (`loaded`), after CREATE EXECUTABLE (`compiled`; its `lowtotal` is
  the lowest point of the compile; logged, not judged: it varies with the
  sampling), each with chip, fast, the largest blocks
  and the lowest total since the previous sample. It fails when a session
  writes no samples or the original does not reach every one.
* `memory_a500` judges the criterion for each source: the port has at least
  as much free memory (chip and fast together) as the original with the
  source loaded, at most 0.5 KB less after CREATE EXECUTABLE (the user,
  2026-12-14), and its compile finishes; a miss names the source, the point
  and the difference in KB.
* `memory_a500_broken`, the check with broken input: the same judgement
  with the port's figures lowered by 1 MB must report the shortfall at both
  points of both sources.

Without the CD or the emulator the run is skipped, and so are the other
two (no samples).

`MEMORY_TIMEOUT` (default 900) is the time limit of one session.

## Oracle data of the TED tests

The oracle data of the TED tests (`tests/data/ted-oracle.sha256`: SHA-256
of detok, tokit2 and load/save for every source of the CD;
`tests/data/ted-tokens.txt`: the token list) are generated by the original
TED itself: `programs/ted/tests/oracle` (`tedoracle`, not in the default
build) loads the reference build of `ted.s` as a library, under the
original blitz2 1.95 in Amiberry (needs the CD; the target builds both,
in the preset `originals` the fixture `originals_refbuild`):

```
cmake --build --preset amiga --target ted-oracle     # about 40 s
cmake -DORACLE_LIMIT=5 build/amiga                   # trial run, tests/data stays
```

A fix on the path of these outputs (detok, tokit2, load and save of TED)
changes the port's hash of the sources it touches, and the tests
`ted_core_*` compare with the port's hash. Such a row is a note row: the
port's hash, a tab and a note that names the issue and the original's
hash,

```
<port's hash>  save/PATH	#NNN: what the fix changes (TED 1.1: <original's hash>)
```

written by hand in the fix commit: with `TED_TEST_DUMP=DIR` in the
environment the failing test writes the port's output to
`DIR/KIND/PATH` (`/` of PATH as `_`, `programs/ted/tests/host/corpus.hpp`),
and its `sha256sum` is the port's hash. The
target `ted-oracle` writes the file through `results ted-oracle`
([`tools/results`](../tools/results/README.md)): every row is the
original's, the note rows stay as they are, and a note must name the
original's hash of this run (else it is stale and nothing is written).
Without note rows the target leaves the file byte for byte as it is.
`ted_oracle_reference` (label `originals`) checks the committed files that
way without writing them: the same run into the build directory, and
`ted-oracle.sha256` and `ted-tokens.txt` must be the committed ones byte
for byte.

## Reference data of TED's data check

`tests/data/ted-checkdata.txt` holds the bytes of the reference build of
`ted.s` that the check `checkdata` of `ted.sym` compares with (one line
per range of `programs/ted/checkdata.tsv`: start label, end label or
size, the bytes in hex, `..` for a relocated longword), so a default
build assembles no `ted.s`. After a change of `checkdata.tsv` (a new
range) the check fails with "not in the reference data"; the target
writes the file again from the reference build:

```
cmake --build --preset amiga --target ted-checkdata
```

`ted_checkdata_reference` (label `originals`) writes it from a fresh
reference build into the build directory and compares it with the
committed file byte for byte; `ted_checkdata_reference_check_wrong` (a
changed byte must fail) and `_check_right` check that comparison.

## The FFP reference data

`tests/data/ffp-rom-reference.bin` holds the results of the Kickstart
ROM's `mathffp.library` (40.1, the a1200) for 366 operands, 39,400 pairs
and 901 whole numbers, each with the condition codes of its call
(`SPFix`, `SPFlt`, `SPCmp`, `SPTst`, `SPAbs`, `SPNeg`, `SPAdd`, `SPSub`,
`SPMul`, `SPDiv`, `SPFloor`, `SPCeil`; derived data, results of
arithmetic). The tests read only this file. It is made again only on
demand, by hand, in the emulator:

```
cmake --build --preset amiga --target ffp-rom-reference
```

(the generator `tools/ffpref/amiga/ffpgen.c` in `amiga_run`, its text
through `ffpref convert`; the operands, the text and the file's format:
[`tools/ffpref`](../tools/ffpref/README.md)). A changed file is a changed
reference and is committed with its reason. The converter's test with
broken input lines: `ffpref` (`tools/tests/test_ffpref.cpp`). The C FFP
(`tools/lib/ffp`, the expression matrix's model uses it) gives every
result and condition code of the file: its host test `ffp`
(`tools/tests/test_ffp.cpp`, also with `-DHOST_SANITIZE=ON`).

The port's `mathffp.library` (`tools/mathffplib`, the same C FFP built
for the 68000) is checked against the file as well: the test
`ffp_library` runs `ffpgen -l` (the generator loads the library file
itself with `LoadSeg` and `MakeLibrary`: the ROM's library is resident in
the emulator, so `OpenLibrary` would test the ROM, and it refuses a
library whose id string does not name the port) and compares every
result and condition code of its text with the file (`ffpref
check-library`). It runs under volamos when that is usable ("Compiles on
the host"; about 20 s) and otherwise in the emulator (`amiga_run`); its
output has the line `ffplib: CONFIG: volamos (host)` or `ffplib: CONFIG:
emulator (REASON)`. It does not make the data again. The label is
`emulator` (the test may fall back to the emulator, as the compile tests
do; `ctest --preset host` leaves it out, `all` and `emulator` run it).
`ffp_library_broken` is its check with broken input: the library file is
another program, which the generator refuses; the comparison's own
failures (a changed result, condition code, operand, count or version)
are in `ffpref` (`tools/tests/test_ffpref.cpp`).

## Test statistics

Every test preset writes a JUnit file of its run into the build
directory: `build/amiga/junit-PRESET.xml` (`build/native/junit-native.xml`),
replaced by the next run of the preset. To keep several runs, name the
file on the command line (relative to the build directory; it overrides
the preset's):

```
ctest --preset bug-orig --output-junit junit-bug-orig-1.xml
ctest --preset bug-orig --output-junit junit-bug-orig-2.xml
```

The presets keep the whole output of passing tests as well (up to 1 MiB
per test, cut at the front if longer: `maxPassedTestOutputSize`,
`testOutputTruncation`), so it is in the file (`<system-out>`).

The runners of the emulator tests (`corpusrun pass`, `corpusrun cd`,
`tedab run`, also in the bug-orig mode) write one line per emulator
session to their output, after their report:

```
@stat v=1 test=audiolib-diskplay-endless config=clib machine=a1200 snapshot=restored session=45.16 wait=0.00 timed=45.15 limit=45 end=timeout verdict=REPRODUCED
@stat v=1 test=compiler-constdiv-byte config=ref machine=a1200 snapshot=restored session=4.12 wait=0.00 timed=4.11 limit=30 end=crash crash=V5 verdict=REPRODUCED
```

test (the pass), config (corpus: clib/prev, in the originals runs ref/port; TED: R5/Cc in the
bug-orig mode, else the session sNNN; corpusrun cd: the worker), machine, what
the snapshot mode did (cold, restored, first-save, fallback, single; host for a
compile on the host under volamos, whose machine is `volamos`: "Running
them", "Compiles on the host"), the session
time without the wait for an emulator slot, the wait, the part counted
against the time limit, the limit, the end (done, timeout, halt, crash,
exited, failed), the session's first crash if the crash check saw one
(`crash=V5`: the vector of an exception, `crash=A81000005`: the code of an
alert; "Running them", "A crashed session"; also beside another end) and the verdict of the config (bug-orig FIXED/REPRODUCED/DIFFERS/
BROKEN, reference; corpus same/differs; TED A/B ok/fail). The format is
defined in `tools/lib/teststats/statline.h`. `testinfo stats`
([`tools/testinfo/README.md`](../tools/testinfo/README.md)) reads one or
more JUnit files (each one a run):

```
build/amiga/host/tools/testinfo/testinfo stats build/amiga/junit-*.xml
```

It prints per test the runs and their durations (min/median/max), per
test and config the sessions (max session time, max time counted against
the limit, max slot wait, timeouts, crashes, verdicts), the flaky ones (ctest
result, verdict or end differs between runs), suggested time limits (max
timed × factor of the sessions that ended neither by timeout nor by
crash, default 3, at least the floor, default 30 s; a config that ended
by timeout or crash in every session of every run is listed as hanging
or crashing, without a number) and a suggested ctest `COST` per test (the median
duration; a test's duration includes its waits for emulator slots). A run
of a case test served from its bundle (a line `@served v=1 test=T
bundle=B` in its output) is counted as served and left out of the
durations and the `COST`. Broken input (malformed XML, a testcase without name or time,
a bad `@stat` or `@served` line) is reported on stderr (exit status 1), the rest
still counts.

### The measured COST

`tests/data/test-costs.txt` gives the measured `COST` of the tests (a
line `NAME COST` per test, sorted by name): the median over the runs of
the sum of a test's emulator sessions' times without the slot wait, a
session that did not start from a snapshot (a cold start, a first save:
once per slot and run, not a property of the test) counted as the test's
median warm session (a compile on the host, `snapshot=host`, is warm); a
test without a warm session has no entry. The
build reads it: `cmake/test-cost.cmake` (every CMake test with an entry,
the list of the long tests for those without), `cmake/bug-orig-order.cmake`
(the old-form bug-orig tests) and `tools/testreg --costs` (the tests of
the model, also in the [order of the bug-orig tests](#order-of-the-bug-orig-tests));
a measurement replaces the estimates (the sum of a model test's cells'
session limits, an old-form bug-orig test's session limit times sessions,
the list of the long tests), which stay for a test without an entry; a
`cost` key of a test of the model wins over its entry. The COST only
orders the tests: an entry whose test does not exist (a removed or
renamed test, a test that only the [prev build](#the-prev-build) has in a
build without one) is ignored, without an error or a warning, both in the
configuration and in the registration step of the tests of the model; a
line that is not `NAME COST` stops the build, naming its line. After an
acceptance run, refresh
the file from its JUnit file(s) and commit it with the run's other
results:

```
build/amiga/host/tools/testinfo/testinfo costs --update tests/data/test-costs.txt \
    build/amiga/junit-all.xml [build/amiga/junit-originals.xml ...]
```

`--update` replaces the entries of the measured tests and keeps the
others, also those of removed tests; they go away with the next full
refresh, which writes the file anew from a full run without `--update`:

```
build/amiga/host/tools/testinfo/testinfo costs --previous tests/data/test-costs.txt \
    build/amiga/junit-all.xml [...] > test-costs.new && mv test-costs.new tests/data/test-costs.txt
```

A case test served from its bundle (its output names the bundle in an
`@served` line) ran no session of its own; such a run does not count, and
a test whose every run was served keeps its entry of the previous file
(`--previous FILE`, with `--update` the updated file), so it keeps the
COST of its run alone. Without `--previous` a full refresh leaves such a
test out (stderr names how many) and its estimate orders it again. A
bundle test has its own entry from its sessions.

## Coverage

Which code each test executes, as one lcov tracefile per test (openspec
change `test-coverage`). It is made from a coverage run, not checked in:

```
cmake --preset amiga-cov && cmake --build --preset amiga-cov
ctest --preset coverage                                  # about 26 minutes
cmake --build build/amiga-cov --target coverage-map      # seconds
```

The configure preset `amiga-cov` (directory `build/amiga-cov/`) builds
the programs on the compiler with function coverage (`BLITZ2_COVERAGE`)
and the host side with gcov (`HOST_COVERAGE`); the normal configuration
and its results stay as they are. The instrumented compilers need about
30 % more stack, so this configuration gives them a stack of 42 KB
instead of 32 KB (`COMPILERSTACK`, `programs/blitz2/src/main.c`): they
take or refuse an expression where the normal build's do. The test
preset `coverage` runs every test, `all` and `bug-orig` together, in that
build, but not the website's tests (label `site`: they run no blitz2, TED
or library code; the site examples, `site_examples_*`, which compile and
run Blitz programs, have no such label and run): the tests of reproduced
original bugs fail on purpose there as in `ctest --preset bug-orig`,
all others pass, but for those that the instrumented libraries break
(below).

* **host tests:** a build with `-DHOST_COVERAGE=ON` (gcov, `-O0`) of the
  program code they compile (`programs/*/src/`, `shared/`: the TED core,
  the `.xtra` model, the tokenizer, ...; gcc's
  `-fprofile-filter-files`); the tools, the test sources and the TED
  tools are not instrumented. Each host test `X` leaves its `.gcda` files
  below `build/<preset>/host/coverage/X/` and is recorded as test
  `host/X`.
* **TED and the Blitz libraries in the emulator** (change
  `coverage-ted-libs`): built with gcov (lines and branches;
  `shared/cov/gcovw.h`). TED's sources (`programs/ted/src/`,
  its core also in `blitz2-compiler`, which links it) write their data
  when the program ends, a test program of `libs_tests` the data of the
  libraries it loaded, and a compiled program the data of its libraries:
  the coverage configuration's compiler links its library `covlib`
  (`libs/covlib`, system library 65531, embedded with compilerlib) into
  every program, and its finit writes the data. Each run writes one
  stream file `TEST:cov/NAME-N.gcs` (`ted`, `blitz2-compiler`, `libs`);
  the sessions' join moves them to `coverage/<test>/` as they are, and
  `coverage-map` merges the runs of a test with the toolchain's
  `gcov-tool merge-stream` and reads them with its `gcov`, as for a host
  test. Not measured: `debuglib.c` (its inline assembler), the libraries
  with `__entrypoint` routines, for now (#1414 tracks measuring them; `BLITZ_ENTRYPOINT`: they save no
  register, and the counter code would take a6; 2dlib, audiolib,
  bblitlib, blitlib, blitzcoplib, collslib, displaylib, linklistlib,
  palettelib, qblitlib, stencillib, stringfunclib, vallib, bb_blitlib,
  ricopperfxlib; a change of their sources selects all tests), the
  assembler
  routines of the libraries (their text has no counters), the error
  checks (they keep the registers of the code around them), a program
  run in the compiler's memory (TED's Compile & Run, direct mode), which
  is in no segment list, and a program whose process has a message
  waiting at its end (a Workbench start without `WBStartup`: a DOS call
  would take the message). For the counters the coverage configuration
  builds the programs on the compiler without `-fbaserel` (TED's data
  would not fit into the a4 area), and a library routine whose register
  contract gcc's code keeps only by chance can lose a register there
  (the register checks of `libs_emulator` show it, #1413). The larger
  libraries would make some tests fail in this configuration only; they do
  not fail the preset (the reasons are in the design of the change
  `coverage-ted-libs`):
  * `libs_emulator` keeps all its cases, so that the coverage of the
    libraries stays: its 37 register-check cases in 14 programs (a
    library routine that loses d0/d1 or the Z flag through the counter
    code, issue #1413, a latent port defect to be fixed after the release)
    are listed in `libs/tests/coverage-tolerated.txt` and not judged there
    (only their value in the list: any other value is a finding).
  * the preset `coverage` leaves out by name (`CMakePresets.json`):
    `examples_a500` (out of memory on the 1 MB A500: the instrumented
    libraries are three times as large), the 10 `debugger_*` tests (TED's
    Compile & Run asks "INCREASE 150%": the object buffer of the default
    settings is too small for them), and two bug-orig tests that depend on
    the size or layout of a program or library
    (`bug_orig_compiler_exe_pad_word__pad_word`,
    `bug_orig_freqlib_file_name_unbounded__long_name`). Run by name in
    `build/amiga-cov` they fail as before.
  Two builds of one library differ there (each holds the paths of its own objects),
  so `userlib_literallib_same`, `variant_selftest_same` and
  `variant_rwe_1999_ahi` are not registered.
* **compilers in the emulator:** the coverage configuration builds the
  programs on the compiler instrumented (`blitz2-compiler`, `ted`, the
  test program `tedstub-c`; `blitz2-ab3` with `BLITZ2_AB3`); each
  emulator test leaves the coverage files of the programs it ran as
  `coverage/<test>/<program>.cov` in the build directory, its compiles
  under volamos included ("Compiles on the host"; a compile that falls
  back to the emulator counts with the emulator's file) (format:
  `shared/cov/covfmt.h`), `coverage-map` reads them with the program's
  link map (below `build/amiga-cov/programs/` or `tests/`). Line ranges of their functions come from the
  objects if they are compiled with `-g` (which leaves the code
  unchanged); without them a change anywhere in a source file counts for
  all its functions.

Before a run clear `build/amiga-cov/host/coverage/` (gcov adds to data
that is there). A rebuild of the host side after the run makes gcov refuse
the data of the rebuilt objects (a stamp mismatch, and `coverage-map`
fails): run the host tests again (`ctest --preset coverage -R
'^(host|host_emulator)$'`). After the run

```
cmake --build build/amiga-cov --target coverage-map
```

runs `cmake/coverage-map.cmake`: gcov per host test, `nm -A` and
`objdump --dwarf=decodedline` of each measured program's objects, and
`testinfo map` ([`tools/testinfo/README.md`](../tools/testinfo/README.md))
over all of it. The results, in `build/<preset>/coverage/`:

* `lcov/<test>.info`: the lcov tracefile (format of lcov 2.x) of each
  test (`lcov/host/X.info` for host test `X`), its name as `TN:` (in
  lcov's characters: `[A-Za-z0-9_]`, every other one as `_`). Per source
  file every function of the measured code the test ran with its first
  and last line (`FN:`) and its count (`FNDA:`); the host tests also with
  line and branch counts (`DA:`, `BRDA:`). The compilers' coverage files
  give each function a count of 1 if it was entered, else 0, and no line
  counts: the one `DA:` of such a function is on its first line and holds
  the function's count (its entry, so that `genhtml` shows the file); a
  function whose lines are not known has `FN:1,<name>` without a last
  line and no `DA:`. Details: `tools/lib/covmap/covmap.h`.
* `lcov/all.info`: all tests in one tracefile, for `genhtml`
  (`genhtml -o <dir> build/amiga-cov/coverage/lcov/all.info`, lcov 2.0
  or later; lcov is not needed by the build), editors and coverage
  services; `--branch-coverage` adds the host tests' branches (checked
  with lcov 2.6). The report lists the compilers' files with their
  functions; their "lines" are the functions' entry lines, so a file's
  line rate there is the rate of its functions. With
  `--branch-coverage`, lcov warns `inconsistent: no branch data for
  <test> in <file>` for the files both the host tests and the compilers
  measure (the compilers give no branches); it is a diagnostic only
  (`--ignore-errors inconsistent` silences it). A file whose function
  lines are not known (`glue_direct.c`) is not in the report.
* `commit`: the commit the run was made from.

The inputs handed to `testinfo map` stay in `build/<preset>/coverage/map-inputs/`.

While working on a change, the tracefiles choose the tests it can affect:

```
cmake -DBUILD=build/amiga -DCOVERAGE=build/amiga-cov/coverage \
      [-DBASE=<commit>] -P cmake/coverage-select.cmake
ctest --preset all --tests-from-file coverage/selected.txt
ctest --preset bug-orig --tests-from-file coverage/selected.txt
```

(ctest reads a relative `--tests-from-file` in the build directory.)

`cmake/coverage-select.cmake` runs `git diff -U0` of the working tree
against the coverage's commit (and lists the files git does not track),
`ninja -t deps` and `ctest --show-only=json-v1` of the build and its
host project, and hands it all to `testinfo select`. It prints why each
test is selected and writes `build/amiga/coverage/selected.txt`. The
rules for what a change of a file selects are in
`tools/testinfo/rules.txt`, the first matching pattern counts:

* a changed line of a measured source (`programs/blitz2/src/*.c`, and
  TED's and the libraries' below): the tests that executed the function
  around it; a line outside every
  function, or a source without line ranges, the tests of all its
  functions;
* a header of the compilers: each source whose object depends on it
  counts as changed as a whole, by its own rule (a measured source: the
  tests of all its functions; glue, which is not measured: all tests);
* a source of the BASIC test model (`ID.test.bas`) or its own
  `ID.test.toml`: the tests of its cases; a `tests.toml`: the tests of
  the model whose source is in its directory or below (`tests/tests.toml`,
  the root: all of them) - by the `--source` of the tests' commands
  (selector `model`);
* a test source or expect file: the tests of the suites that read it (by
  name or label); a host test source: the host tests; the Amiga helper
  programs of the suites (`tests/*/amiga/`), which several suites use:
  all tests;
* what the emulator tests run on the host: the runners
  (`tests/*/runner/`), the emulator sessions
  (`tools/lib/amiga_emulation/`), `amiga_run`, the `@stat` line
  (`tools/lib/teststats/`) and `results` (its `match` compares the
  output of emulator tests): every emulator test and the host tests
  (`results` also `prev_results`);
* the tools only the host tests and the coverage scripts use
  (`testinfo`): the host tests; every other tool makes or
  checks results of the build (`blitzlib`, `hunkcheck`,
  `xtra`, `bbsrc`, ...): all tests;
* a source of TED (`programs/ted/src/`) or of a Blitz library
  (`libs/*/`, measured with gcov): the tests that executed the function
  around the changed line, as for the compilers; for a library also the
  tests whose result holds the library whole (the comparisons with the
  prev build, the checks of the libraries' declarations, token lists and
  comparisons) and the host tests; a header of either: the sources that
  include it, by their rules;
* the rest of `libs/` (`debuglib.c`, which is not measured, the test
  programs of `libs/tests`, the linker script, the variants): the
  emulator tests and the checks of the libraries;
* documentation: no test;
* the build (CMake files, presets), TED's fonts and tools, shared code,
  the test data, and every file no rule knows: all tests.

Tests without a tracefile that names an executed function are always
selected: new ones, those that run no measured program, and those whose
compiler never reaches its normal end (the coverage file is written
there: a compiler that hangs or crashes under a bug-orig test leaves
none). With the map of the coverage run below that is a fixed part of
162 of the 495 tests in every selection; a change of one `eval.c`
function entered by two tests selects 164. If the coverage's commit is
not an ancestor of `BASE` (default: the coverage's commit), the coverage
is stale and all tests are selected. The selection is for the work in
between: the full runs (`ctest --preset all`, `ctest --preset bug-orig`)
stay the acceptance of every program change.

### Compiler functions no test reaches

The coverage run of commit `e2db70e` (all 495 tests): of the 1132
functions of `blitz2` and `blitz2-ab3` (their sources in
`programs/blitz2/src/` and the shared code they link), 888 are entered by
an emulator test, 53 only by host tests (the shared code of the `.xtra`
files and the tokenizer), and 191
by no test. Of these, 9 are not measured (the assembler entry points of
`glue.c` and `glue_direct.c`, and `shared/cov/cov.c` itself); the other
182:

* 103 of the 108 in `parse.c` are compile error entry points (one
  function per message, `ilconsterr` "Illegal Constant",
  `mismatcherr` "Type Mismatch", ...): the tests provoke few compile
  errors. Four more such functions are in `compile.c`, `main.c` and
  `tokens1.c`;
* the editor side of the compiler: 23 of the 27 functions of `data.c`
  (the menu actions: options, Create Resident, the list and type
  requesters) and 10 in `main.c` (`ed_*` screen, gadget and tokenising
  calls, `flash`, `menu8`): the tests compile from the CLI or through
  `tedstub`;
* 11 in `eval.c` (code emitters of rarely used operators such as
  `doeorb`, `doasrb`, `dolslb`), 5 in
  `ext_bb2.c` (the BB2 side of extension points whose syntax no test
  uses, e.g. `ext_dcbescape`), the rest single functions in `asmlibs.c`,
  `stmts.c`, `tokens1.c`, `tokens2.c`, `compile.c`,
  `main.c` and `libcall.c`.

The list (file, function, lines) is made from the tracefiles of a
coverage run: the functions with `FNDA:0` in every tracefile.


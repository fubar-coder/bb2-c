# results

Judges a result against its expectation or the previous result: the
output of a test run against an expect file (`match`), the library files
of the build against those of the build of the previous commit (`prev`),
two executables of the same source with their trap blocks masked (`exe-same`),
the CD result table `tests/data/blitz2-cd.tsv` written from a fresh
run of the CD (`cd-update`, `cd-reference`), and the oracle data of the
TED tests `tests/data/ted-oracle.sha256` written from a fresh run of the
original TED (`ted-oracle`), the cases of a library test run against
the expected data `libs/tests/expected` (`libs-compare`), and that
expected data written from two recording runs of the original
(`libs-accept`) or from a run of the port (`libs-update`), the dump of a
block of a library test run (`libs-dump`), that expected data put in the
order its writers use (`libs-sort`), and the cases
of the expected data a branch changes beyond the issues it fixes
(`fix-scope`), the recorded original of a bug-orig test written from
two recording runs of the original (`bug-orig-accept`), the expected
data of a corpus pass written from two runs of the original
(`corpus-accept`), and the cycles per call of the library benchmark
(`perf`). The logic is in
`tools/lib/outmatch`, `tools/lib/prevcmp` (with `tools/lib/previntended`),
`tools/lib/cdtable`, `tools/lib/oracletable`, `tools/lib/libscmp`,
`tools/lib/bugorigcmp`, `tools/lib/corpusexpect` and `tools/lib/perfbudget`, tested by
`tools/tests/test_outmatch.cpp`, `test_prevcmp.cpp`, `test_previntended.cpp`,
`test_cdtable.cpp`, `test_oracletable.cpp`, `test_libscmp.cpp`,
`test_libscmp_bin.cpp`, `test_libscmp_sort.cpp`, `test_bugorigcmp.cpp`,
`test_corpusexpect.cpp` and `test_perfbudget.cpp`.

## Usage

```
Usage: results [OPTIONS] SUBCOMMAND

A result against its expectation or the previous result.

OPTIONS:
  -h,     --help              Print this help message and exit

SUBCOMMANDS:
  match                       the text OUTPUT against the expect file EXPECT, line by line
  prev                        the library files of a build directory against those of the prev
                              build
  exe-same                    two executables of the same source, the parameter blocks of their
                              traps masked
  cd-update                   the CD result table from the port's fresh run
  cd-reference                the CD result table from the original's fresh run
  ted-oracle                  the oracle data of the TED tests from the original TED's fresh
                              run
  libs-compare                the cases of a library test run against the expected data
  libs-accept                 the expected data of the library tests from two recording runs of
                              the original
  libs-update                 the [fixed #N] cases of the library tests from a run of the port
  libs-dump                   a block or a bytes case of the library tests' block observations,
                              from the run's NAME.bin
  libs-sort                   the expected data of the library tests in the order its writers
                              use
  fix-scope                   the cases of the expected data a branch changes beyond its issues
  bug-orig-accept             the recorded original of a bug-orig test from two recording runs
                              of the original
  corpus-accept               the expected data of a corpus pass from two runs of the original
  perf                        the cycles per call of the library benchmark from the
                              observations of a run
```

### match

```
Usage: results match [OPTIONS] EXPECT OUTPUT

the text OUTPUT against the expect file EXPECT, line by line

POSITIONALS:
  EXPECT TEXT REQUIRED        the expect file
  OUTPUT TEXT REQUIRED        the output of a test run

OPTIONS:
  -h,     --help              Print this help message and exit
          --section NAME      only the lines after "[NAME]" up to the next "[...]" line in both

A line of EXPECT is literal, "~PATTERN" one line, "+PATTERN" one or more lines
matching PATTERN ('*' any characters, '#' a decimal number, "\c" c), "\TEXT" the
literal TEXT. Exit status 0 OUTPUT matches, 1 it does not (the first difference
on stderr), 2 usage error, a file that cannot be read or a broken EXPECT.
```

Compares the text `OUTPUT` with the expect file `EXPECT` line by line
(`tools/lib/outmatch/outmatch.h`): a line is literal, `~PATTERN` stands for
one line, `+PATTERN` for one or more lines matching `PATTERN` (`*` any
characters, `#` a decimal number, `\c` the character c), `\TEXT` for the
literal `TEXT`; `OUTPUT` must have no further lines. A 0 byte in `OUTPUT`
counts as `?`. With `--section NAME` only the lines after `[NAME]` up to
the next `[...]` line are compared, in both files. The first difference
goes to stderr.

### prev

```
Usage: results prev [OPTIONS] CUR PREV

the library files of a build directory against those of the prev build

POSITIONALS:
  CUR TEXT REQUIRED           the build directory
  PREV TEXT REQUIRED          the build of the previous commit

OPTIONS:
  -h,     --help              Print this help message and exit
          --all               every difference is intended
          --intended PATH     a path relative to the build directory whose difference is
                              intended (it must differ); an entry with a colon (corpus:NAME,
                              ted_ab:CASE ...) is one of the corpus and ted_ab: checked for its
                              syntax, otherwise ignored

Compares the library files (blitz2/acidlibs, blitz2/deflibs and every .obj below
libs/ and variants/) of CUR byte by byte with those of PREV. A difference fails
unless --all or --intended names it. Exit status 0 no difference that is not
intended, 1 a difference or a stale --intended, 2 usage error or a malformed
entry, 77 PREV does not exist.
```

Compares the library files (`blitz2/acidlibs`, `blitz2/deflibs` and every
`.obj` below `libs/` and `variants/`) of the build directory `CUR` byte by
byte with those of `PREV`, the build of the previous commit
(`tests/README.md`, "The prev build"). A difference fails unless `--all`
(every difference is intended) or `--intended PATH` (relative to the build
directory, repeatable) names it; a named file must differ. An entry with a
colon (`corpus:NAME`, `ted_ab:CASE` ..., `PREV_INTENDED` of
`cmake/prev.cmake`) belongs to the corpus and `ted_ab`: it is checked for
its syntax and otherwise ignored. Prints a `DIFFERS PATH`, `MISSING PATH`
or `STALE PATH` line per finding and the summary line of the library
(`prevcmp: N library files, ...`).

### exe-same

```
Usage: results exe-same [OPTIONS] A B

two executables of the same source, the parameter blocks of their traps masked

POSITIONALS:
  A TEXT REQUIRED             the first executable
  B TEXT REQUIRED             the second executable

OPTIONS:
  -h,     --help              Print this help message and exit

The 8 bytes behind each trap #1 (4E41) and trap #4 (4E44) of a program with
runtime error checking or debugging hold addresses of the compiler's memory and
are zeroed in both before the comparison. Exit status 0 the same, 1 they differ
(the offset of the first difference on stderr), 2 a file cannot be read.
```

Compares two executables of the same source (the compile of this build and of the prev build:
`tests/ab3/cli-prev.cmake`) byte by byte after the parameter blocks of their traps are zeroed
(`prevcmp_mask_traps`, the same masking as the corpus and the CD table). Another length or another
byte elsewhere is a difference; the offset of the first one goes to stderr.

### cd-update, cd-reference

```
Usage: results cd-update [OPTIONS] NEW OLD OUT

the CD result table from the port's fresh run

POSITIONALS:
  NEW TEXT REQUIRED           the port's fresh run
  OLD TEXT REQUIRED           the table so far (tests/data/blitz2-cd.tsv)
  OUT TEXT REQUIRED           the table written (may be OLD)

OPTIONS:
  -h,     --help              Print this help message and exit

Rows whose note starts with "#NNN:" and names the CD's result as "(2.10: HEX)"
(the masked hash) or "(2.10: error LINE)" (refused at that line) are note rows:
the note stays unless the port's result is the CD's again. A row of the CD's
compile result keeps the CD's size and hash: the port's executable is not
compared. Exit status 0 OUT written, 1 the tables do not fit (the report on
stderr), 2 usage error or a file that cannot be read or written.
```

```
Usage: results cd-reference [OPTIONS] NEW OLD OUT

the CD result table from the original's fresh run

POSITIONALS:
  NEW TEXT REQUIRED           the original's fresh run
  OLD TEXT REQUIRED           the table so far (tests/data/blitz2-cd.tsv)
  OUT TEXT REQUIRED           the table written (may be OLD)

OPTIONS:
  -h,     --help              Print this help message and exit

Rows whose note starts with "#NNN:" and names the CD's result as "(2.10: HEX)"
(the masked hash) or "(2.10: error LINE)" (refused at that line) are note rows:
the row stays, and its note must name NEW's result. Exit status 0 OUT written, 1
the tables do not fit (the report on stderr), 2 usage error or a file that
cannot be read or written.
```

Write the CD result table `OUT` (`OUT` may be `OLD`) from the fresh run
`NEW` and the table `OLD` (format: `tools/lib/cdtable/cdtable.h`). Rows
whose note starts with `#NNN:` and names the CD's result as `(2.10: HEX)`
(the masked hash) or `(2.10: error LINE)` (refused at that line) are note
rows:

* `cd-update`: `NEW` is the port's run; every row is `NEW`'s, but a row
  with the compile result of the old row keeps the old size and hash (the
  CD's executable; the report counts the rows with another one); a note
  stays unless the port's result is the CD's again; a row whose compile
  result changed without a note is reported (it needs a note by hand);
* `cd-reference`: `NEW` is the original compiler's run; the note rows of
  `OLD` stay, and their note must name `NEW`'s result.

Both write nothing if a note row is missing from `NEW`, names no result or
a table is malformed; the report goes to stdout (written) or stderr (not
written).

### ted-oracle

```
Usage: results ted-oracle [OPTIONS] NEW OLD OUT

the oracle data of the TED tests from the original TED's fresh run

POSITIONALS:
  NEW TEXT REQUIRED           the original TED's fresh run
  OLD TEXT REQUIRED           the oracle data so far (tests/data/ted-oracle.sha256)
  OUT TEXT REQUIRED           the file written (may be OLD)

OPTIONS:
  -h,     --help              Print this help message and exit

Rows with a note "#NNN: TEXT (TED 1.1: HASH)" behind a tab are note rows (the
port's hash after a fix): the row stays, and its note must name NEW's hash. Exit
status 0 OUT written, 1 the files do not fit (the report on stderr), 2 usage
error or a file that cannot be read or written.
```

Writes the oracle data of the TED tests `OUT` (`OUT` may be `OLD`) from
the original TED's fresh run `NEW` (rows `HASH  KIND/PATH`, the target
`ted-oracle`) and the file `OLD` (format:
`tools/lib/oracletable/oracletable.h`). A row with a tab and a note
`#NNN: TEXT (TED 1.1: HASH)` behind the path is a note row: the port's
hash after the fix of issue `NNN`, the note names the original's. Every
row is `NEW`'s except the note rows of `OLD`, which stay; their note must
name `NEW`'s hash (else the note is stale). Nothing is written if a note
row is missing from `NEW`, a note is not of that form or names the row's
own hash, or a file is malformed; the report goes to stdout (written) or
stderr (not written).

### libs-compare

```
Usage: results libs-compare [OPTIONS] RUN_DIR EXPECTED_DIR

the cases of a library test run against the expected data

POSITIONALS:
  RUN_DIR TEXT REQUIRED       the run's output (NAME.txt per program)
  EXPECTED_DIR TEXT REQUIRED  the expected data (libs/tests/expected)

OPTIONS:
  -h,     --help              Print this help message and exit
          --set SET           the library set of the run (required): obj (the C build) or orig
                              (the original)
          --only NAME         only this program (the others are not looked at)
          --other DIR         another run's output (NAME.bin per block program): the first
                              observation of a differing block in which the two runs differ

A case is KEY<TAB>VALUE; for --set obj the unqualified and the "KEY [fixed #N]"
cases apply, for orig the unqualified, the "KEY [orig]" and the "KEY [orig #N]"
ones. Every differing, missing and added case is a finding (the first 11 per
program on stdout). The block cases of a run come from its NAME.bin; the
observations of the first 3 differing blocks go to RUN_DIR/NAME.block-N.obs.
Exit status 0 equal, 1 a finding, 2 usage error or a malformed or unreadable
file.
```

Compares the output of a library test run, `RUN_DIR/NAME.txt` per
program, with the expected data `EXPECTED_DIR/NAME.txt`
(`tools/lib/libscmp/libscmp.h`, the format: design D4 of the OpenSpec
change `libs-tests-capture`). A file starts with the header
`# capture NAME 1`; each further line is a case `KEY<TAB>VALUE`, the key
`ROUTINE|CHECK|VECTOR|OCC` or `BLOCK:N`. In the expected data a key may
carry a qualifier, `KEY [orig]`, `KEY [orig #N]` or `KEY [fixed #N]`:
for `--set obj` (the run of the C build) the unqualified and the
`[fixed #N]` cases apply, for `--set orig` (the run of the original) the
unqualified, the `[orig]` and the `[orig #N]` ones. `[orig #N]` is a case
of the original that the port no longer reaches because of the fix of
issue N (no `[fixed #N]` counterpart is possible); for the judge it is an
`[orig]` case, for `fix-scope` a case of issue N. The run must have exactly the keys that apply, with the same
values; two values `not captured: REASON` pass. Each differing case is a
line `NAME: KEY: expected VALUE, got VALUE` (a qualified key with its
qualifier, a block with its observation range), a case the run lacks
`NAME: KEY: missing (expected VALUE)`, one it has in addition
`NAME: KEY: added (got VALUE)`; the first 11 per program, then
`NAME: ... N more`, then the program's summary line and at the end
`libs-compare: N programs, ...`. The programs are those with a file in
either directory, or the ones `--only` names (the others are not looked
at); a program with a file in only one directory fails, except for `--set orig`
and expected data that has cases and only `[fixed #N]` ones with no run (a
library of the port only, e.g. compilerlib): it is counted as not judged, no
finding. A malformed file
(a line not of the format, a duplicate key, a key both unqualified and
qualified, a key with `[orig]` and `[orig #N]` or with `[orig #N]` and
`[fixed #N]`, two qualifiers, an issue number missing or not decimal from
1, a qualifier in a run's output, a header naming another program) is reported as `FILE:LINE: message`.

A program in block mode (OpenSpec change `libs-capture-host-blocks`)
writes its block observations raw to `RUN_DIR/NAME.bin` and in `NAME.txt`
the place of each block case, `BLOCK:N<TAB>COUNT in NAME.bin`. Reading the
run, the judge makes the block case `BLOCK:N<TAB>COUNT HASH first=KEY`
there from `NAME.bin` (the format: `libscmp.h`); a `NAME.bin` that is
missing, cut off, holds an unknown record or a length beyond its end, or
whose blocks do not fit the places is a malformed file
(`FILE: offset N: message`). For the first 3 differing or added blocks of
a program the observation lines of the block (`KEY<TAB>VALUE`, whose
FNV-1a is the block's hash) go to `RUN_DIR/NAME.block-N.obs`, and the
report names the file and shows its first three lines. With `--other DIR`
(the output of another run with its `NAME.bin`: the other library set,
or another run of the same) the report also names the first observation
of each such block in which the two runs differ:
`NAME: BLOCK:N: first differing observation KEY: this run VALUE, the
other run VALUE`.

### libs-accept

```
Usage: results libs-accept [OPTIONS] RUN1_DIR RUN2_DIR EXPECTED_DIR

the expected data of the library tests from two recording runs of the original

POSITIONALS:
  RUN1_DIR TEXT REQUIRED      the output of the first run (NAME.txt per program)
  RUN2_DIR TEXT REQUIRED      the output of the second run, another memory layout
  EXPECTED_DIR TEXT REQUIRED  the expected data written (libs/tests/expected)

OPTIONS:
  -h,     --help              Print this help message and exit
          --only NAME         only this program (the other files stay as they are)

The two runs of a program must be identical (else "test not deterministic: NAME"
and the differing cases) and hold no "lost" case. The file gets the run's cases;
a key with a "[fixed #N]" case keeps it and gets the run's value as "[orig]", a
key with only an "[orig]" or "[orig #N]" case keeps that qualifier. Nothing is
written unless every program is accepted. Exit status 0 written, 1 refused, 2
usage error or a malformed, unreadable or unwritable file.
```

Writes the expected data `EXPECTED_DIR/NAME.txt` from two recording runs
of the original, `RUN1_DIR` and `RUN2_DIR` (run with different memory
layouts). A program's two outputs must be identical, else it reports
`test not deterministic: NAME` and the differing cases (`NAME: KEY: run 1
VALUE, run 2 VALUE`, `only in run 1`, `only in run 2`), for the first
differing block also its first differing observation from the runs'
`NAME.bin` (as `libs-compare --other`); a case `lost ...` (a stated
register the original does not keep), also an observation `lost ...`
inside a block (`NAME: KEY (BLOCK:N): VALUE: ...`), is refused. The file gets
the run's cases, unqualified, except: a key with a
`[fixed #N]` case keeps that case and gets the run's value as `[orig]`; a
key with only an `[orig]` or `[orig #N]` case keeps that qualifier; a
`[fixed #N]` case whose key the run lacks is kept (a case of the port
only) and reported; an `[orig]` or `[orig #N]` case whose key the run
lacks is removed and reported. The cases
are written in the order of `libs-sort`. The
programs are those of the two run directories and of `EXPECTED_DIR`, or
the ones `--only` names (the other files stay as they are); expected data
without runs is refused. Nothing is written unless every program is
accepted, and an unchanged file is not rewritten.

### libs-update

```
Usage: results libs-update [OPTIONS] RUN_DIR EXPECTED_DIR

the [fixed #N] cases of the library tests from a run of the port

POSITIONALS:
  RUN_DIR TEXT REQUIRED       the output of the port's run (NAME.txt per program)
  EXPECTED_DIR TEXT REQUIRED  the expected data (libs/tests/expected)

OPTIONS:
  -h,     --help              Print this help message and exit
          --only NAME         only this program (the other files stay as they are)
          --fix KEY#N         make the unqualified case KEY the pair "KEY [orig]" (the old
                              value) and "KEY [fixed #N]" (the port's), or "KEY [orig #N]" if
                              the port lacks KEY (also from "KEY [orig]" alone)
          --new N             a program of --only without expected data gets every case of the
                              port's run as "KEY [fixed #N]" (a machine on which the original
                              does not run)

Every "[fixed #N]" case gets the port's value; nothing else changes (an
unqualified case the port gives another value is reported). A --fix must apply
in exactly one program. Nothing is written unless all is well. Exit status 0
written, 1 refused, 2 usage error or a malformed, unreadable or unwritable file.
```

Takes the value of every `[fixed #N]` case of the expected data from the
port's run `RUN_DIR` (a `[fixed #N]` case the run lacks is refused);
nothing else changes, and an unqualified case the port gives another
value is reported. `--fix KEY#N` (KEY as it is written in the file, N the
issue) makes the unqualified case `KEY` the pair `KEY [orig]` (the old
value) and `KEY [fixed #N]` (the port's value), or `KEY [orig #N]` alone
if the port lacks the case (a case of the original only, of issue N); an
`[orig]` case alone whose key the port lacks becomes `KEY [orig #N]` the
same way; a KEY only the port's run has becomes `KEY [fixed #N]` alone. The cases are written in the order of
`libs-sort`. A `--fix`
must apply in exactly one program (else `--only` names the program); one
whose port value is the expected one, or whose key is qualified already,
is refused. The programs are those of `EXPECTED_DIR` or the ones `--only`
names. `--new N` makes the expected data of a program `--only` names
that has none: every case of the port's run becomes `KEY [fixed #N]`
(the data of a machine on which the original does not run, for example
`libs/tests/expected-a500-204/`, issue #1151); a program that has
expected data is updated as above, and one without expected data and
without the run's output is an error. Nothing is written unless all is well.

### libs-dump

```
Usage: results libs-dump [OPTIONS] RUN_DIR WHAT

a block or a bytes case of the library tests' block observations, from the run's
NAME.bin

POSITIONALS:
  RUN_DIR TEXT REQUIRED       the run's output (NAME.bin per block program)
  WHAT TEXT REQUIRED          BLOCK:N, or the full key of a bytes observation in a block

OPTIONS:
  -h,     --help              Print this help message and exit
          --only NAME         only this program

What LIBS_CAP_DUMP names, for the observations in blocks: the observation lines
of block N, or the bytes of the observation KEY as KEY<TAB>at $OFFS HEX (32
bytes a line), appended to RUN_DIR/NAME.dump. Exit status 0 a dump written, 1
none, 2 usage error or a malformed, unreadable or unwritable file.
```

The dump of `LIBS_CAP_DUMP` (`libs/tests/capture.h`) for the
observations of the block programs, made from their `RUN_DIR/NAME.bin`:
`BLOCK:N` gives the block's observation lines `KEY<TAB>VALUE` (their
FNV-1a is the block's hash), the full key of a bytes observation in a
block its bytes as `KEY<TAB>at $OFFS HEX`, 32 bytes a line - the format
the test program writes for a plain bytes case. The lines are appended
to `RUN_DIR/NAME.dump` (beside a dump the program wrote) and each written
file is named on stdout. The programs are those with a `NAME.bin`, or the
ones `--only` names.

### libs-sort

```
Usage: results libs-sort [OPTIONS] EXPECTED_DIR

the expected data of the library tests in the order its writers use

POSITIONALS:
  EXPECTED_DIR TEXT REQUIRED  the expected data (libs/tests/expected)

OPTIONS:
  -h,     --help              Print this help message and exit
          --only NAME         only this program (the other files stay as they are)

Rewrites every NAME.txt in the order libs-accept and libs-update write: the
header, the keyed cases by ROUTINE, CHECK and VECTOR as text and OCC as a
number, "KEY [orig]" directly before "KEY [fixed #N]" ("KEY [orig #N]" alone),
then the BLOCK:N cases by N. Only the order changes; a file in that order is not
rewritten. Exit status 0 done, 2 usage error or a malformed, unreadable or
unwritable file.
```

Puts the expected data `EXPECTED_DIR/NAME.txt` in the order in which
`libs-accept` and `libs-update` write it (`libscmp_sorted` in
`tools/lib/libscmp/libscmp.h`; `tests/README.md`, "Expected data"): the
header, then the keyed cases ordered by `ROUTINE`, `CHECK` and `VECTOR`,
each compared as text (bytewise on the escaped spelling, a part that is
a prefix of the other first), then by `OCC` as a number, `KEY [orig]`
directly before `KEY [fixed #N]` (`KEY [orig #N]` has no partner and
stands alone at the place of its key); then the `BLOCK:N` cases by `N`. No
case is added, removed or changed, and every line ends with a newline.
Each rewritten file is named on stdout; a file in that order already is
not rewritten. A malformed file is an error and stays as it is; the
other files are still sorted. The programs are those of `EXPECTED_DIR`,
or the ones `--only` names. The judge (`libs-compare`) and `fix-scope`
ignore the order, so a sort changes no result.

### fix-scope

```
Usage: results fix-scope [OPTIONS] BASE_DIR BRANCH_DIR

the cases of the expected data a branch changes beyond its issues

POSITIONALS:
  BASE_DIR TEXT REQUIRED      the expected data of main (NAME.txt per program)
  BRANCH_DIR TEXT REQUIRED    the expected data of the branch

OPTIONS:
  -h,     --help              Print this help message and exit
          --fixes N           an issue the branch fixes
          --log FILE          commit messages: their lines "Fixes #N" name issues too
          --bug-orig          BASE_DIR and BRANCH_DIR are trees of bug-orig tests
                              (tests/bug-orig), each test projected onto cases
          --corpus            BASE_DIR and BRANCH_DIR are the expected data of the corpus
                              (tests/corpus/expect), each file a case PASS|NAME|OBS|1

Every case (a key with its qualifier) added, changed or removed is reported
unless it is a "[fixed #N]" or "[orig #N]" case of a named issue, the "[orig]"
case paired with one, or an unqualified case that became one of them ("[orig]"
and "[orig #N]" with the same value are the same case). A bug-orig test's cases:
one per section of ID.expect and ID.orig, "[fixed #N]" with its header ";
@fixed-orig #N". A corpus file's case: NAME.OBS unqualified, NAME.orig.OBS
[orig], NAME.fixed-N.OBS [fixed #N]. Exit status 0 nothing reported, 1 a case
reported, 2 usage error or a malformed or unreadable file.
```

The check before a fix is merged (design D12 of the OpenSpec change
`libs-tests-capture`): compares the expected data of `main`, `BASE_DIR`,
with the branch's, `BRANCH_DIR` (`NAME.txt` per program, as for
`libs-compare`). The issues of the branch are the `--fixes N` and the
lines `Fixes #N` of the commit messages in `--log FILE` (nothing else on
the line but blanks). Every case, a key with its qualifier, that is
added, changed or removed is reported, `NAME: KEY [QUAL]: added (VALUE)`,
`changed (BASE -> BRANCH)` or `removed (VALUE)`, unless it is a
`[fixed #N]` or `[orig #N]` case of a named issue, the `[orig]` case of
such a pair, or the unqualified case that became such a pair or such an
`[orig #N]` case. An `[orig]` case that becomes `[orig #N]` (or back)
with its value is the same case and no change. A case the fix removes
written as an `[orig]` case alone names no issue and is reported; written
`[orig #N]` (by `libs-update --fix KEY#N`) it is a case of issue N; without any issue
every change is. A reported case is no error by itself: it is reviewed
and named in the commit with its reason, or gets its own issue. The last
line counts the changed and the reported cases. The target `fix-scope`
(`cmake/fix-scope.cmake`, `FIX_SCOPE_BASE`, default `main`) exports the
base files of the merge base with `git archive` into the build directory
and runs this against the checkout with the log of the branch's commits,
for `libs/tests/expected`, with `--bug-orig` for `tests/bug-orig` and with
`--corpus` for `tests/corpus/expect`.
With `--bug-orig` the two directories are trees of bug-orig tests
(`AREA/ID.bas` with `ID.expect`, `ted/ID.drv`, `ID.orig` beside them; not
`selftest/`), each test projected onto cases (`tools/lib/bugorigcmp`,
OpenSpec change `bug-orig-test-model`, design D6): one per section of
`ID.expect` and `ID.orig`; with the header `; @fixed-orig #N` the expectation
is `ID|SECTION||1 [fixed #N]` and the recorded original the pair
`ID|SECTION|orig|1 [orig]` / `[fixed #N]`. Adding the header and editing
`ID.expect` are then cases of issue N; a malformed test fails (2).
A test of the BASIC test model (`AREA/ID.test.bas` with its
`ID.test.toml`; OpenSpec change `bug-orig-basic-tests`) is projected onto
one case per check of the source (`ID|check.NS.NAME||1`, valued by its
macro and arguments), one per key of its `ID.test.toml`
(`ID|toml:TABLE.KEY||1`) and, for `fixed-orig = N` or `fixed = N`, the
case `ID|fixed-orig||1 [fixed #N]`; the `tests.toml` of the tree and of
its areas give `AREA/tests.toml|toml:TABLE.KEY||1`. Setting
`fixed-orig = N` is then the only case of issue N; a changed check,
assertion, deviation or setting of any test is reported with the test,
the namespace and the check or key.
With `--corpus` the two directories are the expected data of the corpus
(`tests/corpus/expect`, one directory per pass; `tools/lib/corpusexpect`,
OpenSpec change `corpus-test-model`, design D5): each file is the case
`PASS|NAME|OBS|1` (`OBS` out, serial or exe), `NAME.OBS` unqualified,
`NAME.orig.OBS` `[orig]` and `NAME.fixed-N.OBS` `[fixed #N]`, its value
`bytes N fnv HHHHHHHH` (an executable's `sha256 HEX`): the message names
the key and the hashes, `git diff` shows the lines. Turning `NAME.out`
into its pair is then a case of issue N; a malformed directory fails (2).

### bug-orig-accept

```
Usage: results bug-orig-accept [OPTIONS] RUN1 RUN2 OUT

the recorded original of a bug-orig test from two recording runs of the original

POSITIONALS:
  RUN1 TEXT REQUIRED          the observation of the first run
  RUN2 TEXT REQUIRED          the observation of the second run, another memory layout
  OUT TEXT REQUIRED           the recorded original written (ID.orig)

OPTIONS:
  -h,     --help              Print this help message and exit
          --id ID             the test's ID in the messages (default: the name of OUT)

The runs must agree, compared as cases ("test not deterministic: ID" and the
differing sections otherwise); a section of OUT with wildcard lines (behind "#
varies: REASON") is kept if both runs match it. Exit status 0 OUT written or
unchanged, 1 refused (nothing written), 2 usage error or a malformed, unreadable
or unwritable file.
```

The recorded original of a bug-orig test, `ID.orig` (`tests/README.md`,
"bug-orig tests"), from two recording runs of the original (OpenSpec
change `bug-orig-test-model`, design D4; `tools/lib/bugorigcmp`). `RUN1`
and `RUN2` are the observations the runners wrote (`corpusrun pass` and
`tedab run` with the pass key `record=write`), the second with another
memory layout where the runner can vary it. They are compared as the
cases of the shared test model, one `ID|SECTION|orig|1` per section, by
the judge of the library tests (`libs-accept`): if they differ, the
report says `test not deterministic: ID`, names the differing cases and
the first differing line of each section, and nothing is written. A
section of `OUT` with wildcard lines (`*` at the end, `...`, each behind
a line `# varies: REASON`) is kept as it is where both runs match it,
and is reported where one does not (refused). A line of a run that would
read as a wildcard is refused too. Otherwise `OUT` is written: the note
of `RUN1` (its first line `# NOTE`), then its sections; an unchanged file
is not rewritten. The target `bug-orig-record` (`tests/bug-orig`) calls
it for every test it records.

### corpus-accept

```
Usage: results corpus-accept [OPTIONS] RUN1 RUN2 EXPECT_DIR

the expected data of a corpus pass from two runs of the original

POSITIONALS:
  RUN1 TEXT REQUIRED          the observations of the first run (NAME.out, NAME.serial)
  RUN2 TEXT REQUIRED          the observations of the second run, another memory layout
  EXPECT_DIR TEXT REQUIRED    the expected data of the pass (tests/corpus/expect/PASS)

OPTIONS:
  -h,     --help              Print this help message and exit
          --only NAME         only this program (any number; the others are not touched)

The runs must agree ("test not deterministic: PASS:NAME" and the first differing
line otherwise). A program's output and serial data become NAME.out and
NAME.serial, or NAME.orig.out and NAME.orig.serial where EXPECT_DIR has the
[fixed #N] file (kept). Exit status 0 every program accepted, 1 a program
refused (nothing written for it), 2 usage error or a malformed, unreadable or
unwritable file.
```

The expected data of a corpus pass, `tests/corpus/expect/PASS`
(`tests/README.md`, "Corpus"), from two runs of the original (OpenSpec
change `corpus-test-model`, design D4; `tools/lib/corpusexpect`). `RUN1`
and `RUN2` are the observations of the configuration `ref` that
`corpusrun pass --observe` wrote (`NAME.out`, `NAME.serial`), the second
with a larger Stack. A
program whose runs differ is refused with `test not deterministic:
PASS:NAME` and the first differing line of each file, one without output
(it does not compile) or, in a serial pass, without serial data too.
Otherwise its output and serial data become the unqualified files, or
the `[orig]` files (`NAME.orig.out`, `NAME.orig.serial`) where the
directory has the `[fixed #N]` file, which stays. A value equal to the `[fixed #N]` file is refused (the pair
would be equal). Nothing is written for a refused program; the others
are written, an unchanged file is not rewritten, and each written file
is named. `--only` limits it to the programs named. The target
`corpus-expect-record` (`tests/corpus/record.cmake`) calls it for every
pass.

### perf

```
Usage: results perf [OPTIONS] OBSERVATIONS

the cycles per call of the library benchmark from the observations of a run

POSITIONALS:
  OBSERVATIONS TEXT REQUIRED  the directory of the observations (NAME.out of corpusrun pass
                              --observe)

OPTIONS:
  -h,     --help              Print this help message and exit
          --budgets FILE      the budget file (tests/perf/budgets.txt): every command must be
                              within its budget

A line "TEST T N PER" of NAME.out is the loop TEST of the program NAME: T units
of 10 cycles (E clock ticks) for N iterations, PER calls per iteration or
"frame"; the program's empty loop is subtracted. A line "COMMAND BUDGET TARGET
TEXT" of FILE is the budget of PROGRAM.TEST (BUDGET a whole number, or B~T: a
loop whose runs vary, B + T the limit; TARGET the original's value, only shown).
Exit status 0 the table written (every command within its budget), 1 a command
over its budget, without a budget or not measured, 2 usage error, a file that
cannot be read or a malformed observation or budget file.
```

The cycles per call of the library benchmark (`tests/perf`,
`tests/README.md`, "The benchmark"; `tools/lib/perfbudget`) from the
observations `NAME.out` that `corpusrun pass --observe` wrote, one per
benchmark program. Each loop's line gives its time in units of the CIA-B
counter (one E clock tick, 10 CPU cycles), its iterations and its calls per
iteration; the program's empty loop (`empty`, cycles per iteration) is
subtracted, and a `frame` loop gives the cycles per PAL frame (142102 cycles) an interrupt
handler takes from it. The command is named `PROGRAM.TEST`. An output
without the empty loop or the runner's `rc=0`, with a time that is not 0 to
2147483647 (a negative one: the elapsed value overflowed a Long), or with
another line, is refused.

With `--budgets FILE` (`tests/perf/budgets.txt`) the table also has each
command's budget, the original's value (`TARGET`, shown with the factor to
it, never judged) and the loop, and every command is judged: one measured
over its budget (`bmath.peekb: measured 217.0 cycles per call, budget
130`; for a `B~T` budget `budget 200 + tolerance 16`), a measured command without a budget and a budget without a
measurement each give a line on stderr and exit status 1. The empty
loops have no budget. A malformed budget file (a line without four
fields, a name that is not `PROGRAM.TEST`, a budget that is not a whole
number, a tolerance in `B~T` that is not a positive whole number, a target that is neither a number nor `-`, a command twice) is
refused with its line.

## Inputs and outputs

`match` reads two text files and writes only a message; `prev` reads two
build directories and writes its report to stdout; `cd-update` and
`cd-reference` read two TSV tables and write the third, `ted-oracle` two
lists of hashes and writes the third; `libs-compare` reads two
directories and writes its report to stdout, `libs-accept` and
`libs-update` read the run directories and rewrite files of the expected
data, `libs-sort` rewrites files of the expected data, `libs-compare` also writes `NAME.block-N.obs` into the run
directory, `libs-dump` appends to `NAME.dump` there, `fix-scope` reads
two directories (and a log) and writes its report to stdout,
`bug-orig-accept` reads two runs and rewrites `OUT`, `corpus-accept`
reads two run directories and rewrites files of `EXPECT_DIR`, `perf` reads
a directory (and with `--budgets` the budget file) and writes its table to
stdout.

## Exit codes

* 0 success (the output matches, the library files are equal or differ
  as intended, the table is written);
* 1 the output does not match; a library file differs without being
  intended or an intended one does not differ; the table or the oracle
  data have errors (nothing written); a case of a library test run
  differs, is missing or added, or a program lacks a file
  (`libs-compare`); the runs are refused, nothing written (`libs-accept`,
  `libs-update`); no dump written (`libs-dump`); a case changed beyond
  the named issues (`fix-scope`); the runs are refused, nothing written
  (`bug-orig-accept`); a program refused, nothing written for it
  (`corpus-accept`); a command over its budget, without a budget or not
  measured (`perf --budgets`);
* 2 usage error; also a file that cannot be read (`match`, `cd-update`,
  `cd-reference`, `ted-oracle`), a broken expect file (`match`), a table
  or the oracle data that cannot be
  written, a malformed `--intended` entry or another error (`prev`); a
  malformed run or expected file, or a program `--only` names without
  files (`libs-compare`, `libs-accept`, `libs-update`, `libs-dump`,
  `libs-sort`, `fix-scope`, `bug-orig-accept`, `corpus-accept`), a file
  that cannot be written (`libs-compare`, `libs-accept`, `libs-update`,
  `libs-sort`, `libs-dump`,
  `bug-orig-accept`, `corpus-accept`); a malformed observation or budget
  file (`perf`);
* 77 `prev`: `PREV` does not exist (no prev build: skipped), said on
  stderr.

Messages go to stderr as `results SUB: [FILE: ]message`.

## Callers

* `match`: `tests/ab3/cli.cmake` (the `ab3_cli*` tests of
  `tests/ab3/CMakeLists.txt`), `tests/bug-orig/inject-fill.cmake` and
  `inject-datestamp.cmake` (the `inject_*` tests of
  `tests/bug-orig/CMakeLists.txt`).
* `prev`: the test `prev_results` (`CMakeLists.txt`, with
  `PREV_INTENDED`); the tests `prevcmp_*` (`tools/tests/CMakeLists.txt`).
* `cd-reference`, `cd-update`: the targets `blitz2-cd-reference` and
  `blitz2-cd-update` (`tests/corpus/CMakeLists.txt`), after the CD run.
* `ted-oracle`: the target `ted-oracle`
  (`programs/ted/tests/oracle/ted-oracle.cmake`), after the run of the
  original TED.
* `libs-compare`, `libs-accept`, `libs-update`, `libs-dump`: the library
  emulator tests (`libs/tests/emulator.cmake`) and the targets
  `libs-capture` and `libs-update` (`libs/tests/expected.cmake`); the tests
  `libs_compare_*`, `libs_accept_*` and `libs_dump_*`
  (`tools/tests/CMakeLists.txt`).
* `libs-sort`: by hand, after a hand edit of the expected data (the
  writers sort themselves); the tests `libs_sort_*`
  (`tools/tests/CMakeLists.txt`).
* `bug-orig-accept`: the target `bug-orig-record`
  (`tests/bug-orig/record.cmake`); the tests `bug_orig_accept`
  (`tools/tests/CMakeLists.txt`) and `bug_orig_record_target`
  (`tests/bug-orig/CMakeLists.txt`).
* `corpus-accept`: the target `corpus-expect-record`
  (`tests/corpus/record.cmake`); the test `corpus_record_target`
  (`tests/corpus/CMakeLists.txt`).
* `perf`: the tests `perf_bmath` ... `perf_bmod`, `perf_budget_ok`,
  `perf_budget_broken`, `perf_budget_program_*` and
  the target `perf-original`
  (`tests/perf/perf.cmake`).
* `fix-scope`: the target `fix-scope` (`CMakeLists.txt`,
  `cmake/fix-scope.cmake`); the tests `fix_scope_*`
  (`tools/tests/CMakeLists.txt`).
* Tests: `help_results`, `readme_results` (`tools/results/CMakeLists.txt`).

Of the tests named above, `help_results`, `readme_results`, `libs_sort_*`,
`fix_scope_*`, `prevcmp_*` and `bug_orig_accept` are host tests: registered
only in `build/amiga/host` (in `build/amiga` they run together as the
single test `host`); run one with `ctest --test-dir build/amiga/host -R NAME`.

## Example

```
$ results prev build/amiga build/amiga/prev
prevcmp: 787 library files, 0 differ, 0 not intended, 437 new
```

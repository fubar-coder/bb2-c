# blitzlib

Works on Blitz Basic 2 library files and BigLib files (`blitz2:acidlibs`,
`blitz2:deflibs`, a series of library files): joins library files into a
BigLib file (`join`), takes one out of it (`extract`), checks that no
library number occurs twice (`numbers`), checks a library file built from
C (`check`), compares the declarations with the original (`compare`),
writes the command table as JSON for the website (`cmdref`), checks
the `__entrypoint` routines of a library's objects (`entrypoints`),
that `-mregparm` changes no function that a library's assembler calls
(`regparm`), writes the unit table of a library built from C (`units`)
and checks that a unit table belongs to a library (`unitmatch`). The
logic is in `tools/lib/biglib` (BigLib files), `tools/lib/blitzlib`
(header, token table, checks, the comparison), `tools/lib/cmdref`,
`tools/lib/epcheck`, `tools/lib/rpcheck` and `tools/lib/libunits` (with
`shared/libunits`, the table's format), tested by
`tools/tests/test_biglib.cpp`, `test_blitzlib.cpp`,
`test_blitzlib_compare.cpp`, `test_cmdref.cpp`, `test_epcheck.cpp`,
`test_rpcheck.cpp` and `test_libunits.cpp`.

## Usage

```
Usage: blitzlib [OPTIONS] SUBCOMMAND

Blitz Basic 2 library files: joined, taken out, checked, compared, as JSON.

OPTIONS:
  -h,     --help              Print this help message and exit

SUBCOMMANDS:
  join                        join Blitz Basic 2 library files into one BigLib file
  extract                     take the library with that number (or the number of LIB.obj) out
                              of a BigLib file
  numbers                     no library number twice in the FILEs (BigLib or library files)
  check                       check Blitz Basic 2 library files
  compare                     the declarations of every library of a BigLib file (or of a
                              library file) against the original
  decls                       the declarations of every library of a BigLib file (or of a
                              library file) as text
  cmdref                      the command table of a Blitz Basic 2 library file as JSON
  entrypoints                 check the __entrypoint routines of a library's objects
  regparm                     check that -mregparm changes no function that a library's
                              assembler calls
  units                       write the unit table of a library built from C
  unitmatch                   check that a unit table belongs to a library
```

### join

```
Usage: blitzlib join [OPTIONS] OUT [LIB.obj...]

join Blitz Basic 2 library files into one BigLib file

POSITIONALS:
  OUT TEXT REQUIRED           the BigLib file written
  LIB.obj TEXT ...            the library files, in this order

OPTIONS:
  -h,     --help              Print this help message and exit

Every input must be a well-formed AmigaDOS load file; prints "OUT: N libs". Exit
status 0, 1 an input cannot be read or is no load file, or OUT cannot be
written, 2 usage error.
```

Every input must be a well-formed AmigaDOS load file; writes the
BigLib file `OUT` (`tools/lib/biglib/biglib.h`) and prints
`OUT: N libs`.

### extract

```
Usage: blitzlib extract [OPTIONS] BIGLIB WHICH OUT

take the library with that number (or the number of LIB.obj) out of a BigLib
file

POSITIONALS:
  BIGLIB TEXT REQUIRED        the BigLib file
  WHICH NUMBER|LIB.obj REQUIRED
                              the library number, or a library file whose number is taken
  OUT TEXT REQUIRED           the library file written

OPTIONS:
  -h,     --help              Print this help message and exit

Exit status 0, 1 BIGLIB cannot be read or holds no such library, WHICH is no
library file, or OUT cannot be written, 2 usage error.
```

The library with that number of `BIGLIB` (or the number of
the library file `LIB.obj`, e.g. the original of a library built here)
as a file of its own.

### numbers

```
Usage: blitzlib numbers [OPTIONS] FILE...

no library number twice in the FILEs (BigLib or library files)

POSITIONALS:
  FILE TEXT ... REQUIRED      BigLib or library files

OPTIONS:
  -h,     --help              Print this help message and exit
          --allow-33 FILE     a FILE whose library 33 is allowed although it is not literallib
                              (RIDosLib in the RWE variants)

Library 32 and a library 33 other than literallib (the literal characters,
#1018) are refused, but the library 33 of a FILE named by --allow-33. Exit
status 0, 1 a library number is twice (both named) or reserved, or a FILE cannot
be read or is no BigLib or library file, 2 usage error.
```

No two libraries of the `FILE`s (BigLib or library files,
e.g. acidlibs, deflibs and the userlibs of a variant) have the same
number; a clash names both. Library 32 and a library 33 other than
`literallib` are refused: the first byte `$90` is reserved for the literal
characters (#1018, `docs/token-table.md`); `--allow-33 FILE` allows the
library 33 of that file (RIDosLib in the RWE variants).

### check

```
Usage: blitzlib check [OPTIONS] LIB.obj...

check Blitz Basic 2 library files

POSITIONALS:
  LIB.obj TEXT ... REQUIRED   the library files

OPTIONS:
  -h,     --help              Print this help message and exit
          --allow-33          a library 33 other than literallib is allowed (RIDosLib in the
                              RWE variants)

One code hunk, relocations only into it, the library header, the token table
readable up to its end, no reference from the normal code into the error check
area, no error check thunk in the error check area that calls a check function
in the normal code, not the reserved library numbers 32 and 33 (33 only for
literallib, the literal characters, or with --allow-33). Silent if all is right.
Exit status 0, 1 a file is no valid library file (the findings on stderr), 2
usage error.
```

Each file is a valid library file: one code hunk, relocations
only into it, the library header, the token table readable up to its
end, no reference from the normal code into the error check area
(`docs/development.md`, "Checks in the build"), no error check of the
token table in the error check area that is the thunk of a C check
function (`MOVEM.l regs,-(a7):JSR f`, `BLITZ_ERRCHK_THUNK`, also behind
the Blitz/Amiga pair of `BLITZ_ERRCHK_AB`) and calls a function in the
normal code (#1056), not the number 32 or 33
(33 only for `literallib`, identified by its 127 dummy tokens named
`$81`-`$FF`, or with `--allow-33`; #1018). Silent if all is right.

### compare

```
Usage: blitzlib compare [OPTIONS] ORIGINAL NEW [INTENDED]

the declarations of every library of a BigLib file (or of a library file)
against the original

POSITIONALS:
  ORIGINAL TEXT REQUIRED      the original BigLib or library file, or its declaration data
                              (decls)
  NEW TEXT REQUIRED           the BigLib or library file built here
  INTENDED TEXT               the intended differences, one message line per line (# comments),
                              each of them must occur

OPTIONS:
  -h,     --help              Print this help message and exit

Both hold the same libraries in the same order. Prints the differences and a
summary. Exit status 0 no difference, 1 a difference or a stale INTENDED line,
or a file cannot be read, 2 usage error, 77 (skipped) ORIGINAL does not exist
(fetch-originals).
```

The declarations of every library of `NEW` against those of
`ORIGINAL` (BigLib files with the same libraries in the same order, or
two library files): header, entries, `!libfin`. The parts are compared
by structure, each from its own offset: header with header, entry k
with entry k, the end of the table (`$FFFF` and `!libfin`) with the end
of the table, so a longer entry does not move the comparison of the
entries behind it. A part gives one message for its first difference,
`lib N: entry K NAME +$I: …` with `I` the offset inside the part:
`$XX != $YY` (two declaration bytes), `code offset set in only one of
them`, or the kinds of two bytes of different kinds (`declaration byte
$02 != code offset`; `run time byte` for a field filled in at run time
or padding; only a declaration byte is shown with its value); a part of
another length gives `lib N: entry K NAME: $LA != $LB bytes`. Then the
number of entries, the length of the declaration part and the number of
its relocations, if they differ. `INTENDED` lists the
intended differences, one message line per line as printed, `#`
comments; they are not counted, and each must occur (a stale entry is a
difference; `docs/development.md`, "Intended differences"). Prints the
differences and a summary. Without `ORIGINAL` it is skipped. `ORIGINAL`
may be the declaration data `decls` wrote (a text file beginning with
`#` or `library`): the comparison and its messages are the same as with
the library files.

### decls

```
Usage: blitzlib decls [OPTIONS] FILE

the declarations of every library of a BigLib file (or of a library file) as
text

POSITIONALS:
  FILE TEXT REQUIRED          the BigLib or library file

OPTIONS:
  -h,     --help              Print this help message and exit
  -o TEXT REQUIRED            the declaration data to write

Writes what compare compares (no code): the data compare takes as ORIGINAL. Exit
status 0, 1 a library does not read or a file cannot be read or written, 2 usage
error.
```

The declaration data of `FILE` (`tests/data/declarations/`, so the
comparisons with the original libraries need no CD): behind a `#` header,
per library `library<TAB>NUM<TAB>RELOCS` (the relocations inside the
declaration part), `header<TAB>TOKENS`, one line per entry of the token
table and `end<TAB>TOKENS` (the `$FFFF` and `!libfin`). An entry with a
name block is `entry<TAB>K<TAB>NAME<TAB>HELP<TAB>TOKENS<TAB>TOKENS`: its
name and help text, then the bytes in front of the name (kind, forms,
argument types) and those behind the help text's 0 (padding, often
empty); a nullsub (or a name block that is not plain text) is
`entry<TAB>K<TAB>-<TAB>TOKENS`. For example

```
entry	0	PopUpInit	-- initialise the popup window system	0001........000102..0000--------++++++++--------ffff............	
```

`NAME` and `HELP` are written as they are; a backslash is `\\` and any
other byte that is not printable ASCII (control characters, bytes from
`$7F`) is `\xHH`, so reading gives back the same bytes (any other
backslash, `\x00` or an escape of a printable character is an error).
`TOKENS` has two characters per byte: hex digits for a declaration byte,
`..` for a byte filled in at run time or padding, `++++++++` or
`--------` for a code offset that is set or zero. No code and no code
offsets (`tools/lib/blitzlib/blitzlib.h`, `blitzlib_decls_write`).

### cmdref

```
Usage: blitzlib cmdref [OPTIONS] LIB.obj

the command table of a Blitz Basic 2 library file as JSON

POSITIONALS:
  LIB.obj TEXT REQUIRED       the library file

OPTIONS:
  -h,     --help              Print this help message and exit
  -o OUT                      the JSON written (default: stdout); removed first
          --group GROUP REQUIRED
                              the group of the library (acidlibs, deflibs, ...)
          --name NAME REQUIRED
                              the name of the library

The data of the website's command reference,
site/data/libraries/GROUP/NAME.json. Exit status 0, 1 LIB.obj is no readable
library file or OUT cannot be written (no OUT is left), 2 usage error.
```

The command table of the library file as JSON
(`tools/lib/cmdref/cmdref.h`), to `OUT` or stdout; `OUT` is removed
first, so a failed run leaves none.

### entrypoints

```
Usage: blitzlib entrypoints [OPTIONS] FILE...

check the __entrypoint routines of a library's objects

POSITIONALS:
  FILE TEXT ... REQUIRED      the static library or the objects of the library

OPTIONS:
  -h,     --help              Print this help message and exit
          --objdump OBJDUMP REQUIRED 
                              the toolchain's objdump
          --asm ASM ...       the compiler's assembler output of an object, named like the
                              object (its data labels)

A routine compiled with BLITZ_ENTRYPOINT (GCC's __entrypoint: no callee-saved
register saved) and marked by BLITZ_ALIAS_EP must not write a6 without saving it
at its start (the register rule keeps a6), must not be called or jumped into
from other code (GCC does not know that it keeps no d2-d7/a2; identical code
folding makes a function with the same body a jump to it), and must not begin
with a jump into another routine. Data in the code is no code: the labels that
--asm shows to begin data. Silent if all is right. Exit status 0, 1 a finding
(on stderr), 2 usage error.
```

The routines are the C functions with `BLITZ_ENTRYPOINT` that
`BLITZ_ALIAS_EP` makes token table entries (`libs/include/blitzlib.h`):
each is marked by the global symbol `___blitz_entrypoint_NAME` and ends at
the next symbol of `.text`. The check reads `objdump -t` and
`objdump -d` of each `FILE` (`tools/lib/epcheck/epcheck.h`); a finding is
`OBJECT: NAME: ...` or `OBJECT: OFFSET: INSTRUCTION: ...`. objdump
disassembles data in the code (texts, tables) too, and a text can show
as a branch into a routine: `--asm` gives the compiler's assembler output
of each object (`gcc -S`, the file named like the object, as
`blitz_library()` compiles it next to the library), whose labels followed
by a data directive (`.ascii`, `.word`, `dc.w`, ...) begin data up to the
next symbol; nothing there is taken for an instruction.

### regparm

```
Usage: blitzlib regparm [OPTIONS]

check that -mregparm changes no function that a library's assembler calls

OPTIONS:
  -h,     --help              Print this help message and exit
          --with ASM ... REQUIRED 
                              the assembler output of a source (gcc -S -mmangle-regparm, the
                              library's options)
          --without ASM ... REQUIRED 
                              the same with -mregparm=0, named like its --with file

A function of the library's sources that its assembler calls (a thunk's jsr, a
bsr in an assembler block, a BLITZ_ALIAS) must take its arguments where it takes
them without -mregparm: BL_REG on every parameter. A function whose
-mmangle-regparm name differs between the two outputs is refused when the
assembler text of a source names it. Silent if all is right. Exit status 0, 1 a
finding (on stderr) or an unreadable file, 2 usage error.
```

The libraries are compiled with `-mregparm=2` (`cmake/BlitzLibrary.cmake`):
a C function takes its first two integer arguments in d0/d1 and its first
two pointers in a0/a1, a parameter with `BL_REG` keeps its register. A C
caller follows the prototype; assembler does not, so a function that
assembler calls must have `BL_REG` on every parameter (or none, or take
them on the stack by an attribute). `--with` and `--without` are the
compiler's assembler output of the library's sources with
`-mmangle-regparm`, which names a function that takes arguments in
registers after them (`_d0a0@f`, `@f` for SAS/C's assignment): with the
library's options and with `-mregparm=0` added (`tools/lib/rpcheck/rpcheck.h`).
A function whose name differs between the two is refused where the
assembler text of a source (between `#APP` and `#NO_APP`) names it: `_f`,
or the mangled name of an `"i"` operand. A finding is `SOURCE: LINE: TEXT:
the function f is called from assembler, ...` with both names. A call
through a function pointer in assembler is not seen.

### units

```
Usage: blitzlib units [OPTIONS] OUT.lunits OBJECT...

write the unit table of a library built from C

POSITIONALS:
  OUT.lunits TEXT REQUIRED    the table
  OBJECT TEXT ... REQUIRED    the static library or the objects of the library

OPTIONS:
  -h,     --help              Print this help message and exit
          --objdump OBJDUMP REQUIRED 
                              the toolchain's objdump
          --map MAP REQUIRED  the link map of the library (ld -Map)
          --lib LIB.obj REQUIRED 
                              the library file
          --report            print per token entry the units linked for it (its closure) and
                              their bytes

A unit is a section of the objects with contents, placed by the map, other than
the header. Refused, naming the unit and the reference, and no table written: 1
the units do not cover the code behind the header or a byte between them is not
0, 2 a unit crosses the start of the error check area, 3 a token entry lies in
no unit, 4 a reference between sections that is not an absolute long
(PC-relative), 5 the units' relocations are not the library file's (or a long
points outside its target), 6 a reference to the header, blitz_tok (a token
call) or a symbol of no object, 7 init, finit, a !libfin block or an inline
entry, 8 normal code referencing the error check area. Exit status 0, 1 a
refusal (on stderr) or an unreadable file, 2 usage error.
```

The unit table `NAME.lunits` of a library built with `blitz_library(...
UNITS)` (`cmake/BlitzLibrary.cmake`; change compilerlib-routine-linking):
the ranges of the library's code that the compiler can link on their own
and the references between them, with the library's number, the length
of its code and its CRC-32 (format: `shared/libunits/libunits.h`,
[`docs/formats.md`](../../docs/formats.md), "Unit tables
(`NAME.lunits`)"). A unit is an input section of the link
(`-ffunction-sections -fdata-sections`: one per function and object)
other than the header `.blitzlib.head`: its range
from the place the map (`ld -Map`) gives it to its end. The sections and
their relocations come from `objdump -h -t -r` of `OBJECT` (the static
library); the target unit of a relocation is the section it names, or the
section of the symbol it names, so a pointer to the end of an object
belongs to that object. The token table, the relocations and the start
of the error check area come from `--lib`. A unit lies in the error check
area when it starts at or behind that start (flag `LIBUNITS_ERRCHK`).

The refusals (`tools/lib/libunits/lumake.h`), each message `blitzlib
units: LIB: refusal N: ...` naming the unit and the reference: 1 the units
do not cover the code from the end of the header to the end of the
library, or a byte between them is not 0 (alignment padding is 0), or a
section of the map has no objdump; 2 a unit crosses the start of the error
check area; 3 an `error1`, code or `error2` of a token entry lies in no
unit; 4 a reference between two sections is not an absolute long (a
PC-relative one, objdump's `DISP16` and the like; one inside its own
section is resolved there); 5 the relocations of the units are not
exactly the library file's behind the header (one missing, one extra), or
a relocated long points outside its target section; 6 a relocation
targets the header (the token table) or a symbol no object defines
(`blitz_tok`: a token call `ALibJsr`/`BLibJsr`); 7 the library has init,
finit, a `!libfin` block (max block, object handlers) or an inline
(`$A000`) or Blitz/Amiga (`$A001`) entry; 8 a unit of the normal code
references one of the error check area. On a refusal no table is written
(an old one is removed).

What the check cannot see: a unit that falls through into the next one
without a relocation. `BL_ASM_FUNC_` (`libs/include/blitzlib.h`) requires
every assembler block to end with its own return, and a C function ends
with its own; the tests of the change call or place each entry alone.

`--report` prints per token entry the units the compiler links for it,
its closure (`$TOKEN code: N units, BYTES bytes: SECTION...`, and a line
`$TOKEN error checks: ...` for its error checks with runtime error
checking), computed with the placement of `shared/libunits`.

### unitmatch

```
Usage: blitzlib unitmatch [OPTIONS] TABLE.lunits LIB

check that a unit table belongs to a library

POSITIONALS:
  TABLE.lunits TEXT REQUIRED  the table (blitzlib units)
  LIB TEXT REQUIRED           the library file, or a BigLib holding the library

OPTIONS:
  -h,     --help              Print this help message and exit
          --max-units N       refuse a table of more units (0: no limit)

The table must read and name the library's number, the length of its code
(behind the header to the end of the code hunk) and the CRC-32 of that code; in
a BigLib the library of the table's number. Each mismatch is named. Silent if
all is right. Exit status 0, 1 a mismatch or an unreadable file (on stderr), 2
usage error.
```

A loader ignores a table that does not belong to its library and links
the library whole. blitz2 compares only the number and the length; the
CRC-32 is compared here, in the build step that embeds compilerlib and
its table (`programs/blitz2/CMakeLists.txt`). `--max-units` is blitz2's
room for the addresses of compilerlib's units.

## Inputs and outputs

Library files are AmigaDOS load files with one code hunk (layout:
`blitz2.s` `fixlibs`, `tools/lib/blitzlib/blitzlib.h`). `join` and
`extract` write a file; `compare` and `join` report on stdout; `cmdref`
writes the JSON of `site/data/libraries/GROUP/NAME.json`.

## Exit codes

* 0 success;
* 1 a check fails (`numbers`: a number twice; `check`: an invalid
  library file; `entrypoints`, `regparm`: a finding; `units`: a
  refusal; `unitmatch`: a mismatch; `compare`: a difference or a stale intended entry) or an
  input cannot be read, is no library or BigLib file, or the output
  cannot be written;
* 2 usage error;
* 77 `compare`: `ORIGINAL` does not exist (skipped; the CD is not in the
  repository, `fetch-originals`), said on stdout.

Messages go to stderr as `blitzlib SUB: [FILE: ]message`; the findings of
`check` as `FILE: message`.

## Callers

* `join`, `numbers`: `biglib_join()` and `blitz_library(... CHECK)` in
  `cmake/BlitzLibrary.cmake` (every acidlibs and deflibs, every userlib);
  the tests `biglib_check_clash` (`libs/CMakeLists.txt`), `rwe_numbers`,
  `rwe_numbers_VARIANT`, `rwe_numbers_VARIANT_clash`
  (`libs/userlibs/rwe/CMakeLists.txt`).
* `check`: `blitz_library()` in `cmake/BlitzLibrary.cmake`, the step that
  links every library file.
* `cmdref`: `blitz_library(... CMDREF GROUP/NAME)` through
  `tools/blitzlib/cmdref-check.cmake` (the JSON equals the committed one);
  `cmdref_check_broken`, `cmdref_complete`, `cmdref_complete_broken`
  (`libs/CMakeLists.txt`, with `cmdref-complete.cmake`),
  `cmdref_not_a_library` (`tools/tests/CMakeLists.txt`); the target
  `cmdref_update`.
* `decls`: `tools/blitzlib/decls-data.cmake` - the target
  `declarations-data` and the tests `declarations_GROUP_data`,
  `rwe_declarations_NAME_data`, `declarations_data_check_*`
  (`libs/CMakeLists.txt`).
* `compare`: `declarations_acidlibs`, `declarations_deflibs`,
  `declarations_data_broken`, `blitzlibcompare_single*` (`libs/CMakeLists.txt`),
  `rwe_declarations_NAME` (`libs/userlibs/rwe/CMakeLists.txt`),
  `rwe_refbuild_selftest` (`libs/userlibs/rwe/refbuild.cmake`).
* `extract`: `libs/tests/emulator.cmake` (the originals of the library
  tests).
* `entrypoints`: `blitz_library()` in `cmake/BlitzLibrary.cmake`, the
  step that links every library file (on its static library); the tests
  `blitzlib_entrypoints_good`, `blitzlib_entrypoints_broken_a6`, `_call`,
  `_folded` (`libs/CMakeLists.txt`, `cmake/entrypoint/`).
* `regparm`: `blitz_library()` in `cmake/BlitzLibrary.cmake`, the step
  that links every library file (on the object libraries `NAME_asm` and
  `NAME_asm0`); the tests `blitzlib_regparm_good`,
  `blitzlib_regparm_broken_sum`, `_plain`, `_off` (`libs/CMakeLists.txt`,
  `cmake/regparm/`).
* `units`: `blitz_library(... UNITS)` in `cmake/BlitzLibrary.cmake`, the
  step that links the library, after `check` (compilerlib, the test
  library `libs/tests/unitlib`); the test `units_pcrel_broken`
  (`libs/tests/CMakeLists.txt`: refusal 4 on real toolchain output); the
  host tests `libunits` (`tools/tests/test_libunits.cpp`, its logic on
  constructed input) and `libunits_files` (the placement on the built
  test library).
* `unitmatch`: `blitz2_core_library()` in `programs/blitz2/CMakeLists.txt`,
  the step of blitz2's core (compilerlib's table and `compilerlib.big`);
  the tests `blitz2_embed_units_broken`, `blitz2_embed_units_room`.
* Tests: `help_blitzlib`, `readme_blitzlib` (`tools/blitzlib/CMakeLists.txt`):
  host tests, registered only in `build/amiga/host` (in `build/amiga` they
  run together as the single test `host`), like `cmdref_not_a_library`; run
  one with `ctest --test-dir build/amiga/host -R NAME`.

## Example

```
$ blitzlib numbers build/amiga/blitz2/acidlibs build/amiga/libs/acidlibs/fadelib.obj
blitzlib numbers: library number 157 twice: build/amiga/blitz2/acidlibs (library 22) and build/amiga/libs/acidlibs/fadelib.obj (library 1)
$ echo $?
1
$ blitzlib extract archive/cd/ultimate-blitz-basic-2.1/BLITZ2/ACIDLIBS build/amiga/libs/acidlibs/fadelib.obj fadelib.orig
```

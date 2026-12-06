# hunkcheck

Checks the hunks of an AmigaDOS load file that the build or a test made:
the bytes at offsets of the first hunk (`start`), the layout of the hunks
(`layout`), that every CODE/DATA hunk is stored whole (`stored`) and that
the file has only hunk types Kickstart 1.x knows (`kick1`). The
logic is `tools/lib/hunkcheck` (`hunkcheck.h`, on `tools/lib/hunk`),
tested by `tools/tests/test_hunkcheck.cpp`.

## Usage

```
Usage: hunkcheck [OPTIONS] SUBCOMMAND

Checks of the hunks of an AmigaDOS load file.

OPTIONS:
  -h,     --help              Print this help message and exit

SUBCOMMANDS:
  start                       the bytes at offsets of the first hunk of a load file
  layout                      the hunks of a load file: number, types and chip flags
  stored                      no CODE/DATA hunk of a load file is larger than its stored block
  kick1                       the load file has only hunk types Kickstart 1.x's LoadSeg knows
```

```
Usage: hunkcheck start [OPTIONS] FILE SPEC...

the bytes at offsets of the first hunk of a load file

POSITIONALS:
  FILE TEXT REQUIRED          the load file
  SPEC TEXT ... REQUIRED      OFFSET:HEXBYTES, an offset into the first hunk (decimal, or
                              hexadecimal with 0x) and the bytes expected there in hexadecimal,
                              e.g. 0:6100

OPTIONS:
  -h,     --help              Print this help message and exit

Exit status: 0 every check holds, 1 a check fails or FILE cannot be read (a
message on stderr), 2 usage error.
```

```
Usage: hunkcheck layout [OPTIONS] LAYOUT FILE

the hunks of a load file: number, types and chip flags

POSITIONALS:
  LAYOUT TEXT REQUIRED        code|data|bss[+chip],... - the hunks in order, e.g.
                              code,bss,data+chip
  FILE TEXT REQUIRED          the load file

OPTIONS:
  -h,     --help              Print this help message and exit

Exit status: 0 every check holds, 1 a check fails or FILE cannot be read (a
message on stderr), 2 usage error.
```

```
Usage: hunkcheck stored [OPTIONS] FILE

no CODE/DATA hunk of a load file is larger than its stored block

POSITIONALS:
  FILE TEXT REQUIRED          the load file

OPTIONS:
  -h,     --help              Print this help message and exit

Exit status: 0 every check holds, 1 a check fails or FILE cannot be read (a
message on stderr), 2 usage error.
```

```
Usage: hunkcheck kick1 [OPTIONS] FILE

the load file has only hunk types Kickstart 1.x's LoadSeg knows

POSITIONALS:
  FILE TEXT REQUIRED          the load file

OPTIONS:
  -h,     --help              Print this help message and exit

Exit status: 0 every check holds, 1 a check fails or FILE cannot be read (a
message on stderr), 2 usage error.
```

* `start`: each `SPEC`, `OFFSET:HEXBYTES` (an offset into the first hunk,
  decimal or hexadecimal with `0x`, and the bytes expected there in
  hexadecimal), must hold; the first hunk must be code.
  For example `0:6100 4:48e7`: a `bsr.w` at offset 0 and a `movem.l` at
  offset 4.
* `layout`: the hunks of `FILE` in order, `LAYOUT` a comma-separated list
  of `code`, `data` or `bss`, each with `+chip` if it must be loaded to
  chip memory, e.g. `code,bss,data+chip`: their number, types and chip
  flags.
* `stored`: no CODE or DATA hunk is larger than the block stored for it
  in the file (Kickstart 1.x's `LoadSeg` does not clear an unstored tail,
  #963).
* `kick1`: the file has no relocation hunk that Kickstart 1.x's `LoadSeg`
  does not know (`HUNK_DREL32` `$3F7`, `HUNK_RELOC32SHORT` `$3FC`,
  `HUNK_RELRELOC32` `$3FD`); it refuses such a file (`IoErr` 121). vasm
  writes them so unless it is run with `-kick1hunks`.

## Inputs and outputs

Input is an AmigaDOS load file (read by `tools/lib/hunk`). Nothing is written if every
check holds; each failed check is one line on stderr.

## Exit codes

* 0 every check holds;
* 1 a check fails, or the file cannot be read or is no load file;
* 2 usage error (every command line the parser refuses).

Messages go to stderr: a failed check as `FILE: message` (from the
library), a file that cannot be read as `hunkcheck SUB: FILE: message`.

## Callers

* `start`: POST_BUILD of the launcher `blitz2`
  (`programs/blitz2/CMakeLists.txt`), `tedoracle`
  (`programs/ted/tests/oracle/CMakeLists.txt`), `tedstub`
  (`tests/corpus/amiga/CMakeLists.txt`).
* `stored`: POST_BUILD of the launcher `blitz2`.
* `kick1`: the build steps of `ted_ref` and `blitz2_ref`
  (`programs/ted/CMakeLists.txt`, `programs/blitz2/CMakeLists.txt`); its
  tests `hunkcheck_kick1_ON` and `hunkcheck_kick1_OFF` (must fail: assembled
  without `-kick1hunks`) run `cmake/check-kick1hunks.cmake` on
  `tools/tests/data/kick1hunks.s`.
* `layout`: POST_BUILD of the launcher `blitz2`, `tests/ab3/cli.cmake`, the cases of `tests/ab3/CMakeLists.txt`
  with a hunk layout (`HUNKS`).
* Tests: `help_hunkcheck`, `readme_hunkcheck`: host tests, registered only
  in `build/amiga/host` (in `build/amiga` they run together as the single
  test `host`); run one with `ctest --test-dir build/amiga/host -R NAME`.
  (`tools/hunkcheck/CMakeLists.txt`).

## Example

```
$ hunkcheck start build/amiga/blitz2/blitz2 0:2f2f0004
$ hunkcheck layout code,bss build/amiga/blitz2/ted
build/amiga/blitz2/ted: hunk 1 is data, expected bss
$ echo $?
1
```

# hunkcheck

Checks the hunks of an AmigaDOS load file that the build or a test made:
the bytes at offsets of the first hunk (`start`), the layout of the hunks
(`layout`), and that every CODE/DATA hunk is stored whole (`stored`). The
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
  #963; `cmake/baserel-nostart.ld`).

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

* `start`: POST_BUILD of `ted` (`programs/ted/CMakeLists.txt`), `ab3cli`
  (`programs/ab3cli/CMakeLists.txt`), `tedoracle`
  (`programs/ted/tests/oracle/CMakeLists.txt`), `tedstub`
  (`tests/corpus/amiga/CMakeLists.txt`).
* `stored`: POST_BUILD of `ab3cli` (`ted` clears its bss in its entry
  stubs and checks their bytes with `start`).
* `layout`: `tests/ab3/cli.cmake`, the cases of `tests/ab3/CMakeLists.txt`
  with a hunk layout (`HUNKS`).
* Tests: `help_hunkcheck`, `readme_hunkcheck`: host tests, registered only
  in `build/amiga/host` (in `build/amiga` they run together as the single
  test `host`); run one with `ctest --test-dir build/amiga/host -R NAME`.
  (`tools/hunkcheck/CMakeLists.txt`).

## Example

```
$ hunkcheck start build/amiga/blitz2/ted 0:6100 4:48e7
$ hunkcheck layout code,bss build/amiga/blitz2/ted
build/amiga/blitz2/ted: hunk 1 is data, expected bss
$ echo $?
1
```

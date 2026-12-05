# bytepatch

Writes a copy of a file with a few bytes replaced at a fixed offset, and
only where the file holds the bytes the patch expects: a patch of a file
that is not the one it was made for fails instead of damaging it. It is
the build step behind a benchmark target taken from the original with one
named fix (`tests/perf`, header `; @orig-patch`). The logic is
`tools/lib/bytepatch`, tested by `tools/tests/test_bytepatch.cpp`.

## Usage

```
Usage: bytepatch [OPTIONS] IN OUT OFFSET EXPECT REPLACE

A file with bytes replaced at an offset, if the file holds the expected bytes.

POSITIONALS:
  IN TEXT REQUIRED            the file to patch
  OUT TEXT REQUIRED           the patched file, written only when the expected bytes are there
  OFFSET TEXT REQUIRED        where the patch starts (decimal, 0xHEX)
  EXPECT TEXT REQUIRED        the bytes that must be at OFFSET, as hexadecimal digits
  REPLACE TEXT REQUIRED       the bytes put there, as many as EXPECT

OPTIONS:
  -h,     --help              Print this help message and exit

Exit status 0 patched, 1 IN cannot be read, the bytes at OFFSET are not EXPECT
(OUT is not written), the arguments are no numbers or lengths differ, or OUT
cannot be written, 2 usage error.
```

`OFFSET` is decimal or `0x` hexadecimal; `EXPECT` and `REPLACE` are pairs of
hexadecimal digits without blanks and of the same length. `OUT` is written
only when the bytes at `OFFSET` are `EXPECT`.

## Exit codes

* 0 patched;
* 1 `IN` cannot be read, the patch lies outside the file, the bytes at
  `OFFSET` are not `EXPECT`, `OFFSET` is no number, `EXPECT` or `REPLACE`
  are no hexadecimal digits or differ in length, or `OUT` cannot be written
  (`OUT` is not written);
* 2 usage error.

Messages go to stderr as `bytepatch: FILE: at offset 0xN: expected HEX,
found HEX` and the like.

## Callers

* `tests/perf/CMakeLists.txt`: the patched copy of an original library for
  the orig pass of a benchmark program (`; @orig-patch`).
* Tests: `help_bytepatch`, `readme_bytepatch`, `bytepatch_tool` (the tool
  on files, with broken input) and the snitch program `bytepatch`
  (`tools/tests/test_bytepatch.cpp`): host tests, registered only in
  `build/amiga/host` (in `build/amiga` they run together as the single test
  `host`); run one with `ctest --test-dir build/amiga/host -R NAME`.

## Example

```
$ build/amiga/host/tools/bytepatch/bytepatch ciatrklib.obj patched.obj 0xc8a 203900000001 70004e714e71
```

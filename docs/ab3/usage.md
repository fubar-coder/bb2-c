# blitz2-ab3: AmiBlitz3 sources

`blitz2-ab3` (in `build/<preset>/blitz2/`) is the compiler extended by
AmiBlitz3's mode (docs/ab3/variant.md): it compiles a Blitz Basic 2
source exactly as `blitz2` and an AmiBlitz3 source with AmiBlitz3
v3.14.0's token list and its binary libraries (AB3 mode). It is a
command-line compiler: from the shell it compiles one source without
the editor, with the option names of AmiBlitz3's CLI mode (started
without options it prints the usage, return code 20):

```
blitz2-ab3 -s SOURCE -e EXE [-r] [-mode ab3|bb2] [-w LIST] [-werr LIST]
```

| Option | |
|---|---|
| `-s`, `-source FILE` | the source: text (tokenised while loading, as TED does) or tokenised |
| `-e`, `-exe FILE` | the executable to write |
| `-r`, `-release` | no runtime error checking, no debugger, no debug information |
| `-mode ab3\|bb2` | force the mode (an extension of this repository) |
| `-w LIST` | the warnings that are shown (an extension of this repository) |
| `-werr LIST` | the warnings that are errors (an extension of this repository) |
| `-h`, `-help` | the usage |

**Warnings.** The compiler's warnings have names: `resclash` (a
constant defined with different values by two residents) and the type
warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`,
`longwrap`, `datafrac`, `quickwrap` (OpenSpec change
`type-system-rework`), `decwrap` and `decpattern` (change
`decimal-constant-intent`): each
place where one of the named exceptions of the type rules gives another
type than the standard rules (a whole division that keeps its fraction
under a Quick or Float destination, `divfrac`, or beside a Quick,
`divquick`; the top operation with a Quick under a Float destination
computed in Float, `floattop`; a whole right shift with fraction bits
under a Quick destination, `shiftfrac`; a left shift of a Quick at the
top under a Quick destination that wraps, `shiftwrap`), a Float constant beyond the
Long range converted to a Long (`longwrap`), a `Data.b` value with a
fraction, which the Byte cuts (`datafrac`), and a whole constant that
loses bits in the wrap to a Quick (`quickwrap`: `fl.q=$10000`,
`fl=40000`, `y.q=1 LSL 16`; not a `$` or `%` pattern of 16 bits such as
`fl=$FFFF`, nor a `#` constant of such patterns: `#HIRES=$8000`), and a
calculation of decimal constants beyond the Long range that keeps its low
32 bits where a whole value is needed (`decwrap`: `l.l=2147483647+1`;
#1321), and a decimal constant that `=`, `<>` or a `Case` reads as the
bit pattern of a Byte, Word or Long (`decpattern`: `w=36864`,
`l=4294967295`; D-057). A
type warning names its
line; on the console every place
is printed, the editor shows none (until a non-blocking display exists).
It keeps two sets: the warnings that are shown and the warnings that are
errors; a warning that is not shown is never an error. The source's
setting (the editor's "WARNINGS: OFF / ON / ERRORS" in the second
options requester, `.xtra` word +24; the default ON: all shown, none an
error) is the start; `-w` and `-werr` change it. A LIST is
comma-separated items, applied left to right: `all`, `none`, `NAME`
(add), `-NAME` (remove); several `-w` (`-werr`) are applied in order.
Examples: `-w -resclash` or `-w all,-resclash` (the clash is not
reported), `-werr resclash` (it is an error). A warning is printed as
`SOURCE: warning: MESSAGE [NAME]` (with `:LINE` when it has a line); a
compile with warnings and no error ends with return code 5 (AmigaDOS
`RETURN_WARN`: with the Shell's default `FailAt 10` a script goes on
and can test it with `If WARN`; `FailAt 5` makes warnings stop it). A
warning that is an error is printed and counted as an error (return
code 10). An unknown name or an empty item is an argument error (20).

The mode is AB3 for a text whose first line is AmiBlitz3's embedded
header (`; XTRA`), for a file named `*.ab3`, and for a tokenised source
whose companion `.xtra` has AmiBlitz3's format; anything else is BB2.
The options of the compile come from the embedded header, else from the
companion `SOURCE.xtra`, else they are the compiler's own. Includes of
text are tokenised the same way with the program's token list; a
tokenised include of the other mode is refused. Relative names
(source, executable, includes) are relative to the shell's current
directory. Errors go to the console – a compile error as
`FILE:LINE: MESSAGE`, inside an include with the include's name and
line – and the return code is 0 (compiled without warnings), 5
(compiled with warnings), 10 (compile error, also a missing library
file or resident of AB3 mode, or a warning that is an
error; also when warnings came before it) or 20 (argument or set-up
error). AmiBlitz3's other options
(`-d`, `-run`, `-dump`, `-PED`, `-save`, …) are refused with 20.

Structure (docs/ab3/variant.md, "Structure"): both programs link one
core, the chunk files of `programs/blitz2/src` compiled once (CMake
object library `blitz2_core`). Where AB3 mode differs, the core calls an
extension point declared in `src/ext.h`: `blitz2` links `src/ext_bb2.c`
(BB2 only, nothing handled), `blitz2-ab3` the AB3 modules `src/ab3*.c`
(`ab3main.c` command line and editor, `ab3libs.c` libraries, `ab3res.c`
residents, `ab3inc.c` includes, `ab3tok.c` mode and token list; their
shared state in `ab3.h`) with `shared/xtra` and `shared/ab3job`. New AB3
behaviour (G2 on) goes behind such a point, not into the chunk files;
the link of both programs refuses `BLITZ2_AB3` in `src/` except in
`src/ext.h` (`programs/blitz2/checkcore.cmake`).

AB3 mode needs AmiBlitz3's files under `Blitz3:` (`BlitzLibs/baseLibs`,
`utilLibs`, `OsLibs`, `csLibs`, `BlitzLibs/UserLibs/`,
`BlitzLibs/Residents/`); BB2 mode the `blitz2:` directory as `blitz2`.
Example, with `blitz2:` the directory of `build/<preset>/blitz2/` and
`Blitz3:` an AmiBlitz3 v3.14.0 directory (`archive/amiblitz3/github-58a11658/`
after `fetch-originals` has its `BlitzLibs/` and the test program used
here):

```
cd Blitz3:
blitz2:blitz2-ab3 -s Sourcecodes/Amiblitz3/Tests/atoi.ab3 -e RAM:atoi
RAM:atoi
```

The run (`programs/blitz2/src/clirun.c`, AB3 mode's parts in
`ab3cli.c`) is a headless editor linked into `blitz2-ab3`: the services
of `shared/edstub` without a screen, TED's core for loading and
tokenising, `shared/xtra` for the header.

The emulator tests `ab3_cli_1` … `ab3_cli_N` (`tests/ab3/cli.cmake`, in
blocks of cases) compile AmiBlitz3's
test programs and the cases of `tests/ab3/cli/` this way, run them and
compare the console output, the programs' output and the return codes
with expect files (`results match`, `tools/results`; docs/ab3/variant.md, "The command
line"); `ab3_cli_ref_1` … compile the AmiBlitz3 cases with AmiBlitz3
v3.14.0's own compiler in CLI mode and compare the programs' output
with the same files (their differences: docs/ab3/variant.md).
The run-output cases are tests of the BASIC test model in
`tests/ab3/model/` (`ab3_FILE__CASE` on blitz2-ab3 and
`ab3_FILE__CASE_oracle` on AmiBlitz3's compiler, both from the command
line; `tests/README.md`, "Tests of AB3 mode").
`ab3_tokenise` (`tests/ab3/tokenise.cmake`) compares the tokens of AB3
mode with AmiBlitz3's: AmiBlitz3 writes the lines it loaded (`-save
NAME.bb2`), `bbsrc ab3-cmp` tokenises the same sources with
`shared/tokenizer` (docs/ab3/variant.md, "AB3 mode's tokeniser").

# Development: IDE and checks in the build

## IDE (CLion and others)

The build uses two compilers: the m68k-amigaos-gcc for everything that
runs on the Amiga, the native compiler for the host side (`host/`: the
tools the build uses and the host tests). One CMake build has one
compiler per language, so the m68k build runs the host side as
`ExternalProject` (`build/<preset>/host`) – an IDE does not see its
targets. Hence two profiles from `CMakePresets.json`:

* **`amiga`** (or `amiga-debug`): the real build. Editing, navigation and
  building of blitz2, ted and the libraries; the m68k programs do not run
  on the host – their tests run through CTest (the emulator tests in
  Amiberry). Without a preset the m68k toolchain is the default too.
* **`native`** (`BLITZ2_HOST=ON`, `build/native`, Debug): only the host
  side as a project of its own, native compiler – every tool and host
  test is a target of its own, to run and debug in the IDE; CTest lists
  its tests one by one (`ctest --preset native`).

CLion reads the presets as CMake profiles (Settings → Build, Execution,
Deployment → CMake: enable `amiga` and `native`; the profile CLion adds
itself, `Debug` in `cmake-build-debug`, is not needed). The toolchain is
found through `PATH`, else in `/opt/amiga` or `/opt/m68k-amigaos`, else
set `AMIGA_TOOLCHAIN_PREFIX` (environment or cache). Tests are not
projects of their own: they are targets of the same CMake project,
registered with `add_test`, and run by CTest – in CLion through a CTest
run configuration (labels as arguments, e.g. `-LE emulator`). The host
tests use snitch (a Catch2-like framework), which CLion does not know
as a test framework; they run as CTest tests and as plain programs.
`.clangd` (generated) is for clangd-based editors; it holds the m68k
options clangd does not know.

The first configure writes `.clangd` (from `cmake/clangd.in`, with the
include paths of the toolchain found; not in the repository). After
changing the toolchain, delete `.clangd` and configure again; switch off
with `-DBLITZ2_CLANGD=OFF`.

## ccache

The C and C++ compilations go through ccache when a ccache 4.14 or later
is found: the m68k side (libraries, blitz2, TED), the host side (the
`ExternalProject` in `build/<preset>/host`), the `prev` build and the
`native` profile. `-DBB2C_CCACHE=OFF` builds without it; `ON` with a
ccache that is missing or older stops the configure. A launcher given as
`-DCMAKE_C_COMPILER_LAUNCHER=...` is taken as it is (for both languages
and the host side). `cmake/ccache.cmake` sets it up; the configure names
the ccache and its cache directory.

The settings are on ccache's command line (`ccache KEY=VALUE ...
compiler`, manual "Configuration": before the environment and every
configuration file), so a `ccache.conf` of the user cannot weaken them;
the cache directory and its size stay the user's:

* `sloppiness=` (none), `depend_mode=false`, `run_second_cpp=true`,
  `compiler_check=mtime`: ccache's defaults, fixed so that what counts as
  the same compilation does not depend on the user's configuration.
* `base_dir=SOURCE` (and the build directory if it is not below the
  source directory), `absolute_paths_in_stderr=true`: the absolute paths
  below it are made relative to the working directory before the
  compiler sees them, so another checkout (a git worktree) at another
  path shares the cache; warnings name the files with absolute paths
  again. The compiler then sees relative paths: `__FILE__` and the paths
  in debug information change. The results have neither (`__FILE__` is
  only in host code: TED's `ORIG_HAZARD` with `TED_HOST`, the snitch
  messages), so they stay the same; a build with debug information
  (`-g`: `amiga-debug`, `BLITZ2_COVERAGE`) or `HOST_COVERAGE` (its
  `-fprofile-filter-files` matches absolute paths) gets no `base_dir`
  (and shares nothing with other paths: ccache hashes the working
  directory with `-g`). The `prev` build has `base_dir` =
  `build/<preset>/prev` (its sources and build directory), so the prev
  builds of all worktrees share their cache.

`#embed` (TED's `res.c`, two RWE userlibs, `tools/lib/amiga_emulation`,
`tools/tests/test_covsel.cpp`) is why 4.14 is needed: its NEWS ("Added
detection of C23 `#embed` directives in direct and depend mode ...,
preventing false cache hits") - an older ccache could return the object
of an old embedded file in the direct mode. A source with `#embed` is not
taken from the direct mode; the preprocessor mode hashes the output of
`gcc -E` (manual, "The preprocessor mode"), which holds the embedded bytes
(GCC's cpp manual, "Binary Resource Inclusion": the directive expands to
the byte values). The tests `ccache_embed` (m68k compiler) and
`ccache_embed_host` (host compiler, in `host`) compile a source with
`#embed` through the build's launcher into a cache of their own: a second
compilation must be a hit, one with a changed embedded file must give the
compiler's new object; `ccache_embed_broken` and `ccache_embed_host_broken`
write the embedded file unchanged, which must fail as a stale cache hit.
Without a launcher they are skipped.

A cache hit replays the compiler's warnings, so a clean rebuild from the
cache shows the same warnings (none). The Amiga object format names its
output file (the `HUNK_UNIT` of an object file): a source compiled with
the same options into two object files (`literallib.c` for acidlibs and
the userlib) can get the object of the other one from the cache, which
differs in that name only; the linked and stripped results do not hold it.
A clean build fills about 12 MB of cache (the prev build as much again):
ccache's default `max_size` of 5 GiB is plenty; keep the cache out of
`/tmp` (a tmpfs, cleared on reboot).

## Function comments and the references

The functions are documented with Doxygen comments
(`/** @brief ... @param ... @return ... */`), which clangd shows on
hover and from which the API reference of the website is made.

* A `@brief` is one sentence: what the function, type or macro is or
  does. Everything else (how it works, limits and how they are derived,
  the original's routine) follows after a blank line as the detailed
  description. Comments describe the code as it is; which change or
  measurement produced it belongs in the docs (`docs/`) or the change's
  design, not in the code.

In the libraries:

* The `@brief` of a routine that implements a Blitz command starts with
  the command's name (`@brief WMouseY - ...`, `@brief GTMenuItem
  GTMenuList#,...: ...`); a routine for several commands names them all.
  The Blitz syntax itself stays in `BLITZ_NAME`.
* `@param NAME REG: ...` and `@return REG: ...` give the register
  (`@param a d0: the dividend`, `@return d0: the quotient`); a void
  routine has no `@return`; what it keeps is a sentence (`Returns
  nothing (all registers kept).`).
* Routines in assembler (`BLITZ_INLINE`, `BLITZ_ASM_ROUTINE`,
  `BLITZ_AB_ROUTINE`) have no C parameters and no C result: their
  register arguments are `@arg` items and their result a paragraph
  `@par Result` followed by `REG: ...`.
* A global function name occurs only once in the input of the API
  reference: Doxygen joins global functions of one name across files,
  so one library's page would show another's description. A routine
  that only its own file refers to is `static` (init/finit routines in
  C such as `codeinit`, `a_doblit_c`); an entry point in assembler (a
  thunk, `BLITZ_ASM_ROUTINE`, `BLITZ_INLINE`, ...) whose name another
  library also has gets the library's name as prefix
  (`audiolib_codeinit`, `debuglib_docall`). Comments keep the original's
  label (`codeinit`).
* Original bugs: `BUG(orig) (#NNN)` while not fixed, `Fixed (#NNN)`
  once fixed, `By design (#NNN)` where the original tests the input only
  with runtime error checking on purpose, or where a behaviour of an
  extension of the port is no bug (issue label `as-designed`).
  A bug whose issue is closed as won't fix or not planned keeps
  `BUG(orig) (#NNN)` and is listed under the heading "Kept on purpose
  (not fixed, decision)" in the port document and the library header,
  apart from the bugs still open. Blitz notation (`#ld0`, `Window#`) is
  no link.

## Fixing an original bug

Original bugs are fixed deliberately (CLAUDE.md "Original bugs are fixed
deliberately"; spec `testing/bug-fix-workflow`). A fix delivers:

1. one issue per bug;
2. in the fix commit: the code change; the test of the expected
   behaviour - the bug-orig test gets `fixed-orig = NNN` in its `ID.test.toml`
   (a test of the old form: the header `; @fixed-orig #NNN`; another suite: its
   equivalent; the test of an extension of the port: `extension = NNN`)
   and must come out FIXED in
   `ctest --preset all` (`tests/README.md`, "Fixed tests"); the comment
   `BUG(orig) (#NNN)` becomes `Fixed (#NNN)`; the entry in
   `docs/*/deviations.md` as an intended deviation of kind F; the
   changed results (executables, TED's files, library files) named in
   the commit message, every other result byte-identical to the
   previous commit; and a line `Fixes #NNN` in the commit message
   (GitHub closes the issue on the push). "fix", "fixes" or "fixed"
   (also "close(s)", "resolve(s)") followed by `#NNN` appears in a
   commit message only in that line: GitHub closes the issue for any
   of them, also in the name of a `[fixed #NNN]` test case. Write such
   a name rephrased ("the fixed case of #NNN");
3. for a fix that a program or its author can notice in the language,
   the compiler's results or a library (not a fix in TED, not a fix
   without a visible effect such as a leak, a wrong free size, or a case
   only under out of memory or a read error; those keep their kind-F
   entry and their issue only): the entry on the website page of fixed
   original bugs
   (in `site/src/content/docs/docs/compared-with-original/`: for the compiler
   `language.md` (what a source may contain), `expressions/index.md`
   (the value of an expression) or `compiled-programs.md` (the generated
   program), then `libraries/` with
   `commands/`, `userlibs/` and `amigaos.md`: a row in its group's table
   (What was wrong | Now | Issue) or a one-sentence entry; a fix of level 3
   or 4 is an entry of its own with the program (the original's and the
   port's comments) and "What to change"; a source the original refused
   and the port accepts also goes to "Forms the original refused" on
   `extensions.md`),
   and the issue's row in the overview of fixed bugs
   (`site/data/fixoverview.yaml`: severity by the level texts at the top
   of that file, topic, library or command, one sentence `text`, one
   short sentence `short`, page and anchor, `site/README.md`); the site
   build fails for an issue linked on one of these pages without a row;
4. the label `fixed-in-port` on the issue (every fix);
5. after the push: the issue is closed (by `Fixes #NNN`; otherwise with
   a comment naming the commit).

A bug not fixed yet keeps its `BUG(orig)` comment and its bug-orig test,
which comes out REPRODUCED in `ctest --preset bug-orig`. A case closed
with the label `as-designed` (the original tests the input only in its
error check area, BB2 style, or a behaviour of an extension of the port
is no bug) keeps a note `By design (#NNN)` instead of
`BUG(orig)`; its bug-orig test may stay and come out REPRODUCED, it
documents the behaviour without runtime error checking. The test is
judged against `ID.orig`, the recorded observation of the original
(`ID.expect` is the correct behaviour); no session of the original runs
in the normal tests. A new test gets its `ID.orig` once from the target
`bug-orig-record` (`-DBUG_ORIG_RECORD_FILTER=ID`; needs Amiberry and the
CD; two runs that must agree), and the file is committed with the test;
the target writes nothing but the `.orig` files. The compare tests
`bug_orig_record_ID` (`ctest --preset originals`) run the original
compiler and TED, compare them with the `.orig` files and write nothing
(`tests/README.md`, "Recorded originals"). A fixed test (`; @fixed-orig #NNN`,
also in a TED `tests/bug-orig/ted/ID.drv`: no pair there, TED-C under
the CD's blitz2 is judged by the script's expectations alone, FIXED or
REGRESSED, `tests/README.md` "bug-orig tests of TED") keeps its
`ID.orig`: the original's side of the pair (configuring stops if it is
missing).

The instruction comparison of the acidlibs routines that stay assembler
(`asmcmp_runerrlib`, `asmcmp_debuglib`, `asmcmp_dhandlerlib`,
`asmcmp_memacclib`, `asmcmp_bb2mullib`; `refcheck asm`, the routine lists of `asm_check` in
`libs/acidlibs/CMakeLists.txt`) lists only routines still equal to the
original: a fix that changes a listed routine removes the routine from
its `asm_check` list in the same commit and names it in the commit
message. There is no list of intended differences for instructions.

The expected data that came from the originals changes in the fix commit
as well, never the test scenario around it (what the test program does;
a change of the scenario is a test commit of its own). Comments and notes
in the test program may change with the fix (`tests/README.md`):

* a corpus program's output (`tests/corpus/expect/PASS/NAME.out`,
  `NAME.serial`): a fix that changes it makes it the pair
  `NAME.orig.out` (the original's) / `NAME.fixed-N.out` (the port's),
  written by
  `cmake --preset amiga "-DCORPUS_UPDATE_FIX=PASS:NAME#N"` and
  `cmake --build --preset amiga --target corpus-expect-update`, checked
  with `git diff tests/corpus/expect` ("Corpus"); fix-scope covers it;
* a compile result of a CD source (`tests/data/blitz2-cd.tsv`): the target
  `blitz2-cd-update` rewrites the row, a note `#NNN: ... (2.10: ...)`
  names the CD's result ("Corpus"); another executable of a source that
  still compiles needs nothing (executables are not compared with the
  original);
* an output of TED's detok, tokit2 or load and save
  (`tests/data/ted-oracle.sha256`): the row gets the port's hash and a
  note `#NNN: ... (TED 1.1: HASH)` with the original's ("Oracle data of
  the TED tests").

The target that regenerates the file from the original (`ted-oracle`,
`blitz2-cd-reference`) keeps those rows.

**API reference** (C developers): `Doxyfile` in the repository root,
over `libs/include`, `deflib.h`, the sources of acidlibs and of all
userlibs (`libs/userlibs`, a new userlib directory is included), and
`shared/` (main page `docs/api-mainpage.md`). Not part of
the CMake build: the Pages workflow runs it in
`ghcr.io/doxygen/doxygen:Release_1_16_1` with warnings as errors into
`site/public/api/` (not committed), served as `/bb2-c/api/`. A comment
error (a `@param` of no parameter, a `@return` on a void routine, an
unclosed backquote) fails the publication of the site; run it locally
as `site/README.md` describes, or as the ctest `api_doxygen` (label `site`,
out of tree, skipped without podman or the image; `api_doxygen_broken`
checks that a bad `@param` fails it).

**Command reference** (Blitz programmers): the command tables of the
built library files, `blitzlib cmdref`, committed in `site/data/libraries/`
and rendered by the site build (`site/README.md`); checked in the build, see
below.

## Checking a rework against the previous commit

A rework changes no result; a fix changes only the results its commit
names (CLAUDE.md "Acceptance"). The build of the previous commit, the
`prev` build, makes that a test:

```
cmake --preset amiga -DBLITZ2_PREV=ON   # once; HEAD~1, or a revision, or a build directory
cmake --build --preset amiga            # builds build/amiga/prev/ from git archive (the checkout stays untouched)
ctest --preset all                      # prev_results, corpus (config prev), ted_ab (Pc), the CD, the compiler tests, the site examples
```

`prev_results` compares `acidlibs`, `deflibs` and every library file
byte by byte. The corpus compares the executables of the previous
compiler with those of the current one, the same for the CD's sources
(`corpus_cd_prev`), the sources of `tests/blitz2` and
of the compiler's bug-orig tests (`compiler_prev`, `bug_orig_ID_prev`, ...),
and the site examples, and `ted_ab` runs the previous
TED. `-DPREV_INTENDED=ON` or a list names the differences a fix changes,
each of which must really differ: a library path
(`libs/acidlibs/2dlib.obj`), `corpus:NAME` (also `corpus_runerr:NAME` and
the other corpus passes) for a corpus source, `ted_ab:CASE[:Cc-Pc]`
for a TED A/B case, `corpus_cd_prev:PATH` for a CD source, `compiler_prev:ID` /
`bug_orig_ID_prev:ID` for a compiler test, `site_examples_run:NAME`, e.g.
`-DPREV_INTENDED="libs/acidlibs/2dlib.obj;corpus:t01_int;corpus_runerr:t01_int"`.
A run that finds differences prints the list to quote in the commit
message (`prev differs in: PREV_INTENDED="..."`). Options, what is compared and how the
tests are skipped without a prev build: `tests/README.md`, "The prev
build". Without the option nothing of this is configured or built;
`prev_results` is then skipped.

## Checks in the build

The build checks its results itself; if a check fails, the result counts
as not built, and nothing that depends on it is built (the next run checks
again):

* the toolchain, at configure (`cmake/check-toolchain.cmake`):
  m68k-amigaos-gcc 16.2-rc29 or later by the first line of its
  `--version`: `(AmigaDev X.Y[.Z][-rcN])` read as the SemVer version
  X.Y.Z[-rc.N] and compared with 16.2.0-rc.29 by SemVer precedence (the
  core first; with an equal core, the final version above every rc, the
  rc numbers as numbers); an earlier version or a line in another form is
  refused, then what the build relies on - `__saveds` loads a4 (`jsr
  ___restore_a4`), and the NDK's varargs wrappers are `static inline` (a
  file that calls none holds none, with
  `-fno-toplevel-reorder` as the libraries are compiled), and an
  `__entrypoint` routine is not folded with a plain function of the same
  body (identical code folding; `BLITZ_ENTRYPOINT`), and `__far` on an
  object of a struct type defined before gives no warning and puts the
  object into `.bssfar`, addressed absolutely (TED's `scdata`). ctest
  `toolchain_saveds_broken`, `toolchain_varargs_broken`,
  `toolchain_icf_broken`, `toolchain_far_broken`,
  `toolchain_far_near_broken` (`cmake/toolchain/`); the version check on
  given lines: `toolchain_version_rc28_broken`,
  `toolchain_version_rc3_broken`, `toolchain_version_16_1_rc40_broken`,
  `toolchain_version_format_broken` (refused) and `toolchain_version_rc29`,
  `toolchain_version_rc100`, `toolchain_version_final`,
  `toolchain_version_16_2_1`, `toolchain_version_16_3_rc1`,
  `toolchain_version_17_0` (accepted).
* every library file (`blitzlib check`, in the same step as link and
  strip): one code hunk, relocs only into it, library header, token table
  readable up to the end, no reference from the normal code into the error
  check area (without the debugger it would point behind the end of the
  code; the originals have such references, the port has them fixed), and
  in a user library (number 0-255) no entry with a token (statement,
  function, command, AmigaOS call, dumtoke) behind the 127th entry,
  counted as the compiler counts them (every entry, nullsubs included,
  from number×128+1): a token behind the block is the next library's
  number, and the compiler ends a library's range where the next loaded
  library's begins (#960), so such an entry is found only while that
  number is free (AmiBlitz3's libraries 15 and 217 rely on that; the
  libraries of this build keep within their block). Nullsubs behind it
  (init, finit, the object handlers of `!libfin`) are allowed, doslib
  has two. An error check of the token table (`!subs` error1/error2) in
  the error check area that is the thunk of a C check function
  (`BLITZ_ERRCHK_THUNK`, also behind a Blitz/Amiga pair of
  `BLITZ_ERRCHK_AB`) must call into the area: a check function in the
  normal code stays in every program, also without the debugger (#1056).
  Checks in the normal code are not reported (maxlenlib and 2dlib keep
  theirs there, as the originals do).
  `acidlibs`/`deflibs`
  are made only from checked libraries.
* the sources of every library file (`cmake/check-asm-sections.cmake`,
  in the same step, before the link): no section directive (`.section`,
  `.text`, `.data`, `.bss`) at the start of an assembler line in a
  string literal. GCC does not see a section switch in assembler text,
  so its next function of the section it believes current can land in
  another one (#1056, #1057); a library's assembler is in the functions
  of `blitzlib.h` (`BLITZ_ASM_ROUTINE`, `BLITZ_ASM_BLOCK`,
  `BLITZ_ERRCHK_ASM`, the thunks), whose section GCC chooses. Allowed:
  `.section .blitzlib.head` (dhandlerlib's code in the header section).
  ctest `blitzlib_asm_sections_broken`, `blitzlib_asm_sections_good`:
  the check with broken and with good input.
* the `__entrypoint` routines of every library file (`blitzlib
  entrypoints` on its static library, in the same step, before the
  link): a C function with `BLITZ_ENTRYPOINT` (GCC saves no callee-saved
  register in it), marked by `BLITZ_ALIAS_EP` (or `BLITZ_EP_MARK` for
  the Blitz mode code of a Blitz/Amiga routine), must not write a6
  without saving it at its start (the register rule keeps a6, and GCC
  then uses a6 as a free register; `BLITZ_EP_KEEP_A6` keeps it from
  doing so), must not be called or jumped into from other
  code (GCC does not know at a call site that it keeps nothing), and must
  not be folded with a function of the same body (identical code folding;
  the minimum toolchain does not fold an `__entrypoint` routine, checked
  at configure). Data in the code (texts, tables), which objdump
  disassembles too, is no code: the compiler's assembler output of the
  library's sources (`gcc -S`, the target `NAME_asm`) names the labels
  that begin data. ctest
  `blitzlib_entrypoints_broken_a6`, `_call`, `_jump` and
  `blitzlib_entrypoints_good` (`cmake/entrypoint/`); the data labels:
  the host test `epcheck`.
* the functions that a library's assembler calls (`blitzlib regparm`, in
  the same step, before the link): the libraries are compiled with
  `-mregparm=2` (`cmake/BlitzLibrary.cmake`), which moves the arguments
  of a C function into d0/d1/a0/a1 unless a parameter has `BL_REG`; a
  C function that assembler calls (a thunk's `jsr`, a `bsr` in an
  assembler block, a `BLITZ_ALIAS`) must keep its interface, so it has
  `BL_REG` on every parameter. The sources are compiled to assembler
  with `-mmangle-regparm` (a function is named after its argument
  registers) twice, with the library's options (`NAME_asm`) and with
  `-mregparm=0` (`NAME_asm0`); a function whose name differs and that
  the assembler text of a source names fails the build. ctest
  `blitzlib_regparm_broken_sum`, `_plain`, `_off` and
  `blitzlib_regparm_good` (`cmake/regparm/`), the host test `rpcheck`.
* the unit table of a library linked by units (`blitzlib units`, in the
  step that links a library of `blitz_library(... UNITS)`, after `blitzlib
  check`; compilerlib and the test library `libs/tests/unitlib`): the
  units (the input sections of the link) and the references between them
  from `objdump` of the objects and the link map, written to
  `NAME.lunits` only if they pass the refusals of `tools/blitzlib/README.md`
  ("units"): the units cover the code, no unit crosses the start of the
  error check area, every token entry lies in a unit, no PC-relative
  reference between units, the units' relocations are exactly the library
  file's, no reference to the header or a token, no init, finit,
  `!libfin` block or inline entry, no reference from the normal code
  into the error check area. It cannot see a unit that falls through
  into the next without a relocation (every assembler block ends with its
  own return). ctest `units_pcrel_broken` (`libs/tests/unitlib/pcrel_broken.c`:
  a branch into another unit, refusal 4), the host tests `libunits`
  (one per refusal on constructed input) and `libunits_files` (the
  placement on the built test library). In the step of blitz2's core
  (`programs/blitz2/CMakeLists.txt`, before the archive), the embedded
  compilerlib and its table belong together (`blitzlib unitmatch`:
  number, code length, CRC-32, at most 64 units): ctest
  `blitz2_embed_units_broken`, `blitz2_embed_units_room`.
* the writer of the Blitz test library's result file and the CRC32 of its
  string values (`shared/basictest/basictest_write.c`, `basictest_crc.c`),
  compiled like a library's code
  (`basictest_writer_blitzlib`, POST_BUILD,
  `shared/basictest/check-writer.cmake`): the archive refers to no symbol
  it does not define (`nm -u`). A library has no libc and no libgcc, so a
  division, a 32-bit multiply or a `memcpy` the compiler emits in the
  writer or the CRC32 fails the build. ctest
  `basictest_writer_check_broken` (a writer that divides:
  `@__udivmodsi4`), `basictest_writer_check_good`.
* the macro text of the Blitz test drivers
  (`shared/basictest/macros.bas`), in the step that copies it next to the
  test library (`variants/bb2-2.10/userlibs/testlib/macros.bas`,
  `libs/userlibs/testlib/CMakeLists.txt`,
  `shared/basictest/check-macros.cmake`): no macro is named like a token
  (compared without case; such a macro is a "Syntax Error" in the
  driver) of any library set of the build - `blitz2` with the default
  `acidlibs`, `deflibs` and userlibs, and
  every variant with its `acidlibs`, `deflibs` and RWE userlibs. ctest
  `basictest_macros_tokens_broken` (macros named `NPrint` and
  `loadshape`).
* the command reference of the website (`blitzlib cmdref`, in the same
  step as link and strip of every library file of acidlibs and deflibs of
  the default variant and of every RWE userlib): the command table the
  tool writes from the library file (`build/<preset>/cmdref/GROUP/NAME.json`)
  equals the committed `site/data/libraries/GROUP/NAME.json`. After an
  intended change of a library's declarations, build the target
  `cmdref_update` (copies the generated files into the site) and commit
  them with the change. ctest `cmdref_complete`: no committed file
  without a library; `cmdref_check_broken`, `cmdref_complete_broken`:
  the checks with broken input.
* the tables of the type rules of an expression
  (`docs/blitz2/expression-type-tables.md`, target
  `expression_type_tables` of the host side, `tools/exprtables`): the
  build step generates the page from the rules of the type system (the
  expression matrix's model, `EM_RULES_TSR`) and compares it with the
  committed one (`exprtables page --check`); a page that differs fails
  the step and is not written. After an intended
  change of the rules, build the target `expression_type_tables_update`
  and commit the page with the change. ctest `exprtables_page_broken`: a
  copy with a changed cell and one without a note fail the check.
* the compiler's keywords of the website (`toklist json`, `tools/toklist`,
  after every link of `blitz2`, POST_BUILD): the JSON the tool writes from
  the `TK` entries of `programs/blitz2/src/toklist.h` equals the committed
  `site/data/compiler/blitz2.json`, from which the grammar of the site's
  code blocks takes the keywords (`blitz2` relinks after a change of
  `src/` and of the file). After an intended change of the keywords, build
  the target `blitz2_keywords_update` (writes the committed file) and
  commit it with the change. ctest `blitz2_keywords_broken`: a copy of the
  list with a changed keyword fails the check, naming the line.
* a fixed bug-orig test keeps no recorded original (`ID.orig` next to a
  `.bas` or a TED `.drv`, each with `; @fixed-orig #N`):
  configuring `tests/bug-orig` fails naming the file
  (`tests/bug-orig/check-fixed-orig.cmake`; ctest
  `bug_orig_fixed_orig_broken` with a fake tree).
* every library object, in its compile step: no call of an NDK function
  with a parameter in a3 or a4 that returns with the register changed.
  The libraries see the NDK's inline headers through shadow headers
  (`cmake/ndk-calls.cmake`, generated at configure from
  `libs/include/ndk/functions.list` and `libs/include/ndk/safe/`): a used
  function has a safe form that keeps the register, every other one is
  poisoned (`#pragma GCC poison`: the compiler refuses the call). At
  configure the list is compared with the functions the NDK declares with
  such a parameter; a difference, e.g. a function of a new NDK, fails
  configuring and names it (ctest `ndk_list_*`, `ndk_poisoned_*call*`,
  `ndk_varargs_inline*`; `docs/libs/cmdlibs-port.md`, "OS calls with a
  parameter in a3, a4 or a5").
* `acidlibs`, `deflibs` (also of every variant), in the same step as the
  join, and every userlib in its build step (against the acidlibs and
  deflibs of its variant): no library number twice (`blitzlib numbers`; deflibs together with
  the acidlibs loaded with it) – two libraries with one number would have
  the same tokens.
* `ted`, `blitz2-compiler` and the test program on the compiler
  (`tedstub-c`) after every link (POST_BUILD, in
  `blitz2_program`): `cmake/checklink-ks13.cmake` on the link map - no
  libnix20 member and no base of a library that Kickstart 1.3 lacks
  (`UtilityBase`): the programs start on Kickstart 1.x like the original
  (#936; for `ted` that includes TED's arithmetic helpers: `divu_w` is
  the instruction, the others come from libgcc; ctest
  `blitz2_checklink_broken_*` with the map of the earlier link). The same
  check after every link of the corpus helpers that run on Kickstart 1.x
  (`reqtrap`, `rcput`, `flushlibs`, `reqtrapdirect`, `patchflagstest`; ctest
  `corpus_helpers_checklink_broken` with the map of reqtrap linked without
  libgcc).
* the compiler library `blitz2_core` (and the one with the size check) after
  it is built (POST_BUILD, in `blitz2_core_library`):
  `cmake/check-core-ui.cmake` lists its undefined symbols with the
  toolchain's `gcc-nm` - a reference to `IntuitionBase`, `GfxBase` or a
  service of an editor (`ed_...`) stops the build and is named with its
  member: the library has no user interface (change `compiler-ui-to-ted`;
  what it calls in its host is named `host_...`, `b2host.h`). The members
  are compiled for link-time optimisation, so their symbols are only in the
  LTO data, which `gcc-nm` reads with the linker plugin; a listing without
  them is refused. ctest `blitz2_coreui_broken_*` and `blitz2_coreui_fails`
  with an object that has the three references, `blitz2_coreui_plain_nm`
  with the plain `nm`.
* the a4 areas (`cmake/check-a4-area.cmake`, on the maps' `___data_size`):
  after every link of `ted` (TED and the compiler share one area) and of
  `blitz2-compiler`, each its own, at most 65,534 bytes less a reserve of 4 KB
  (change `compiler-static-library`). Large zero-initialised buffers are `FAR_BSS`
  (`programs/blitz2/src/far.h`, TED's `src/core/tedtypes.h`): a hunk of
  their own outside the area. ctest `blitz2_a4area_broken` with blitz2's
  map before they moved, `blitz2_a4area_nodatasize` with a map without
  the size, `blitz2_a4area_fits`.
* reference build of blitz2: the original
  `archive/sources/blitz2-1.95/blitz2.s` with vasm to
  `build/amiga/programs/blitz2/ref/` (`blitz2`, listing, `blitz2.map`,
  `blitz2.labels`), in the same step `refcheck listing-verify`
  ([`tools/refcheck`](../tools/refcheck/README.md)); target `blitz2_ref`, not
  in the default build (only the comparisons with the originals use it;
  ctest `originals_refbuild`, the fixture of the preset `originals`'s
  tests that need it, builds it with `ted_ref` and `tedoracle`).
* reference build of TED: the original `archive/sources/ted-1.1/ted.s`
  with vasm (like Devpac) to `build/amiga/programs/ted/ref/` (`ted`,
  listing, `ted.map`, `ted.labels`); the same step checks that listing and
  binary match (`refcheck listing-verify`). The reference for the port is this
  build, not the TED binary of the CD (a different build). Target
  `ted_ref`, not in the default build: the check `checkdata` of
  `ted.sym` reads the committed reference data
  `tests/data/ted-checkdata.txt` (the bytes of the ranges of
  `checkdata.tsv`), which the target `ted-checkdata` writes from this
  build (`refcheck data-ref`) after a change of the table; ctest
  `ted_checkdata_reference` (preset `originals`) checks that a fresh
  reference build gives them byte for byte (with broken input:
  `ted_checkdata_reference_check_wrong`).
* the launcher `blitz2` after every link (POST_BUILD,
  `programs/blitz2/CMakeLists.txt`): the entry at the first byte of the
  only code hunk (`hunkcheck start`,
  [`tools/hunkcheck`](../tools/hunkcheck/README.md): the first
  instruction of `launcher/start.c`), one code hunk and one bss hunk
  (`hunkcheck layout code,bss`), every hunk stored whole (`hunkcheck
  stored`: Kickstart 1.x's `LoadSeg` would not clear an unstored tail,
  #963) and the size of the file (`cmake/check-size.cmake`, at most 1,024
  bytes). Each has a test with broken input that must fail
  (`blitz2_launcher_start_broken`, `blitz2_launcher_layout_broken`,
  `blitz2_launcher_size_broken`: `ted` as the file). `ted` has no hunk
  check of its own: it is an ordinary libnix program with no entry
  at a fixed offset.
* `ted` after every link (POST_BUILD, besides those of `blitz2_program`
  above): `refcheck labels`: every code label of `ted.s` exactly once as
  `ted.s:NNN label` in `programs/ted/src/` (completeness of the
  translation; a changed comment line rebuilds the object, so the check
  runs then as well).
* the residents of the RWE reference build (`blitzres create`,
  [`tools/blitzres`](../tools/blitzres/README.md), in the
  same step as the write): read back, the file holds exactly the
  constants written. Its staging: `bbsrc comment` fails on an `INCDIR`
  line with a further statement, the `LIBNUMS.BB` step on a number of
  `libnums.h` the CD's file has with another value (ctest
  `rwe_refbuild_libnums_broken`).
* `ted.sym` (the same link with symbols) after every link:
  `refcheck data` compares the data of the C build with the reference
  data of `ted.s`, `tests/data/ted-checkdata.txt`
  (`programs/ted/checkdata.tsv`: 534 entries – fonts,
  mouse pointers, option block, texts, screen, windows, gadgets, menus,
  requesters; relocated longwords of the reference skipped); the checks
  of `programs/ted/checkdata-intended.txt`, if there, differ on purpose
  (below). `ted` is linked only after that.

### Intended differences

The comparisons with the originals accept the change of a fixed original
bug only as a listed difference with its issue. In every list `#`
begins a comment line and empty lines are skipped; every entry must
occur: a stale entry (the difference is gone) fails like a difference
the list does not name. The build finds a list at configure time:
configure again after adding one. The fix commit adds its entry (or,
for `refcheck asm`, removes its routine).

* **Declarations** (`blitzlib compare`; ctests
  `declarations_acidlibs`, `declarations_deflibs`,
  `rwe_declarations_NAME`): `libs/GROUP/declarations-intended.txt` for
  acidlibs and deflibs, `libs/userlibs/rwe/NAME.declarations-intended.txt`
  for an RWE userlib. One message line of `blitzlib compare` per line,
  exactly as it prints it (it compares entry by entry, each from its own
  offset; the messages: `tools/blitzlib/README.md`, "compare"); the
  comment above names the issue. From
  `libs/deflibs/declarations-intended.txt`:

  ```
  # #959: CachePreDMA_/CachePostDMA_ take flags in d0 (exec_lib.fd), the
  # original declares d1 (register byte $01 -> $00)
  lib 253: entry 113 CachePreDMA_ +$C: $01 != $00
  lib 253: entry 114 CachePostDMA_ +$C: $01 != $00
  ```

* **TED's data** (`refcheck data` after the link of `ted.sym`):
  `programs/ted/checkdata-intended.txt`, one check of
  `programs/ted/checkdata.tsv` per line - its C symbol, the issue, a
  note (optional), separated by tabs; a symbol at most once. The whole
  check may differ; a missing symbol or label still fails. For example
  (with tabs):

  ```
  # the fixed original bugs among the data of ted.s
  _mpalit	#123	the palette value the fix corrects
  ```

* **Instructions** (`refcheck asm`; ctests `asmcmp_runerrlib`,
  `asmcmp_debuglib`, `asmcmp_dhandlerlib`, `asmcmp_memacclib`,
  `asmcmp_bb2mullib`): no list.
  The routines of `asm_check` in `libs/acidlibs/CMakeLists.txt` are those
  still equal to the original; a fix that changes one removes it from
  the list in the same commit ("Fixing an original bug").

The checks of the lists themselves, with deliberately broken input:
`blitzlib_compare` and `checkdata` (`tools/tests`, lists from memory:
correct, stale, an unlisted difference), `blitzlibcompare_single_stale`,
`ted_checkdata_intended`, `ted_checkdata_unlisted`,
`ted_checkdata_stale` (the tools on built files).

## Host programs

The host programs (`tools/`, the TED tools in `programs/ted/tools/`, the
runners in `tests/corpus/runner/` and `tests/ted-ab/runner/`) are built
by the host side (`host/`) and called by the build and the tests; nothing
installs them. Each one has a `README.md` in its directory; what it does
and how it is called is written there and in its `-h`, not in other
documents (they name the program in one line and link the README).

**Syntax.** A program with several modes has subcommands:
`PROGRAM SUB [OPTIONS] ARGS`, the subcommand first, its name lower case
with `-` between words; options are `-x` or `--name` flags of one
subcommand and follow it. A mode is a subcommand, never a flag or the
position of an argument. A program with one mode is called
`PROGRAM [OPTIONS] ARGS`. Programs that work on the same kind of input
for the same callers are one program; a program that links the TED core
(`tedhost`, `tedcore_host`) is not merged with one that does not.

**Dispatch.** The programs parse their command line with CLI11
(`cmake/CLI11.cmake`, a fixed release, BSD-3-Clause) through the shell
`tools/lib/cli/cli.hpp` (C++20, header only); no program compares `argv`
entries itself. The program and command layer is C++: `main.cpp` only
declares the subcommands on a `CLI::App` and returns `cli::run()`; each
subcommand is `void cmd_NAME(CLI::App &app, int &status)` in
`cmd_NAME.cpp` next to it, which adds the subcommand with a one-line
description, declares its options and arguments bound to its own state,
and sets the status in its callback. The logic stays C in `tools/lib/`
(or the component's library); C++ includes its headers inside
`extern "C" { ... }`. A program with one mode declares its options on the
`CLI::App` itself. Where one file held the bodies of several subcommands
(`cmd_hdf.cpp`, `cmd_xtra.cpp`), they stay together; a body of more than
a thousand lines stays C in its own file with an entry function
(`tests/ted-ab/runner/run.c`, `tests/corpus/runner/cd.c`), called by the
`cmd_NAME.cpp` that declares the subcommand. The smallest example is the
fake program of the checks' tests,
`tools/tests/fake_cli11.cpp`:

```cpp
static void cmd_alpha(CLI::App &app, int &status)
{
    struct options {
        bool x = false;
        std::string file;
    };
    auto o = std::make_shared<options>();
    CLI::App *sub = app.add_subcommand("alpha", "the first subcommand");
    sub->add_flag("-x", o->x, "a flag");
    sub->add_option("FILE", o->file, "the input")->required();
    sub->callback([sub, o, &status] {
        std::printf("%s: %s%s\n", cli::name(*sub).c_str(), o->file.c_str(), o->x ? " -x" : "");
        status = 0;
    });
}
```

```cpp
int main(int argc, char **argv)
{
    CLI::App app{"The fake program of the help and README checks.", "fake_cli11"};
    int status = 0;
    app.require_subcommand(1);
    cmd_alpha(app, status);
    cmd_beta(app, status);
    return cli::run(app, argc, argv, status);
}
```

```
$ fake_cli11 -h
Usage: fake_cli11 [OPTIONS] SUBCOMMAND

The fake program of the help and README checks.

OPTIONS:
  -h,     --help              Print this help message and exit

SUBCOMMANDS:
  alpha                       the first subcommand
  beta                        the second subcommand
$ fake_cli11 alpha -x f
fake_cli11 alpha: f -x
$ fake_cli11 alpha
FILE is required
Run with --help for more information.
```

CLI11 calls the callback only after the whole command line was parsed, so
a usage error runs nothing. `cli::run()` prints the help for `-h` or
`--help` (of the program, or after a subcommand of that subcommand) on
stdout with status 0; every command line CLI11 rejects - no or an unknown
subcommand, an unknown option, a missing value, a surplus or missing
argument, a value a check refuses - gives CLI11's message and "Run with
--help for more information." on stderr and status 2; otherwise the
status the callback set. The help has one shape (`cli::Formatter`, CLI11's
formatter at a fixed width, without colour): the `Usage:` line first, the
description, `POSITIONALS:`, `OPTIONS:`, `SUBCOMMANDS:` and the footer
(the longer text of a subcommand, its exit codes). `cli::name(*sub)` is
`PROGRAM SUB`, the prefix of the subcommand's messages. Options: a flag
`add_flag("-x", var, ...)`, a value `add_option("--name", var, ...)`
(`--name VALUE` or `--name=VALUE`; a value that starts with `-` is given
as `--name=VALUE`), a repeatable one bound to a `std::vector`, arguments
as `add_option("NAME", var)` without dashes (a name holds no `:` or `=`),
flags that exclude each other with `->excludes()`. An option bound to a
`std::vector` takes every following argument that is no option; a
repeatable option with N values each time is
`cli::add_repeated(*sub, "--name", var, N, ...)`, and
`cli::occurrences(*sub)` gives the options in the order they were given,
each time with its values (operations applied in that order).

**Exit codes and messages.** 0 success; 1 the checked thing failed or an
input could not be processed; 2 usage error (also an unknown subcommand
or option); 77 skipped (an optional input such as the CD or the previous
build, or the emulator, is missing); the runners' bug-orig passes
(`corpusrun pass`, `tedab run`) also return the verdicts 3 BROKEN and 4
DIFFERS (in the footer of their help). Where a program returns 2 for an
unreadable input, it stays so; its README says which. Each README lists
its program's exit codes. Messages go to stderr as
`PROGRAM SUB: [FILE: ]message` (`cli::name(*sub)`), results to stdout or
the named output file.

**Tests.** `host_help_test(PROGRAM [SUB...])` (`host/CMakeLists.txt`)
adds `help_PROGRAM` (`cmake/check-help.cmake`): `-h` and `--help` of
the program and of every subcommand exit 0, stdout starts with
`Usage: PROGRAM` (`Usage: PROGRAM SUB`), stderr is empty; an unknown
option gives status 2 and a message on stderr; and every subcommand of the
`SUBCOMMANDS:` section of the program's help is in the list.
`host_readme_test(PROGRAM README.md [SUB...])` adds `readme_PROGRAM`
(`cmake/check-readme.cmake`): the output of `PROGRAM -h` and of every
`PROGRAM SUB -h` is in the README verbatim (trailing blanks aside), and
every fenced block of the README that starts with `Usage: PROGRAM` is one
of them. When a help changes, the test fails and prints the new help in
a fenced block: that is the text for the README. The checks with broken
input: `help_check_*` and `readme_check_*` (`tools/tests`, the fake
program `fake_cli11` and the READMEs in `tools/tests/fake-readme`).
Adding a subcommand: the
`cmd_NAME.cpp`, its call in `main.cpp`, its name in the program's
`host_help_test` and `host_readme_test` calls, its help block and a
paragraph in the README.

**README.** The sections, in this order (`tools/hdftool/README.md` is an
example):

````
# PROGRAM

What it is for, in a paragraph; where its logic is (tools/lib/NAME).

## Usage

```
(the output of PROGRAM -h, verbatim)
```

```
(the output of PROGRAM SUB -h, verbatim, for every subcommand)
```

One paragraph per subcommand: what it does, its options in words.

## Inputs and outputs

File formats (a link to docs/formats.md where it has one), what goes to
stdout, which files are written.

## Exit codes

## Callers

The CMake files, targets and tests that run each subcommand.

## Example

A call that was run, with its output.
````

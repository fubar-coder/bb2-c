# TODO

As of 2026-10-28. This repository is the reference for the code
(decision of 2026-10-27; takeover from bb2 `7b5df74`). Build, reference
builds, oracle and all tests are here now (§1, the open points are noted
there); only bb2's analysis tools in Python were not taken over. Goal: all
checks that bb2 had before Python was removed active again – here in the
build or as ctest. Only after that the switch to C23 (§3).

## 1 Checks still missing compared to bb2

Already active again (here): library files (`blitzlib check`,
formerly `mkblitzlib.py`), TED's hunk layout (`tools/hunkcheck`, formerly
`checkhunk.py`), `checklink`; tests of the host tools.

**TED (bb2: `ted-c/`)**

1. [x] **Reference build of `ted.s`** done (2026-10-27): target
   `ted_ref`, original sources in `archive/sources/ted-1.1/`,
   `refcheck listing-*` instead of `tedlisting.py` (`map`, `labels`,
   `verify`); `ref/ted`, listing, map and labels byte-identical to bb2;
   `verify` is a check in the build step.
2. [x] **`checkdata`** done (2026-10-28): `refcheck data` (instead of
   bb2 `tools/checkdata.py`, output identical line by line), table
   `programs/ted/checkdata.tsv` (534 entries), POST_BUILD of `ted.sym`
   (second link with symbols as in bb2); `ted` is linked only after that.
   A missing C symbol is now an error (in bb2 "todo").
3. [x] **`checklabels`** done (2026-10-28): `refcheck labels`
   (instead of bb2 `tools/checklabels.py`, output byte-identical) as
   POST_BUILD of `ted`: 278 code labels, all exactly once.
4. [x] **Host tests of the TED core** – done (2026-10-28): all 10 tests of
   bb2 `ted-c/tests/host` ported to snitch (`programs/ted/tests/host`,
   core as `tedcore_host`, helpers `lines_helpers.hpp`, `tempdir.hpp`,
   `oracle.hpp`, `corpus.hpp`). The corpus tests detok, tokit, loadsave
   compare exactly by SHA-256 with the original TED
   (`programs/ted/tests/oracle`, frame `shared/edstub`, target
   `ted-oracle` → `tests/data/ted-oracle.sha256`, 724 sources, 715
   tokenized; token list `tests/data/ted-tokens.txt`), without the
   bb2tok exceptions; skipped without the CD. `TED_TEST_DUMP=DIR` writes
   deviating results for comparison with an oracle run. Checked against
   bb2tok: load/save of all 724 equal; detok/tokall deviate in 84 files
   only for unknown tokens (`<$XXXX>` versus `?????`). The token list of
   the compiler has the same 1821 entries as bb2tok, but in a
   **different order** (bb2tok: built-in, deflibs, acidlibs).
5. [x] **TED A/B tests in the emulator** (bb2: `tools/tedab.py`, `teddump.py`,
   `tests/emu/*.drv`, Amiga tools `teddrive`, `teddrivetest`, `tedprobe`
   in `tests/amiga`): original TED against TED-C, with blitz2 1.95 and
   blitz2-c. In addition the host tests of the tools (`test_tedab.py`,
   `tdscript_host`).
   Decided (2026-10-28): `teddrive` remains the driver in the guest.
   Amiberry's remote control (`SEND_KEY`, `SEND_MOUSE_ABS`, `READ_MEM`,
   `MONITOR tasks`, `SCREENSHOT`) could replace it, but only as a rewrite:
   the host would have to read windows, requesters, gadgets and menus from
   the Intuition structures, hit menus and gadgets with the mouse, obtain
   dumps from PNG or memory. The advantages (no test program in the guest,
   real input path) are too small, the outcome is uncertain.

   **Plan (2026-10-28, agreed):** location `tests/ted-ab/` (cross-cutting:
   TED plus blitz2, shares `reqtrap`, sources and runner parts with the
   corpus); one ctest `ted_ab` (label emulator, internally parallel up to
   `CORPUS_PARALLEL`, selection via a filter).
   1. [x] Amiga tools done (2026-10-28): `tests/ted-ab/amiga/`
      `teddrive`, `teddrivetest`, `tedprobe` (byte-identical to bb2;
      `teddrive` includes `tests/corpus/amiga/reqclose.h`); host test of
      the script parser `tdscript.h` as snitch (`ted_ab_tdscript`).
   2. [x] Dumps on the host done (2026-10-28): `tests/ted-ab/runner/`
      `teddump` (library `lib_teddump` and tool `tedab info|text|cmp`):
      decoding with the fonts from `archive/sources/ted-1.1/`, masking
      "Free", comparing; SHA-256 instead of SHA-1, the deviating lines
      instead of a unified diff; no PNG for now. Test `ted_ab_teddump`
      after bb2's `test_teddump.py`. On bb2's 150 real dumps: text
      byte-identical to `teddump.py`, all 124 pair comparisons judged the
      same.
   3. [x] Runner `tedab` in C done (2026-10-28): `tests/ted-ab/runner/`
      (`lib_tedab` + `tedab`, pass file from CMake), scripts to
      `tests/ted-ab/scripts/`, sources `E`/`S` to `tests/ted-ab/src/`.
      Expectations without bb2 paths: `corpus` (program of the corpus ref
      run), `tedsave` (oracle hash `save/`), `cd` (file of the CD); `tok`
      via the `*.expect` files tokenized at build time with `tedsrc tok`. `E`
      is provided as text (TED tokenizes itself), `K` is searched on the
      CD case-insensitively. Sessions in parallel up to
      `CORPUS_PARALLEL`, runs not reached after a hang once more.
      Requester sequence and lock evaluation checked against bb2's data
      (79 logs, lock report equal). New compared to bb2: all four
      combinations in one session (budget 60 s, limit 120 s instead of
      25/60 s). blitz2's compile window (`STOP!`) is seen by `teddrive`
      0–2 times depending on timing; the postfix `; @ignore
      compilewindow` on a script line removes it from the requester
      sequence in this step (a comment: teddrive skips it, its log
      contains it; `ted_ab_lint` checks it). Set on the `freq ok` steps
      of `06-compile`, `07-error`, `29-cmp-*`.
   4. [x] ctest `ted_ab` (label emulator, fixture on `corpus`; filters
      `TED_AB_FILTER`, `TED_AB_COMBOS`) and `ted_ab_lint` (without
      emulator). As of 2026-10-28: 43 tests, 168 of 172 runs OK, all 168
      comparisons between OK runs equal – stage 1/2a as in bb2, plus
      `09-opts` (now also Cc/Rc), 24–29 (not run in bb2). Open:
      `23-font6` (KNOWN-BOTH, confirmed in the emulator: exception
      catching and instruction trace via Amiberry's control socket):
      `calcscreen` makes the font 6 screen 513 lines high on a 512-line
      Workbench, OS 3.2 opens it with 512, `OpenWindow` fails, the error
      path of `screenopen` crashes (BUG(orig) survey-05 I.1, reproduced in
      TED-C; newly noted as BUG(orig) in `calcscreen`). The test can never
      succeed this way; it therefore carries `@known` (not run, listed in
      the report as KNOWN with a reason; can still be run by its exact
      name in the filter).

**Libraries (bb2: `libs-c/`)**

6. [x] **Instruction comparison of the assembler routines** done
   (2026-10-28): `refcheck asm` (instead of bb2 `tools/asmcmp.py`, output
   equal, also for deviations), ctest `asmcmp_runerrlib`,
   `asmcmp_debuglib`, `asmcmp_memacclib` with the routine lists from bb2;
   originals from the CD (`BLITZ2/ACIDLIBS`, equal to bb2 `ref/*.obj`),
   symbols from `NAME.linked` (`HUNK_SYMBOL`, no `nm`).
7. [x] **Declaration comparison with the originals** done
   (2026-10-28): `blitzlib compare` (rules of bb2 `biglib.py
   compare`, previously by hand), ctest `declarations_acidlibs`,
   `declarations_deflibs` against `BLITZ2/ACIDLIBS`, `DEFLIBS` of the CD:
   83 + 39 libraries, declarations identical, same order (cross-checked
   with `biglib.py compare`: 122 identical).
8. [x] **snitch tests in the emulator** done (2026-10-28): `libs/tests/`
   (`libs_tests`, m68k snitch program from bb2 `libs-c/tests`, unchanged
   except for comments), ctest `libs_emulator` (`emulator.cmake` instead
   of `tools/amiga_test.py`): every acidlib of this build against its
   original, which `blitzlib extract` fetches at test time from
   `BLITZ2/ACIDLIBS` of the CD (equal to bb2 `ref/*.obj`). 7 test cases,
   19372 assertions as in bb2, about 18 s; output equal to bb2's
   reference log except for one stack address. A changed byte in
   `ldivlib` makes the test fail.

**Compiler and the whole (bb2: `compilerlauf/`)**

* Reference build of `blitz2.s` 1.95 done (2026-10-28): target
  `blitz2_ref`, sources in `archive/sources/blitz2-1.95/`; `ref/blitz2`
  byte-identical to bb2 `compilerlauf/blitz2-195`, `verify` 13592 lines.

9. [x] **Corpus** done (2026-10-28, phases 1-5 below): bb2's
   `tools/corpus_check.py`, `bb2corpus.py`, `bb2compile.py`,
   `serialrun.py`, `corpus/`, `tedstub`, `reqtrap`, `reqclose` are here in
   C/CMake (`tests/corpus/`); `ctest --preset emulator` about 3 minutes.

   **Plan (2026-10-28, agreed):** location `tests/corpus/`
   (cross-cutting).
   1. [x] Amiga tools done (2026-10-28): `tests/corpus/amiga/`
      `tedstub` on `shared/edstub` (batch mode only; a single job is a
      list with one entry), `reqtrap`, `reqclose`, `reqclosetest`
      (byte-identical to bb2). Trial run with blitz2 1.95: results, error
      line and hashes as in bb2 `reference/195.tsv`.
   2. [x] Test sources done (2026-10-28): `tests/corpus/tests*/*.bas`
      (135); tokenized with `tedsrc tok` (C core of TED, `fileopen2` +
      `realsave`, real token list), which rejects text lines over 129
      characters (TED truncates them). 15 such lines in 9 sources from
      bb2 split (`NPrint a,…,z` → `Print a,…` / `NPrint …,z`, same
      output); after that all 135 byte-identical to bb2tok. Instead of
      bb2's `default.xtra` (origin unclear) the stub with `runerr=off`
      writes the startup options of the compiler without error
      checking/debugger.
   3. [x] Check matrix done (2026-10-28): `tests/corpus/runner`
      (`corpusrun`, C on `amiga_emulation`), ctest `corpus`,
      `corpus_runerr`, `corpus_req` (label emulator): **201 checks, 0
      deviations**, about 100 s (3 emulators in parallel; serially about
      three times as long). clib = C acidlibs and C deflibs. The programs
      load sounds and modules from the CD via `BB2:` (as in bb2). Program
      outputs byte-identical to bb2's runs except for `t13_env` (reads
      the environment on purpose: Workbench 640×512×8 instead of
      640×256×2).
   4. [x] CD reference run done (2026-10-28): `corpusrun cd` (`tests/corpus/runner`),
      target `blitz2-cd-reference` (blitz2 1.95, about 35 s) →
      `tests/data/blitz2-cd.tsv`: 498 compiled, 217 errors, 9 text
      sources; all 724 lines equal to bb2 `reference/195.tsv`,
      reproducible. ctest `corpus_cd` (blitz2-c): 724 equal, about 30 s.
   5. [x] Serial test done (2026-10-28): `tests/corpus/runner/serial.c`
      (peer with POSIX sockets and pthread, protocol as in bb2's
      `serialrun.py`), pass key `serial=on`: per configuration a separate
      emulator with its own port (`serial_port=TCP://127.0.0.1:PORT`) and
      its own peer; the bytes sent over the serial port are compared as
      well, a `TIMEOUT` in the output counts as a deviation. ctest
      `corpus_serial`, `corpus_serial_runerr` (the latter also checks:
      the reference sends the same as without error checking):
      `t64_serialrx` 0 deviations, about
      17 s each. bb2 kept only the report of its serial runs, a byte
      comparison with it was not possible.
   Parallel emulator runs only with a **configurable upper limit** (1
   must always work): Windows Amiberry uses numbered named pipes, macOS a
   fixed socket under `/tmp`; today's isolation via `XDG_RUNTIME_DIR`
   exists only under Linux.

**Basis for 5, 8, 9: emulator library `tools/lib/amiga_emulation`**
– **implemented** (2026-10-27, with `tools/amiga_run` and tests: four
runs in parallel, RTG, control socket, time limit with screenshot). First
user: the TED oracle (`ted-oracle`, `amiga_run` with additional drives).
Corpus (`corpusrun pass`, `corpusrun cd`), TED A/B (`tedab run`) and the snitch tests of
the libraries (`libs_emulator`) now run here via `amiga_emulation`
(2026-10-28), no longer via bb2's `tools/amiberry.cmake`.

* Default configuration `tools/lib/amiga_emulation/default.uae` (from the
  AGA configuration, cleaned up; RTG variant = changes) and
  `amiga-emulation/` with `AMIGA-EMULATION-SETUP.md` (expected files, checksum of the ROM,
  conditions) are in place (2026-10-27); the user has stored the ROM and
  the adapted hardfiles, both images checked. Open: CMake reports
  missing files.
* The drive of the tests is called **`TEST:`** (no longer `AB3C:`, that is
  a different project); both hardfiles are adapted (2026-10-27). Proposal
  for the `user-startup` (query made safe – a drive that is not mounted
  would otherwise give the requester „Datenträger einlegen“ (insert
  volume)):

  ```
  Assign >NIL: TEST: EXISTS
  If NOT WARN
    If EXISTS TEST:run.script
      Execute TEST:run.script
    EndIf
  EndIf
  ```
  Remove today's lines for `SPEC:`, `AB3C:` and `Assign add Blitz3: AB3:`
  or make them safe in the same way.
* Mount the **hardfile read-only** (`hardfile2=ro,…`,
  `uaehf0=hdf,ro,…`): checked on 2026-10-27 – boots, `T:`/`ENV:` are in
  RAM, two instances share the same image, the image stays unchanged. A
  write attempt to `SYS:`, however, opens „Datenträger Workbench ist
  schreibgeschützt“ (volume Workbench is write-protected) and hangs: tests
  write only to `TEST:` or `RAM:` (catch requesters: reqtrap from bb2 or
  time limit).
* **Parallel:** per run its own `TEST:` directory and its own `XDG_*`
  directories including `XDG_RUNTIME_DIR`; two instances ran at the same
  time. Then ctest can run emulator tests with `-j`.
* **Control socket** (Amiberry 8.4, `$XDG_RUNTIME_DIR/amiberry.sock`):
  one text line per command, **arguments separated by tabs** (with spaces
  the whole line is read as the command name and converted to upper
  case), answer `OK`/`ERROR` + tab fields. Checked: `GET_STATUS`,
  `READ_MEM 4 4` (ExecBase), `SCREENSHOT <path>` (PNG, also without a
  window), `SET_WARP 1`/`GET_WARP`, `DEBUG_STATUS`, `QUIT` (quits
  immediately – replacement for `uaequit`). According to the help also
  `SEND_KEY`, `SEND_MOUSE`, `WRITE_MEM`, breakpoints,
  `SAVESTATE`/`LOADSTATE`.

**Principles for this**

* Tests live here with their component (e.g. `programs/ted/tests/`,
  later `libs/acidlibs/tests/`), cross-cutting ones up in `tests/`;
  generated test data in `tests/data/` (implemented this way,
  2026-10-28).
* Reference data: original sources in `archive/sources/`, CD and Aminet
  archive via `fetch-originals` (original libraries:
  `archive/cd/…/BLITZ2/DEFLIBS`, `ACIDLIBS`).
* The complex Python tools stay Python for now (decision of
  2026-10-27); here only C/C++ and CMake. A test that needs Python
  therefore stays in bb2 for now.

## 2 Further open items

- [ ] **prevcmp's trap mask on a `$4E41` literal** (user decision
  2026-12-01, perf-fastpaths Q6: "Erstmal (a), bis das Problem wieder
  relevant wird"): the prev comparison zeroes the 8 bytes behind every
  `$4E41` word (`trap #1` and its line number,
  `tools/lib/prevcmp/prevcmp.c:223-227`); a literal `$4E41` in a source
  (`If Peek.w(a)=$4E41`) masks the next statement's real `trap #1` when the
  code behind it gets shorter. The six test sources that had it are
  rewritten (perf-fastpaths group 3); a mask that knows the real `trap #1`
  sequences when another source needs it.

- [ ] **A library named in the prep but never called** (perf-fastpaths 2.3,
  design.md "Findings of group 1"): a first version of the Mod by 2^k still
  named modlib while the expression was built but called no modlib routine;
  a later variable Long Mod of the same program then crashed ("Line 1111
  Emulator", expr-modpow2 case long). The committed code names no library
  it does not call, so nothing fails now; the cause is not analysed and may
  hit other paths that name a library without calling it.

- [ ] **Non-blocking display of the compiler's warnings in TED** (user
  decision 2026-11-29, rounds/tree "seven open points", point 6): the type
  warnings of the change `type-system-rework` (`divfrac`, `divquick`,
  `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac`,
  `quickwrap`, and `constfrac` of the change `constant-fold-pass-values`)
  are not
  shown in the editor for now (requesters block the compile and sit under
  its progress requester); the console prints every place. A change of its
  own decides a display that does not block, e.g. a status or title line
  or a list window that the user jumps from to the line. Input: the
  earlier rule of at most 8 places per name plus `NAME: N more`, and the
  text `Warning: line N: TEXT [NAME]`; the `resclash` warning
  ("Clash in Residents") still uses the requester.

- [x] **`defaultdbug` built by the port** done (2026-12-14): a C port of
  the debugger module, `programs/defaultdbug/` (change `debugger-c-port`,
  `docs/defaultdbug/README.md`), with the original module's behaviour as
  the model; the release target `release-packages` (`cmake/release.cmake`)
  puts it on the work disk. `archive/sources/dhandler-2.10/dhandler.bb2`
  stays in git and is compiled by the test `dhandler_bb2_compile`.
- [ ] **The debugger: file name and line number** (the user, 2026-12-13:
  "Interessant wäre eigentlich mehr als nur die Zeile, sondern auch
  Quelldateiname, Zeilennummer, Zeile (mit Kontext, vor und danach),
  etc... aber das wäre eine Aufgabe für später."): the context lines are
  done (`debugger-c-port`); the source file name, the line number and the
  line of an included file need what design "Later work" of
  `debugger-c-port` lists (the line number counted in the module; the file
  name and the included file's line from the editor or the compiler).
- [x] **`__saveds` instead of hand-written a4 loads** (user decision
  2026-10-29): since m68k-amigaos-gcc 16.2-rc21 (AmigaPorts/gcc#141)
  `__saveds` loads a4 again (`jsr ___restore_a4`); older versions accept
  it and generate nothing - wrong code without a warning. Steps:
  1. [x] toolchain check done (e6e3dbb): configure compiles
     `cmake/saveds/good.c` and needs `jsr ___restore_a4`; test
     `toolchain_saveds_broken`; README and CLAUDE.md: gcc ≥ 16.2-rc21
  2. [x] `runtheprog` done (3a572c3): `__saveds` instead of the
     `runtheprog_a4` stub; blitz2 changed (intended), checked with
     `ctest --preset all` and the bug-orig tests with Compile & Run
  3. the other `GLUE_LOAD_A4` places (blitz2 `glue.c`, `glue_direct.c`;
     TED `glue.c`, `glue_start.c`): recommendation, not done - they are asm
     thunks that save all registers with movem and pass the frame to C;
     `__saveds` on the C function would only replace the one `lea`, save
     a4 a second time and call `___restore_a4`; the thunk stays anyway.
     `directdo` is entered from an exception (rte): the explicit `lea`
     is the clearer form there. Decided (2026-10-30): left as they are –
     the code is assembler anyway and moving it to C is not worth it.
- [x] **`-h` / `--help` for all callable programs** done (2026-10-29,
  request of 2026-10-28): usage text with a line on what the program
  does, to stdout, return 0. Host: the 14 programs `blitzlib`, `bbsrc`,
  `tedsrc`, `refcheck`, `hunkcheck`, `results`, `testinfo`, `corpusrun`,
  `tedab`, `amiga_run`, `mktestdata`, `blitzres`, `xtra`, `hdftool` -
  tests `help_*` (`cmake/check-help.cmake`; with the subcommands of
  `tools/lib/subcmd` also `SUB -h`) and `readme_*` (`cmake/check-readme.cmake`,
  each program's `README.md`). Amiga (2d19438): reqtrap, reqclose,
  reqclosetest, inject, wbrun, teddrive, teddrivetest, tedprobe - test
  `help_amiga` in Amiberry. Not included: `tedstub` and `tedoracle`
  (only blitz2 loads them as `blitz2:ted`), and `blitz2` and `ted`
  themselves (decision of 2026-10-28: they reproduce the originals,
  argument = file; a help would be a `DIFF`).
- [x] **Host programs consolidated** done (2026-11-08, OpenSpec change
  `host-tools-consolidation`): 31 host programs became 14, grouped by
  what they work on, with one syntax `PROGRAM SUB [OPTIONS] ARGS`
  (`tools/lib/subcmd`), `-h` per subcommand and a `README.md` each
  (usage, exit codes, callers; `docs/development.md`, "Host programs");
  no result changed. Commits f1afc213 (subcmd, the help and README
  checks), 0c5a1dcc `testinfo`, c172206b `refcheck`, fbcb9037 `results`,
  19c6ebdc `hunkcheck`, 8cbb2543 `blitzres`, dac344a9 `blitzlib`,
  eb4bb48e `tedab`, c9a9ed85 `corpusrun`, 385290bf `tedsrc`, fcdb6225
  `bbsrc`, 74f45fc8 (READMEs of `amiga_run`, `mktestdata`, `xtra`) and
  the final sweep of the documents. `xtra` and `hdftool`, which
  dispatched their subcommands themselves, followed with the move to
  CLI11 (below).
- [x] **Host programs on CLI11** done (2026-11-09, OpenSpec change
  `host-tools-cli11`): the 14 host programs parse their command line with
  CLI11 (`cmake/CLI11.cmake`, BSD-3-Clause, fetched at a fixed release;
  the prev build reuses the copy) through `tools/lib/cli/cli.hpp`; the
  program and command layer is C++ (`main.cpp`, `cmd_NAME.cpp`), the
  logic stays C. One help shape, the README holds every help verbatim
  (`cmake/check-help.cmake`, `cmake/check-readme.cmake`), usage errors
  give 2; `tools/lib/subcmd` is gone. Renamed options: `blitzlib cmdref
  --group/--name`, `bbsrc tokens --last`. No result changed. Commits
  6e40ca40 (CLI11, the helper and the checks), 7e4cffed `hunkcheck`,
  b266b4c2 `testinfo`, e32e7a5c `refcheck`, 5edb65df `results`, 6fc61bcb
  `blitzres`, b7ca9e90 `blitzlib`, c919b46b `bbsrc`, 97b93bf6 `tedsrc`,
  4ef2faa9 (`cli::add_repeated` needs all N values), 5a37efe7 `tedab`,
  bcce1ed5 `corpusrun`, 29fdf61a `amiga_run` and `mktestdata`, 96d37acb
  `hdftool`, b9ad5caf `xtra` and the final sweep.

- [x] **Git history** decided (2026-10-28): this repository is the
  reference and stays with the fresh start; the history of the files is
  not taken over from bb2 (it remains there). Remote: `origin`
  (GitHub `fubar-coder/bb2-c`).
- [x] **Port `dhandlerlib` (lib 1)** done (2026-10-29):
  `libs/acidlibs/dhandlerlib.c`, byte-identical to the CD's library
  (header in C, the rest assembler: process segment template, relocation
  order; `asmcmp_dhandlerlib`); `prebuilt/` removed.
- [ ] **Readable names** (user decision 2026-10-30, before the error check
  area fixes below). Stage 1 is done: a pure rename, every output
  byte-identical. It covered blitz2, TED and the libraries (2026-10-31:
  `libs/acidlibs`, `libs/userlibs/rwe`; `libs/deflibs` needed none).
  Stage 2 splits the variables that hold several unrelated values (one
  variable per value) and renames the file-scope statics kept in stage
  1. It is not byte-identical, so it is checked with the tests and
  named in the commit. The list is in `docs/libs/variable-split.md`;
  done for both parts (2026-10-31): acidlibs and userlibs/rwe, with the
  variables left as they are where the original depends on the reused
  register (listed there).
  The register-level translations (2dlib, medlib, polylib: static
  `d0`-`d7`/`a0`-`a6`) are a rewrite of their own after stage 2; done
  2026-10-31 (plain C, checked with the corpus incl. t158/t159 and
  libs/tests/systest_med.c).
- [ ] **Data blocks as structs** (user decision 2026-10-31, after stage 2
  of the readable names): data blocks of the originals that the port
  addresses as arrays or with offsets (tag lists, NewScreen/NewWindow
  blocks, requester data, the libraries' own variable blocks) become
  structs with named members (the system's structs where they exist,
  `static_assert` on the size). Byte-identical: the original's wrong
  offsets stay, now visible as the wrong member (example: risoundlib2's
  `ahireqtags`, #931/#934); a bug that shows up this way gets an issue
  and a `BUG(orig)` note, and is fixed later like the others.
- [ ] **A type for Blitz booleans** (user decision 2026-10-31, with the
  readable names): `typedef enum : ULONG { BB_FALSE = 0, BB_TRUE =
  (ULONG)-1 } BB_BOOL;` (C23, fixed underlying type) in a shared header
  (`libs/include/blitzlib.h`). It is exactly a ULONG: d0, `BL_REG` and
  the outputs stay the same (byte-identical). Functions that give or take
  a Blitz truth value use `BB_BOOL`, `BB_TRUE`/`BB_FALSE`. Error values,
  counts and pointers stay as they are: of the ~190 places with
  `(ULONG)-1`/`-1` in the libraries, each is checked on its own. exec's
  `TRUE` is 1, not Blitz's -1: it stays for the internal BOOLs only.
  Checked 2026-10-31: the 7 uses of `TRUE` are comments (arexxlib,
  crunchlib) or internal (memlib `freelast_c` tested as Z, rifxlib
  `zoomstart`, rianimlib `unpackanim`'s parameter); none reaches a
  Blitz program. Checks: gcc's `-Wc++-compat` warns about int → BB_BOOL
  (`return x`, `return 1`), clang's `-Wassign-enum` /
  `-Wimplicit-int-enum-cast` too (clangd); `b == 1` and `return BB_TRUE`
  in a function returning ULONG are not caught in C (enum → integer is
  always allowed). In C++ an `enum class BB_BOOL : ULONG` would refuse
  both directions and still be a plain integer in d0 (no struct
  needed) - an option only if the libraries move to C++.
- [ ] **Function documentation** (user decision 2026-10-31, after stage 2
  of the readable names, before the error check area fixes): Doxygen
  comments (`/** @brief … @param … @return … */`), which clangd shows on
  hover. They cover:
  - the public library functions, i.e. the Blitz commands: what the
    command does, the parameters with their registers (d0, d1, …), the
    result, error cases and `BUG(orig)` notes with their issues. The
    Blitz syntax stays in `BLITZ_NAME`;
  - the quasi-libraries with the same form: `libs/userlibs/rwe/optidec.h`,
    the code in `shared/` (xtra, filereq, …) and `tools/lib/`.
  Comments only, every output byte-identical. Possible later: a check
  with clang's `-Wdocumentation` in the host build (an `@param` that does
  not match the parameters). Doxygen runs outside the build: the Pages
  workflow builds the API reference from `Doxyfile` with warnings as
  errors (OpenSpec change `library-reference`, 2026-11-06); the
  conventions, among them the command name at the start of a library
  routine's `@brief`, are in `docs/development.md` ("Function comments
  and the references").
- [x] **Warnings of `blitzlib check`** done (2026-10-31): all 73 sites per
  acidlibs set fixed (displaylib #412; screenslib #251, animlib #398,
  iffmakelib #185, fontlib #955, memlib #956, trackerlib #957,
  wbstartuplib #305; ilbmifflib #192, audiolib #70, shapeslib #270 and
  #953, spriteslib #954), each with a bug-orig test that comes out FIXED
  (wbstartuplib: not testable, the error is in the library's init);
  rigtmenulib's three were a port defect (check functions in front of
  the thunks). A clean rebuild has no `blitzlib check` warning left, and
  such a reference is now an error of the check; the fixes are kind F in `docs/libs/deviations.md`. Was: 73 warnings per
  acidlibs set (and three of rigtmenulib): normal library code refers into the error check
  area – a command that fails at run time (e.g. `Screen`: `OpenScreen`
  fails, `BEQ err1`) jumps to an error routine there, or raises an error
  with a text there (screenslib `err12`). Without "Runtime Errors" blitz2
  leaves the area out, so the jump goes behind the library. Original bugs
  with their issues (e.g. #70, #185, #192, #251). The fix (once original
  bugs are fixed, CLAUDE.md): the error routine and its text move into
  the normal code of the command; the checks the compiler calls before a
  command (`!subs`, e.g. `prescreen`) stay in the area. Without the
  debugger the moved routine raises `TRAP #0` as before (decision
  2026-10-30: a clean crash, no silent error value). The fixes go into the
  default variant (decision 2026-10-30: byte equality with the CD's
  originals mattered only for the port). Each fixed site removes its
  warning.
- [x] **License header lines** decided (2026-10-28): no SPDX lines in the
  source files; the license applies via `LICENSE` and the README.
- [x] **CD data** solved (2026-10-28): not in the repository,
  `cmake/fetch-originals.cmake` loads the CD (archive.org) and the Aminet
  archive with a fixed SHA-256 to `archive/cd/`, `archive/aminet/`.
- [x] **Documentation `docs/`** done (2026-10-28): paths, commands and
  line references (C code: determined anew by content) adapted to this
  repository; history of bb2 (plans, logs, reviews) unchanged in content,
  remaining bb2 mentions explained in `docs/README.md`.
- [ ] **Source compatibility with AmiBlitz3** (suspended 2026-12-06:
  `blitz2-ab3` and its tests are configured only with `-DBLITZ2_AB3=ON`;
  user decisions 2026-10-31, plan `docs/ab3/variant.md`): `blitz2-ab3`
  compiles sources recognised as AmiBlitz3's with AmiBlitz3 v3.14.0's
  binary libraries;
  `blitz2`'s results stay byte-identical (rule of 2026-11-01); since
  2026-11-01 both programs share one core (`blitz2_core`, extension
  points in `ext.h`, change `blitz2-ab3-extension-points`).
  1. [x] G1 done (2026-11-01, OpenSpec change `ab3-mode-g1`): build,
     command line with `ab3cli`, detection, AB3 token table, libraries,
     `^`, residents, text includes; tests `ab3_*`, `corpus_cd_ab3`.
  2. [x] G2 done (2026-11-01, OpenSpec change `ab3-mode-g2`): AB3
     tokeniser `shared/tokenizer`, AmiBlitz3's include rules,
     `OPTIMIZE`, `SYNTAX`, `RunErrs*`, `BSS`/`Chip`, new syntax, `@@`,
     global `SHARED`, `_` names, `.name`, `+`, `:@`, `#__include`/
     `#__debug`/`CNIF @`; 47 of AmiBlitz3's 68 test programs compile
     (AmiBlitz3: 57; `docs/ab3/variant.md`, "Measured share"); still 47
     after `ab3-pointer-assign` (`exec_data` now refused as in AmiBlitz3)
     and `ab3-function-statement` (`jsr` compiles): the same result as
     AmiBlitz3 for 58.
  3. [ ] G3–G5 (escapes, optional parameters, `Null`, casts, `Dim KEEP`,
     `Data` constants), then G7 (68020), then G6 (FPU). G3 done
     (2026-11-04, change `ab3-mode-g3`): escapes in strings and `Dc.b`,
     `@"…"`; 48 of the 68 test programs compile, as after G2. G4 done
     (2026-11-05, change `ab3-mode-g4`): optional parameters, up to ten
     parameters (7-10 on the stack), `FAST`, NewType return types; 50 of
     the 68 test programs compile.
     Also open: the differences found against AmiBlitz3's compiler
     (`docs/ab3/variant.md`, "Differences"). The rule for `Stop` without
     the debugger (`int_tests`) is decided (2026-11-01, change
     `debug-constant`): BB2's behaviour in both modes, and the predefined `#__debug` for `CNIF #__debug … CEND`
     (`docs/blitz2/extensions.md`).
  4. [x] `68k_crash_newtype` (AmiBlitz3's tokenised test program) done
     (2026-11-03): blitz2-ab3 compiles it in BB2 mode (rc 0). The hang
     was the alert 8100 0005 at blitz2-ab3's end: its companion `.xtra`
     sets a Macro Buffer of 40000, and blitz2 freed `macrobuff` with that
     size instead of the allocated 8192 (original bug #336, fixed; test
     `ab3_cli` case `macrobuf_xtra`). AmiBlitz3 stops with "Garbage at
     the end of line" in line 1 because in CLI mode it takes a file
     without the extension `.bb`/`.bb2` for text (`CLIModeSupport.ab3`
     449-466 at `@58a11658`); 48 of the 68 test programs compile
     (`docs/ab3/variant.md`, "Measured share").
  5. [x] Checked 2026-11-01 whether TED's baserel data hunk (0x7c8 bytes
     of `.bss` without startup code) is cleared by LoadSeg: not on
     Kickstart 1.3 (only `HUNK_BSS` is), yes on 3.2 – port defect #963.
     Fixed: `ab3cli` stores its `.bss` as zeros in the data hunk
     (`cmake/baserel-nostart.ld`, checked by `hunkcheck --stored` after
     every link); `ted` clears its `.bss` in its entry stubs
     (`programs/ted/src/glue_start.c`, `_bssclear`).
  6. [x] AmiBlitz3's pointer assignment rule done (2026-11-01, OpenSpec
     change `ab3-pointer-assign`): in AB3 mode a pointer takes no basic
     value other than long ("Can't convert types", independent of
     `SYNTAX`); `exec_data` now fails as with AmiBlitz3 (46 of the 68
     test programs compile). NewType left sides and the `SYNTAX 4` part
     stay for G8.
  7. [x] An AmiBlitz3 `.xtra` of a tokenised main source done
     (2026-11-04): a current AmiBlitz3 `.xtra` has 15 switch words
     (`docs/formats.md` §7); `ab3cli` handed it to blitz2's `loadxtra`
     without `-r`, which read the six buffer sizes 2 bytes late (16384 →
     `$40000000`), and with `-r` `xtra_load` refused it (set-up error).
     No loader is written (user decision 2026-11-04: AmiBlitz3's
     developer plans to drop loading tokenised sources): `ab3cli` does
     not use such a `.xtra` and prints `NAME.xtra: AmiBlitz3's format,
     its options are not used`; the compiler's own options apply, the
     mode (AB3) still comes from the `.xtra`. Tests: `ab3_cli` cases
     `ab3xtra_tok` and `ab3xtra_tok_r` (a 15-word `.xtra` with
     AmiBlitz3's default buffers, Macro Buffer 40000). An older 14-word
     `.xtra` (`68k_crash_newtype.xtra`) is read right and handed over as
     before (`macrobuf_xtra`).
  8. [ ] An AmiBlitz3 release without tokenised sources breaks the
     `ab3_cli_ref` cases that read a tokenised file: `inctok_ab3` (the
     include `inctok_ab3_inc.bb2` with AmiBlitz3's `.xtra`) and
     `inctext_bbname` (an include named `.bb`, read as tokenised by its
     name). At the next version bump of the reference AmiBlitz3: take
     them out of `ab3_cli_ref` or record the difference, and decide
     whether AB3 mode follows.
  9. [x] Include case for `@"…"` done (2026-11-04, tasks 4.2 and 6.3 of
     `ab3-mode-g3`): `ab3_cli`/`ab3_cli_ref` case `inc_longlong`
     includes AmiBlitz3's `longlong.include.ab3` (v3.14.0, fetched),
     prints 1234567 with `!ll_ToStr` and reads back an IFF header written
     with `@"…"` chunk IDs (`1234567`, `FORM 4`, `ILBM ILBM` in both). It
     was blocked by "Illegaly nested Condition" (a one-line `If … Then`
     in a macro body open to the end of the expanded line, #967); AB3
     mode now ends such a macro line with `: End If` as AmiBlitz3 does
     (task 6.2). `file.include.ab3` needs G4's optional parameters
     (`docs/ab3/variant.md`, "Strings"; G4 done 2026-11-05).
  10. [ ] Empty string as a library constant: an omitted string
     parameter passes the pointer -1 as AmiBlitz3 does (G4), which
     AmiBlitz3's `lastring` recognises (strings2Lib.ab3:115-117) and
     `libs/acidlibs/strings2lib.c` does not (it copies 0 bytes from -1,
     the same visible result). Afterwards: a real empty string from a
     library (as `Null` comes from `environlib`) instead of the -1; an
     intended deviation from AmiBlitz3's code.
  11. [ ] `End d0` (G5): AmiBlitz3 ends the program with the value of
     d0 as its return code (AmiBlitz3.ab3:22688-22691 sets `returncode`;
     the program end then saves d0 with `move.l d0,(a7)` and returns
     with `rts` instead of `moveq #0,d0 : rts`, 3626-3647 at
     `@58a11658`). The flag holds for the whole program, so every `End`
     returns d0 once one `End d0` is compiled - check whether to follow
     that. Not taken over: `End noa7` (22682, 22795: patches the start of
     the program end routine to `addq.l #4,a7`, so a7 is not reset to its
     start value; undocumented, unused in AmiBlitz3's sources, purpose
     unknown; not available in direct mode).
- [ ] **Tests for the issues labelled `needs-test`** (99 open issues at the
  start, 3 open on 2026-10-29: #14, #26, #42). A failing test is added with label
  `bug-orig` (`tests/README.md`, "bug-orig tests"), named in the section "Test" of the issue,
  and `needs-test` is removed (allowed for these issues, 2026-10-28).
  State 2026-10-31 (open with `needs-test`: #361, #366, #369, #655):
  - [x] #42 (a500-68010); a batch with the new tools (`inject
    allocfail`, the machines `a500`/`a600`, CD image with
    `uaescsi.device`): tests for #939–#942, #825, #647, #636, #524,
    #927, #666, #840, #579 (#824 had one).
  - [x] Second batch: #444 (`ciatrklib-load-readerror-unlock`, inject's
    `readfail` follows `OpenFromLock`, new `ownedunlock`), #356
    (`ted-donew-allocnull-ignored`: the 6th 10-byte allocation is NEW's
    `allocnull`); #14 and #26 had tests (3 of 3 runs REPRODUCED, the
    section "Test" of the issues updated).
  - [x] Label `untestable` (reason in the issue): #896, #675, #607, #469,
    #581, #384, #352, #917 (AllocBitMap of OS 3.2 fails for height 0
    and does not return for depth 0: the copy is never reached).
  - [x] Closed as `not-a-bug`: #848, #821, #806, #819, #440, #433 (a
    failing globalloc never returns: memlib's "Out of Memory!").
  - [x] #946 (bug-port: ricompactdisclib's SCSI CDReadTOC hung after a
    session without scsiflag): fixed, port regression test
    `tests/bug-orig/regression/ricompactdisclib-scsi-after-plain`
    (the new regression mode of the runner); the original's 26-byte
    CD_INFO is #948 (`untestable`).
  - [x] Flaky tests made deterministic: #28, #429, #873,
    #823 (`rishapeslib-savecmap-zero-colours`: the overwrite lands in a
    region of the program's own), #492 (`riamosfunclib-count-zero`: real
    A1200 speed without the JIT, the blocks at the top of memory, under
    Disable - at JIT speed the copy reached the hardware and Amiberry
    sometimes ended).
  - [ ] #361: the only-line path of `freeupa5` is not reached with the
    keyboard (a block covers a line to its end only with a line behind
    it); needs a mouse block to column 127 in teddrive.
  - [x] #369 done (2026-11-21): `ted-outmem-in-blitz2-call` (a macro
    text in an include whose allocation fails during Compile; inject
    `allocfail` by its size), fixed in the port's pair (`@fixed-orig #369 Cc`).
  - [ ] #366: not reproducible on the reference (re-checked 2026-10-31
    with `alertlog`: no alert, no crash).
  - [ ] #655: deferred (needs two machines).
  - Done (2026-10-28), every test REPRODUCED and, except where noted in
    the issue, checked with a temporary fix (FIXED, fix reverted):
    - compiler, Blitz programs in `tests/bug-orig/compiler/`: #2, #3, #8,
      #16 (verdict DIFFERS: the port has other data behind `incdir`, BSS
      followed by `comdata`, so the port's compiler crashes already, not
      only the compiled program; noted in the issue), #22, #23, #27,
      #28, #336 (inject track reports the FreeMem of another size), #19,
      #20 (started like from the Workbench, `wbrun`);
    - libraries, Blitz programs in `tests/bug-orig/libs/` (judged with
      the C libraries, `; @configs clib`): #58, #67, #69, #80, #104,
      #57 (string buffer raised with tedstub `strbuf=`), #107 (started
      with an argument, `runargs=`),
      #110, #135, #137, #171, #177, #179, #189, #191, #203–#209, #211,
      #212, #224, #225, #245, #246, #263, #266, #268, #269, #274, #280,
      #281, #286, #289–#291, #293–#295, #299, #303, #304, #308, #310,
      #314, #316, #318, #319, #321, #322, #334, #306, #307 (`wbrun`); test data (8SVX, ILBM, MED,
      tracker modules) generated by `tools/mktestdata` from
      `libs/ID.*.spec`;
    - libraries, snitch tests in `libs/tests/bugorig.c`: #112, #115–#119,
      #127.
  - Closed as not planned (no test possible, reason in the issue): #5,
    #18, #32, #264 (its impact was corrected: without BODY the decoder
    fails with "Can't Read File" or crashes without error checking, like
    any load error, no shape with arbitrary contents), #65 (ASL returns
    font file names of at most 30 characters, a name over 95 is not
    reachable; input in the requester cannot be tested), #133 (no
    error raiser passes a number in d1, so Ern has no correct value; it
    looks like a planned feature that was never carried out), #4
    (`macrobuff` always has 8192 bytes, more than 1365 parameters do not
    fit in a line, nested macros add none).
  - *Formerly open, test programs* (both have tests now:
    `compiler-pushput-leak` with tedstub `objbuf=`,
    `compiler-flushlibs-leak` with 512 MB Z3 RAM):
    #14 (the "Not Enough Object Memory" path was not reached in the
    batch run, even with a 128 KB executable;
    a leak of 14 bytes once seen with `inject track` is not
    reproducible (2026-10-28, no issue): no allocation is left in the
    original or the port after small programs of every construct,
    generated programs of 4000 lines, the largest CD programs (among them
    `GORNY3DLIB.BB2`, 127996 bytes) and one CD source of each of the 47
    compile errors of `blitz2-cd.tsv`), #26 (needs a free block of
    ≥ 256 MB).
  - *Done 2026-10-29 by five agents in parallel* (worktrees, integrated
    on main): residents (tedstub `resident=`, inject `pad`, sources as
    test data `AREA/NAME.src`: #34, #35, #36); Compile & Run / PANIC
    (tedstub `run=`, inject `createprocfail`: #24, #25); input (inject
    `click=`, `doslocked`, `keys=`, `opencount=`, `cd`, `inuse=`: #100,
    #154, #156, #157, #158); the serial remote end for bug-orig tests
    (replies `N`, `S`: #252, #256, #258, #259); the cause of #335 (a
    compiler bug, test added) and with it #90, #91. Found there: #338
    (port: runtheprog did not load a4 with -fbaserel, Compile & Run never
    started a program; fixed, the binary changed).
  - *Solved:* `ted_ab` case 01d-rt-maplib timed out in R5 after 16
    runs in one session (#339). Cause: the original bug #340 - TED's
    a0toname splits the file argument by blitz2's LoadSeg result in d0;
    with the low byte '/' TED opened `mikesmaplib.b/b` ("Couldn't open
    file!"). It depends on the memory layout, so any run can hit it (seen
    also: 05-find C5). Found with `AMIGA_EMULATION_SHOTS` and a temporary
    log of failing DOS `Open` calls. teddrive now recognises it and tedab
    repeats such runs in a new session (76ea411); teddrive also sees a
    window opened at the address of a closed one as new (66fa3db).
    Orphaned Amiberry processes of a crashed runner: fixed with
    PR_SET_PDEATHSIG (1651778).
  - *Solved (2026-11-21, #339):* removing a patch was racy: teddrive's
    CloseWindow patch called the original with `jsr`, and a task still
    inside it when teddrive removed the patch and ended returned into
    freed code; also with a `jmp` patch (teddrive's Open, reqtrap's
    AutoRequest/EasyRequestArgs) a task interrupted between the library
    vector and the stub ran into freed code. Now the stubs and their data
    are in an AllocMem block that is never freed (about 100 bytes per
    run; `tests/corpus/amiga/patchblock.h`), teddrive reads the ring of
    closed windows through a pointer, every call counts itself in and the
    removal waits for the calls inside (tests `patchblock`,
    `patchblock_broken`).
    The same for the patches of `tests/bug-orig/amiga/inject.c`
    (2026-11-21): trampolines in the block, the removal waits (tests
    `inject_race`, `inject_race_broken`).
    The same for the `dosopen` patches of `tests/bug-orig/amiga/wbrun.c`
    (2026-11-21; tests `wbrun_race`, `wbrun_race_broken`).
  - *Solved (2026-11-21, R12):* a program started the Workbench way without
    `WBStartup` (wbrun) flooded `reqtrap` with requesters or halted the
    CPU: DOS raises "Software Failure" (error 87000004) from the packet
    wait of the process, and reqtrap's handler wrote with `Write` in that
    process, which raised it again. The handlers (reqtrap, and inject's
    alert patches) now make no DOS call in the context of the requesting
    task (`tests/corpus/amiga/ctxwrite.h`: a writer process), reqtrap
    answers that requester with "Suspend"; both are an option (`reqtrap
    -harden`, `inject ctxwrite`), by default the tools behave as before.
    Tests `reqtrap_stray`,
    `reqclose_stray`, `inject_alert_stray` and their broken twins; the two
    `regression/wbstartuplib-without-wbstartup*` tests check the requester.
  - *Runner features:* done: program arguments (`runargs=`, #107),
    the macro buffer of the default options (tedstub `macrobuf=`, used
    for #336), the start from the Workbench (`wbrun`: #19, #20, #306,
    #307, #21: the port ends in the start directory, libnix's startup
    restores it - a deviation, documented (user decision 2026-10-29); from
    the CLI blitz2 does not change the directory, correctly); found
    there: #337 (wb_exit: Permit before blitz2 has returned; test with
    wbrun freeseg, the port comes out FIXED, libnix answers without
    Permit); a program needs the command WBStartup to run from the
    Workbench (manual), not a bug; lib_OpenCnt of dos.library is no
    measure in the emulator (VNCClip.supervisor opens and closes it in
    the background), wbrun counts the calls of the process; the
    others see above.
  - *RWE userlibs* (about 180 issues, labels `lib:ri…`, `ciatrklib`,
    `bb_blitlib` ...; 2026-10-30): Blitz programs in
    `tests/bug-orig/rwe/ID.bas` with `; @rwe NAME...` (`tests/README.md`, "bug-orig tests"):
    ref = blitz2 2.10 of the CD with the library's reference (`RWE_LIBS`;
    a reference build requires the fixture `rwe_refbuild`), port/clib
    with the C build; the pass file's `file=DEST|SRC|TAG` stages a file
    for one configuration (`corpus_runner`: a tag without configuration
    fails). Pilot, all REPRODUCED and FIXED with a temporary fix: #851
    (wrong result), #827 (64 KB overwrite kept inside the list's own
    memory), #649 (d0 left as the address argument; the serial remote
    end), #680 (stack: crash, the session ends in a timeout). Open: a
    test of rievallib (variant `rwe-1999-eval`, number 121 = polylib of
    the CD's acidlibs) needs a ref with other acidlibs.
  - *Not reproducible in the emulator:* #42 (a real 68010 with a moved
    VBR; Amiberry runs a 68020).
  - *Found during phase 2:* #333 (palettelib chunk walk: the port
    compares the sign of the difference, the original the addresses;
    label `bug-port`, with an audit of the same pattern in 2dlib,
    polylib, linklistlib), #334 (medlib: a masked track does not
    advance the note pointer, original bug, test done), #335
    (programs using blitzoslib hang at End: a compiler bug, calcmaxs
    before fixjsrs, test done).
- [ ] **Emulator tests that fail under load near their time limits**
  (observed 2026-11-05, several agents using the emulator at once): the
  session time limits are fixed numbers of seconds that count from the
  start of the Amiberry process, so a slow machine eats the margin
  (`amiga_emulation.h:46-57`: the wait for a slot does not count; a
  first-save session's cold boot until the save has a limit of the same
  length). Observed:
  * the port regression test of #946 (ricompactdisclib, uaescsi.device):
    ref session 61.8 s against the 60 s of its `; @pass timeout=60` for
    its first-save snapshot; alone and in other runs it passed (76.85 s
    total). The default `BUG_ORIG_TIMEOUT` is 90
    (`tests/bug-orig/CMakeLists.txt:73`). The test is replaced by the
    fixed test `rwe/ricompactdisclib-cdstatus-cdinfo-short` (#948, 30 s;
    its first-save snapshot is the one of the library's CD image).
  * `host_emulator` (ctest `CMakeLists.txt:113-116`, 300 s plus the queue
    wait; runs the host tests with the label emulator, among them the
    snapshot test, session `p.timeout = 90`,
    `tools/tests/test_amiga_emulation_snapshot.c:139`): "no free emulator
    slot". `take_slot` (`tools/lib/amiga_emulation/amiga_emulation.c:797-805`)
    fails at once, without waiting, when the process already has a
    session running and every slot is taken (`AMIGA_EMULATION_MAX`,
    default 4).
  * `host_emulator`, its `amiga_emulation_snapshot` (2026-11-09, during
    `ctest --preset all`): the case "corrupted"
    (`tools/tests/test_amiga_emulation_snapshot.c:365`) needed 20.02 s:
    the restore of the snapshot found no start for 15 s ("restore failed
    (no start): kept, boot cold" at 18.70 s), the cold boot after it did
    not end in time. Passed alone, 3 of 3.
  * `ted_ab` (`TED_AB_TIMEOUT` 120, `tests/ted-ab/CMakeLists.txt:39`),
    `ab3_bb2_equivalence_runerr` (`AB3_EQUIVALENCE_TIMEOUT` 600,
    `tests/ab3/CMakeLists.txt:30`), `corpus` (`CORPUS_TIMEOUT` 300,
    `tests/corpus/CMakeLists.txt:53`; the output of
    `tests/corpus/tests/t73_menus.bas`): failed occasionally, passed when
    rerun alone. The cause was not analysed; the limit in question
    (session, ctest `TIMEOUT` or the slot) is not recorded for these.
  * `libs_emulator`, its `rwe_ridatatypeslib` (2026-11-17, with other
    agents' sessions running): `DataTypeReady|layout done||2` expected
    $00000001, got $00000000 (and `DataTypeReady|d0||5`) after the
    program's own 60 s wait in `ready()` ran out
    (`libs/tests/rwe/ridatatypeslib.c:273`); the run took 159 s instead
    of about 77 s; passed in the two runs after it.
  * bug-orig `rigtmenulib-createmenustrip-unchecked` (2026-11-17, R9
    acceptance, `bug-orig` with -j4): the port session was ended by the
    hang check (`hang_after` 8 s, `BUG_ORIG_RUN_HANG_AFTER`) at 11.5 s
    (DIFFERS) while clib came out REPRODUCED; alone REPRODUCED in both.
    Again in a full `bug-orig` run on 2026-11-17, clib this time: the
    program had printed all its output (`before`, `-1`), then the job
    made no progress; at the end the CPU was running in ROM in supervisor
    mode (PC $F81472). Not slowness under load (its sessions take
    1.6-1.7 s): it hangs now and then after its output. Cause not
    analysed. The original's record test
    (`bug_orig_record_rigtmenulib_createmenustrip_unchecked`) shows it
    too: the session ends by a halt or a timeout instead of `done`,
    depending on the snapshot (the original builds the strip from
    address 0, #689); the recording was made tolerant
    (`[session]` `*`, `[run]` `...` behind the six lines, each behind a
    `# varies:` line).
  * originals `bug_orig_record_palettelib_stopcycle_cycon` (2026-11-18,
    W1 acceptance): the original's session ended by its limit at 121.8 s
    of 120 (DIFFERS "(the end)"); alone it passed in 41 s.
  * originals, 2026-11-24 (acceptance runs of round tree, -j by the
    preset): `bug_orig_rianimlib_chunk_odd_address_68000__odd_address_originals`
    and `bug_orig_rishapeslib_lecludgeshapes_odd_cmap_68000__odd_cmap_originals`
    (a600): both cells `end=timeout` at about 11.5 s of a 90 s limit, no
    result file (by the timing probably the hang check's `hang_after`
    of 8 s, as with rigtmenulib above, not the limit; not checked);
    alone each passed twice.
    `bug_orig_record_ted_freeupa5_allocnull_dangling`: the original's
    recorded `TIMEOUT` came out `OK` (gate D rescue "FAIL step 6
    timeout"), DIFFERS; alone it passed three times.
  The ctest `TIMEOUT` of the tests already includes
  `EMULATION_QUEUE_WAIT` (7200 s, `cmake/emulation-queue.cmake`) per
  session; only the session limits (`timeout=` of the runners, `@pass
  timeout=`, `AMIGA_RUN --timeout`) and the fixed `host_emulator` /
  `amiga_emulation_*` limits (`tools/tests/CMakeLists.txt:51-62`) have no
  allowance for load. To decide: (a) raise the limits (the session
  limits of tests close to them; hangs are then caught later), (b) scale
  them with the load (e.g. by the number of busy slots or the measured
  boot time of the session), or (c) serialise the tests that run
  near their limits (ctest `RESOURCE_LOCK` or a lower `AMIGA_EMULATION_MAX`
  for the agents). First step: record which limit ended each failure
  (the `@stat` line has `end=timeout`, `tests/README.md` "Test statistics").
- [ ] **Test model beyond the library tests** (OpenSpec change
  `libs-tests-capture`): the shared model (`tests/README.md`, "The test
  model") and the fix-scope check are implemented for the library tests
  (`libs/tests/expected`), the bug-orig tests (OpenSpec changes
  `bug-orig-test-model`, 2026-11-13, and `bug-orig-basic-tests`: the
  tests whose program runs are tests of the BASIC test model,
  `ID.test.bas` with `ID.test.toml`, no `.expect`/`.orig`; the old form
  that is left: "Tests left in the old form") and the corpus (OpenSpec
  change `corpus-test-model`, 2026-11-13: the notes rows of
  `tests/corpus/notes.tsv` are the pairs `NAME.orig.out` /
  `NAME.fixed-N.out` and `NAME.orig.exe` / `NAME.fixed-N.exe` in
  `tests/corpus/expect`, the target `corpus-expect-record` accepts only
  agreeing runs, `corpus-expect-update` makes a pair only with
  `CORPUS_UPDATE_FIX`, fix-scope covers `tests/corpus/expect`). Open:
  * pure compute libraries: explicit setup/act/verify asserts instead of
    captured values;
  * a cheaper writer for block observations (`libs/tests/capture.c`,
    `line_begin`: a `snprintf` and a byte loop per observation; the two
    block programs take about 2.5 and 3 minutes of the emulator run);
  * `LIBS_CAP_DUMP` (the bytes of a case or block) has no option in
    `libs/tests/emulator.cmake`.
- [ ] **Tests left in the old form**: the bug-orig tests that are not
  tests of the BASIC test model yet keep `ID.bas`/`ID.drv`, `ID.expect`
  and `ID.orig` for now (user decision, `~/.local/share/bb2-c-work/decisions/rounds/tr/decisions.md`,
  "Group 4: split the two long bug-fix-workflow requirements; the old
  form \"for now\""). Categories, counts, reasons and what would let them
  move: `docs/testing-old-form.md` (41 TED tests, one hand-written
  compile-only test, `compiler-checklib-examine`, and the self tests of the
  old runner). Several tests of the model run in one session: the bundle
  tests (`tests/README.md`, "Bundle tests"; one cell on the side port, a
  plain session key), started through ctest; the expression matrix's
  generated tests are tests of the model and bundled where the bundle rule
  allows (change `exprmatrix-model-tests`).
- [ ] **Bundles with test-local data and runs from the editor** (user
  decision, `~/.local/share/bb2-c-work/decisions/rounds/tb/decisions.md`,
  "K2, R1, Q17" and "K1, K2 follow-up, G1": left out of the first set for
  now, a follow-up change after it): the bundled runs of the BASIC test
  model (OpenSpec changes `basic-test-bundle-*`) leave out the cases of a
  test with a `[data]` table and of a cell with `editor-run = "on"`
  (`tj_bundle_case`, `tools/lib/testjudge`). Open: the data of a member
  staged in its cell's directory of the bundle; the hang check of a run
  from the editor, which a session arms once from its first cell's run
  (`hang_after` with `hang_from=run` in `caserun.c`, `corpus_session_start`
  in `corpus.c`; `editrun` is per cell), so a member behind the first
  needs an arm of its own; one volume for the bundle (design decision 5 of
  `basic-test-bundle-key`) does not change that.
- [ ] **Further work on the test run time** (user decision 2026-11-23,
  dropped for now: `rounds/tb/decisions.md`, "Test-speed work ends with U1
  and T1"): bundling brought `ctest --preset all` from 521 s to 478 s; the
  rest of the time lies in a few large tests (`ted_ab` 267 s,
  `corpus_req`, `libs_emulator`, `host_emulator`, `ab3_bb2_equivalence`),
  the prev comparisons, the tests that run alone and the wait for emulator
  slots. Not done: a measurement of an undisturbed full run (emulator CPU
  and state samples, the critical path, idle time per session phase:
  emulators were seen idle while all slots were taken); bundling the
  originals side; more port cases in bundles (own whole-program assertions
  of one-case members, 190 cases; sources with more than one port cell, 14
  cases, with per-source cells). Analyses:
  `~/.local/share/bb2-c-work/analysis-bundling/`, `analysis-timeouts/`,
  `analysis-bundle-filter/`.
- [ ] **libs_emulator misses the restore grace under load**: in both
  `ctest --preset all` runs of 2026-11-21 the session of `libs_emulator`
  did not start from its snapshot within the 15 s grace
  (`snapshot.log`: "restore failed (no start): kept, boot cold") and
  paid the wait plus a cold boot; alone it restores. Its `TEST:` holds
  142 files (326 MB). A cold session also lacks the device `DH2` and the
  volume `SNAP` of the snapshot mode (`tools/lib/amiga_emulation`,
  "Snapshot mode"), which made `rwe_ridoslib` fail until it compared the
  device list by known names. Cause not examined yet.
- [ ] **rwe_residents_cd compares bytes**: since #970 Create Resident of
  blitz2-c writes 0 into the bytes the loaders do not read (pad bytes,
  a constant's data and procnum, pointer remains), so its residents are
  reproducible; `tools/blitzres/check.cmake` still compares the dumps
  (`blitzres --dump`), because the original's files differ in those
  bytes. Measured (2026-11-05, `lvo`, `custom`, `datatypes`, `AHI`):
  the port's files equal blitzres's byte for byte except the long word
  padding at the end of the hunk, which menu5 fills from `hello`
  (`'ZAP',0`, stmts.c) and blitzres with zeros (`lvo`, `custom`,
  `datatypes`: 2 bytes each; `AHI` is equal). To do: blitzres pads with
  `'ZAP',0` like menu5 (changes the residents of the build:
  `libs/userlibs/rwe/residents/`), and `rwe_residents_cd` compares the
  port's files with blitzres's byte for byte (the reference's still by
  dump), with a test on a broken file.
- [ ] **Coverage: open points** (openspec change `test-coverage`,
  `tests/README.md` "Coverage"):
  1. [x] **`genhtml --branch-coverage`** done (2026-11-06): lcov 2.6
     reads `all.info` with and without the option without a message.
     The host coverage measures only the program code now
     (`programs/*/src/`, `shared/`; user decision), so the branch records
     lcov 2.0 refused (tools code whose processes fork and end with
     `_exit`, e.g. `test_amiga_emulation_run.c:200`) are gone, and
     `testinfo map` drops no branches. lcov 2.5's count check on merged
     branches (`BranchElement::merge` in `lcovutil.pm`) was not rechecked
     (only lcov 2.6 is installed).
  2. [ ] Tests for the 182 measured compiler functions no test reaches
     (most of them compile error entry points and the editor side of
     the compiler); the list comes from the tracefiles of a coverage
     run.
  3. [x] **Compiler files in the `genhtml` report** done (2026-11-06):
     lcov 2.6 left them out of its report and totals (function bitmaps:
     `FN:`/`FNDA:` but no `DA:`). `testinfo map` now writes one `DA:` per
     function whose first line is known, on that line with the function's
     count (its entry, not a line count); `testinfo select` still selects by the
     functions. On the map inputs of a full run the report went from 13
     to 38 source files (functions 243 of 254 to 1081 of 1281);
     `--branch-coverage` adds 36 `inconsistent` warnings (no branch data
     of the compiler tests in the six files the host tests measure too;
     a diagnostic, no error). Details: openspec change `test-coverage`,
     design.md, task 7.4.
  4. [ ] **TED and the libraries in the coverage configuration**
     (openspec change `coverage-ted-libs`, design.md "The coverage run"):
     the run of 2026-12-14 reached 343 of 435 functions of TED's sources
     (core with its host tests 211 of 232) and 2124 of 2340 functions
     (17 439 of 20 068 lines) of the measured libraries. Open: the
     libraries with `__entrypoint` routines and debuglib are not
     measured; the tests that fail in this configuration only
     (`libs_emulator`'s register contracts kept by chance, the #1015 kind
     of port defect in 14 programs; `examples_a500` out of memory;
     `debugger_*` with TED's object buffer; two bug-orig tests that depend
     on the libraries' layout); programs run from TED (Compile & Run)
     are not measured.
- [x] **a1200 and a600 on Amiga Forever's Workbench 3.1** done
  (2026-11-06; user decision: Amiga Forever 11 as the reference set, fewer
  dependencies): `default.uae`, `a600.uae` and the RTG variant use
  `amiga-os-310-a1200.rom`/`amiga-os-310-a600.rom`, `workbench-311.hdf`
  and `workbench-311-rtg.hdf` of `cmake/setup-amiga-forever.cmake`; the
  Kickstart checks of the `amiga_emulation` tests expect 40. Nothing is
  added to the Workbench; the tests that depended on the AmigaOS 3.2
  hardfile by accident bring what they need (`AMIGA-EMULATION-SETUP.md`,
  "What the tests bring along"): AmiBlitz3's `ab3pft.library` (fetched,
  v3.14.0) in `Blitz3:Libs` and `Blitz3:` assigned before every
  compile (AmiBlitz3 removes it, `docs/ab3/variant.md`); `tedprobe` sets
  the German keymap; rimisclib's font prefs in a private `ENV:` (3.1's
  IPrefs kept the broken file in use); rilesdebuglib's RastPort planes
  in chip memory (3.1's Text() draws with the blitter); systest_cmdlibs
  holds mathtrans.library open over the finit comparison (the last
  CloseLibrary of mathtrans.library 37.1 leaves another a1); the expect
  files of AmiBlitz3's programs allow `Ram Disk`, the Kickstart version
  and SPPow's 2.249999 of mathtrans.library 37.1. `tests/data/blitz2-cd.tsv`:
  the six `LINE_TORUS*.BB2` from the original blitz2 on 3.1 (the compiler
  folds float constants with the ROM's mathffp.library, whose last bit
  differs on 3.2: `11*(2*Pi/200)` = `$B0EF3B3F` on 3.1, `$B0EF3A3F` on
  3.2; blitz2-c gives the same as the original on both).
- [x] **regression_ricompactdisclib_scsi_after_plain on Workbench 3.1** done (2026-11-06):
  the original's reference run played, then stopped with the alert `8100 0005`
  (corrupt memory list) when the program ended: uaescsi.device's 34 bytes of
  CDInfo for the 26 of `CDStatus` go behind the original's data (BUG(orig)
  #948) and on 3.1 hit the free chunk behind the executable. The program
  now holds (`Repeat : Forever`) after "played" and the expectation is
  `[session] timeout` with the output up to "played", so the test keeps
  checking what #946 is about (playing after a plain run) without the
  original reaching its own crash; limit 20 s; 3 of 3 runs passed.
- [ ] **bug-orig verdicts that changed with Workbench 3.1** (`ctest
  --preset bug-orig`, 2026-11-06, against the 3.2 run of the same day:
  339 of 346 the same): better on 3.1 `freqlib_doslist_unlocked`,
  `freqlib_libs_not_closed`, `blitzcoplib_maxslice_zero` (DIFFERS ->
  REPRODUCED: the reference run timed out on 3.2). To look at:
  `rimisclib_openfontprefs_alloc_unchecked` (REPRODUCED -> BROKEN:
  Workbench 3.1 has no `ENV:SYS/Font.Prefs`; done 2026-11-06: the setup
  script writes `ENVARC:Sys/font.prefs` into both 3.1 hardfiles
  (`hdftool edit --write-hex`), REPRODUCED again, `ctest --preset
  emulator` 87 of 87; rerun the setup with `-DFORCE=ON`);
  `rimisclib_initargparse_unbounded` (DIFFERS -> BROKEN: the original's
  overwritten NextArgChar$ code, `$78` bytes = `moveq #$78,d4`, runs
  through on 3.1 and prints "at most 255" - the expectation does not see
  the overwrite; done 2026-11-13: the string is 256 characters and
  `$70 $2A $4E $75` (`moveq #42,d0 : rts` on the entry of NextArgChar$),
  the original returns 42 characters whatever the layout, the expectation
  asks for the first 255; REPRODUCED for port and clib, FIXED with a
  temporary fix); `bb_blitlib_createshape_count0` (clib: timeout instead
  of the original's halt, DIFFERS; ref and port REPRODUCED).
- [x] **Accepted bug-orig DIFFERS (memory layout)** decided (2026-11-06):
  these tests come out DIFFERS in every saved run, because the C build's
  memory layout differs from the original's, so the overflow reaches other
  data (or the crash happens elsewhere) and the session ends differently
  (original: done or timeout, C build: halt or timeout). The bugs are
  reproduced as far as they can be; the verdict stays DIFFERS until a test
  observes the bug before the crash (as 87f5f38 did for
  `regression_ricompactdisclib_scsi_after_plain`: hold the program after
  the observation, expectation `[session] timeout`):
  - [ ] `compiler-incdir-overflow` (#16): the port has other data behind
    `incdir` (BSS followed by `comdata`), so the compiler itself crashes;
  - [x] `ridoslib-path-buffer-overflow` (#627) done (2026-11-17): the
    buffer is gone (fixed), the test comes out FIXED;
  - [ ] `ripacklib-unpackiff-zero-planes` (#777): original timeout, port
    halts (256 plane pointers over other data);
  - [x] `rilesdebuglib-addprocessptr-no-limit` (#700) done (2026-11-20):
    the table holds 20 entries (fixed), the test comes out FIXED;
  - [ ] `rimisclib-ezrequest-args-unbounded` (#748, #756): original
    timeout, port halts;
  - [ ] `blitzcoplib-maxslice-zero` (#406, clib),
    `rigfxlib-cpucls-no-plane-crash` (#680) since m68k-amigaos-gcc
    16.2-rc24 (2026-11-11): the code on their bug paths is unchanged, but
    the crash follows the memory around the program (4 bytes more or less
    in the launcher `reqtrap` flip the RWE test; the rc23 binaries
    show the same on a cold boot; rigfxlib already came out DIFFERS in 7
    of 32 earlier runs); a new `.orig` does not help, the original is
    just as sensitive;
  - [x] `compiler-macro-textlen-word` (#964) done (2026-11-07): the bug
    is fixed, the test is a fixed test (clib only, no reference session).
  Each can be reworked on its own; so far no test observes its bug before
  the crash. `riarexxlib-parser-no-limit` (#537) was DIFFERS for the same
  reason since the `halt` session end (d147c8a: the original hung, the
  C build halted) and is reworked (2026-11-06): the command is the word
  "aaa", 253 spaces and the bytes of `CLR.l d0 : RTS`, which overwrite the
  first instruction of `_nextparsearg` (the message has 0 arguments, the
  C build reads the word a second time from `stringbuffer`: 2); nothing
  crashes, ref, port and clib are REPRODUCED (`one argument 0`, session
  done), 3 of 3 runs. Separate: a `wbrun` reference session can die under
  host load (alert `87000004`, AN_AsyncPkt, then the requester idles until
  the time limit; seen once in `compiler-wb-info-shortread`, REPRODUCED in
  the other runs).
- [ ] **Immutable strings (idea, long term)**: in BB2 a string variable
  is string and string builder in one (the memory of the variable is
  changed in place: `MaxLen`, `&a$` with `Poke`, libraries writing the
  length at -4). Immutable, shared strings as in .NET would need
  reference counting (no garbage collector), a separate builder type,
  constant strings in the code or data hunk (the hunk format has no
  read-only type) and libraries written for them. Not for BB2 or AB3
  mode (existing sources and AmiBlitz3's binary libraries rely on
  mutable strings): only as a language variant of its own.
- [ ] **`#` constants like C's `#define`** (user wish of 2026-11-29, with
  the decisions Q14 and Q15 of the change `type-system-rework`): a `#`
  constant should in future work more like C's `#define` and keep the
  original tokens of its definition, not only its value; the warning
  `quickwrap` now keeps only whether the value comes from `$` and `%`
  constants (Q14), and a constant of a resident keeps not even that. To be
  planned as a change of its own (what a use of the constant is then
  typed and folded as, residents, both modes).
- [ ] **Four flaky bug-orig tests** (seen 2026-11-07, 2026-11-09 and
  2026-12-05, not worth more effort before the fixes of their areas):
  `rishapeslib-savecmap-zero-colours` sometimes comes out DIFFERS in the
  clib configuration, `rishapeslib-read-palette-colour-count` too (#820:
  a 768 KB wild write, its end depends on the memory layout; the original
  ends as `halt` or `done` from run to run), and `ted-setdefs-flags-lsl7`
  sometimes halts in C5; `bug_orig_record_ted_freeupa5_allocnull_dangling`
  (the original's record, a dangling pointer) sometimes observes `OK`
  instead of its recorded `TIMEOUT` (1 of 4 runs, also without the crash
  check). They pass in other runs; look at them again when their bug is
  fixed.
- [ ] **Compile-time warnings** (from the archived change
  `compiler-warnings`, its task 1.3; decided 2026-11-08): the queue that
  collects warnings raised during a compile and shows them after it (the
  editor's requester, the console). It comes with the first compile-time
  warning; `resclash` (#36) is raised while the residents are loaded and
  needs no queue. The design is in the archived change's `design.md`.
- [x] **Literal characters** done (2026-11-13): #1018, OpenSpec change
  `literal-characters` (approved 2026-11-12; the follow-up of #374): any
  Latin-1 character from `$81` in strings and comments as the token pair
  `$90 cc` (`docs/formats.md` §3.2, the first byte `$90` reserved, the
  library `literallib` with 127 dummy tokens `$9081`-`$90FF`, the userlib
  `literal/literallib.obj`, the reservation check of `blitzlib`); TED-C,
  the compilers, AB3 mode's loader, the host tools, TED A/B `31-literal`
  and `32-literal-load`. To archive the change after the merge.
- [x] **Corpus data without the CD** done (2026-11-13): OpenSpec change
  `corpus-generated-data`: `t110_audio`, `t111_tracker` and `t112_med`
  load two 8SVX sounds, a NoiseTracker and an MMD0 module that the build
  generates from `tests/corpus/data/*.spec` (`mktestdata`), staged as
  `CORPUS:data/NAME` by `corpus` and `corpus_runerr`; no corpus pass
  mounts `BB2:`, so `ctest --preset all` runs all corpus programs without
  the CD. Their expected outputs recorded again from the original; the
  configure-time check `tests/corpus/check-data.cmake`. The CD variants
  of the three programs are not kept (user decision 2026-11-13). To
  archive the change after the merge.
- [x] **TED-C glyphs for `$A0`-`$FF`** done (2026-11-13): OpenSpec
  change `ted-latin1-glyphs` (user decisions 2026-11-13, after #1018):
  TED-C's screen fonts have 256 glyphs, generated in the build by the
  host tool `tedfont` from TED's `chars8.b`/`chars.b` and the glyph
  sources `programs/ted/fonts/glyphs8.txt`/`glyphs6.txt` (8 px: unscii-8,
  public domain / CC0, adapted to TED's letters; 6 px drawn in TED's
  style; `$81`-`$9F` a hollow box, `$A0` blank; the 6 px glyph 26
  redrawn); a literal map beside `chmap` gives every redraw the
  character. Host tests `test_fontlit.cpp`, `test_literal_redraw.cpp`,
  `test_tedfont.cpp`; TED A/B `33-literal-glyphs`, `34-literal-glyphs6`,
  `35-literal-typed`. The user's review of the screenshots (task 5.2) is
  the gate of the merge; to archive the change after it.
- [ ] **Buffer access annotations** (planned 2026-11-12, implementation
  postponed by the user's decision of the same day): implement the
  OpenSpec change `buffer-access-annotations` - a `BL_ACCESS` macro for
  buffer+length pairs in the public headers of `shared/` and `tools/lib/`,
  `_FORTIFY_SOURCE=3` in `HOST_SANITIZE`, the rule in `CLAUDE.md`, tests
  of the checks and two small hardenings.
- [x] **NDK calls with a parameter in a3/a4 in the libraries** done
  (2026-11-14): OpenSpec change `ndk-safe-calls` (audit of 2026-11-14):
  shadow headers of the NDK's inline headers for the libraries
  (`cmake/ndk-calls.cmake`, `libs/include/ndk/`): safe forms with `exg`
  for the seven functions the libraries call, the 28 others poisoned, a
  configure check of the list against the NDK, the unused varargs
  wrappers no longer emitted (about 11 KB). Fixed with it: #516
  (riapplib AddAppIcon), #1027 (rimisclib EZRequest/EZRequestArgs);
  reworks of gtlib (#328, KEEP_A3 gone), rundebuglib, rilvcallhooklib,
  riwbspritelib (#1028, deviation entry). To archive the change after
  the merge.
- [x] **The tool tests as snitch programs** done (2026-11-17): the 41
  plain-C tests in `tools/tests/` are snitch programs (C++20) on
  `testutil.hpp`; the 26 headers of `tools/lib/` without `extern "C"` got
  it. Each file runs the checks it ran before (counted per file; hdf and
  teststats now count their former `failures++` paths as checks).
- [ ] **A smaller compiler stack** (user decision 2026-11-17, after
  #1080): `main` (`programs/blitz2/src/main.c`, `COMPILERSTACK`) gives
  blitz2 and blitz2-ab3 a 48 KB stack of their own for the whole session
  when they start on a smaller one, so the deepest expressions the
  original's tables allow (31 nested calls with 32 parentheses inside,
  22 KB measured; the coverage build about 30 % more) compile. On an A500
  that is close to a tenth of the memory. Ways to lower it: switch to the
  own stack only around the compile, not while the editor or a compiled
  program runs; a stack check in the evaluator (`eval4`: the stack pointer
  against the lower bound) that ends a too deep expression with a compile
  error instead of a crash, so the stack can be about 16 KB (a deviation
  from the original's limits for the extreme cases only); smaller frames
  (`getelement2`, 136 bytes per level).
- [ ] **`LIBS_UPDATE_FIX` cannot name a key that contains `;`** (found
  2026-11-18 in round W2): the cache variable is a CMake list (`KEY#N`
  separated by `;`, `libs/tests/CMakeLists.txt`), so a `;` in a key splits
  it, and `\;` does not help: the `results` tool still gets the key in
  two parts. #632's key `ConvToPostFix|buffer|"1,2;3"|1` needed it; the
  pair was written by calling the target's own step
  `results libs-update RUN_DIR EXPECTED_DIR --fix KEY#N` by hand on the run the
  target had just made. A fix: an escape for `;` in the variable, or a
  file of keys; with a test of a key with `;` in `libs_capture_target`.
- [ ] **`libs-update` does not rebuild the RWE userlibs it tests** (found
  2026-11-18 in round W3, group C3): the target depends on `libs_tests`,
  `acidlibs` and `host_tools` only (`add_dependencies`,
  `libs/tests/CMakeLists.txt:157`). The `NAME.obj` of an RWE userlib reaches
  the run as a path in `-DUSERLIBS` (the global property `RWE_EMULATOR_LIBS`,
  `libs/userlibs/rwe/CMakeLists.txt:226`); the targets that build those
  files (`blitz_library`'s `NAME_obj`, part of `ALL`,
  `cmake/BlitzLibrary.cmake:207`) are no dependency of `libs-update`, and
  `libs_tests` does not link them. After a change to
  `libs/userlibs/rwe/NAME.c`, building the target `libs-update` alone runs
  the old `NAME.obj`: the first run after a change of `rireqlib.c` reported
  "0 cases changed" and wrote nothing; after a full `cmake --build` it
  worked. A fix: make `libs-update` depend on the `NAME_obj` targets of the
  userlibs in `RWE_EMULATOR_LIBS`; with a test in `libs_capture_target`.
  `libs-capture` passes the same `-DUSERLIBS` but runs the originals, so
  its result does not depend on the `.obj`.
- [ ] **Stringify of macro parameters** (idea of the user, 2026-11-21, not
  decided): a bb2-c extension that puts the readable text of a macro
  parameter into a string, tokens as their names. Today `` "`1" `` keeps
  only the second byte of a token, and the original and the port differ
  there (`programs/blitz2/src/parse.c:362`, its `DIFF` comment calls the
  case unreachable; an issue is to be opened). The test
  library of change `basic-testlib` could show the expression of a failed
  check with it, but only in tests that do not run against the original
  compilers, which do not know the extension.
- [ ] **Setting up an agent's git worktree** (seen 2026-11-22, to be
  decided later): a fresh worktree has none of the main checkout's data, so
  every agent first links `archive/{cd,aminet,amiblitz3,bernd,ancient}`,
  `.cache` and the files of `amiga-emulation/` by hand, each time in another
  form, often chained with `git status`. Claude Code's worktree guard
  refuses such chains ("names git in a form too complex to verify that it
  stays inside the worktree"); the agent then splits the command and
  retries. Options: a Claude Code hook that creates the links when a
  worktree is made (hooks are exempt from rule 6, nothing may depend on
  them); a CMake option that points the build at the main checkout's data
  (`-DBB2C_DATA_ROOT=...`, with tests); or a fixed list of single commands
  in the agent definitions.
- [ ] **The requester query sees the whole requester text** (user
  decision 2026-11-23, Q-A21 in `rounds/tr/decisions.md`: "Requester-Tests
  sollten schon alles vom Requester sehen können. Als Limit dokumentieren
  (b), aber in TODO.md hinterlegen, da (a) das Ziel sein sollte."): the
  query `requester` of the test model takes only the line `REQUESTER: ...`
  of the output, so a requester text with a line break (an EasyRequest
  with several lines) is cut there and its further lines, the gadgets
  and the answer end up in `output` (documented as a limit in
  `tests/README.md`, "What `requester` sees"). The goal: the query sees
  the whole requester. Where to look: what records the requester,
  `reqtrap` (`tests/corpus/amiga/reqtrap.c`, `auto_c`/`easy_c` write the
  texts as they are; test `tests/corpus/amiga/reqtraptest.c`), and the
  runner's split of the output (`cr_parse_run`,
  `tests/corpus/runner/caserun.c`): e.g. reqtrap escapes the line breaks
  of a text or ends a record with a marker the runner reads to.
- [ ] **A stand-alone test runner for Blitz tests** (user decision
  2026-11-23, deferred): running a test of the BASIC test model by hand,
  from the command line or from TED, with readable results, waits until
  everything a real test runner needs can be done: auto-registration of
  the cases, stringify (see "Stringify of macro parameters"), program
  options for the output format, the output file and filtering, progress
  on the console, and what else one would expect of such a runner. Today a
  hand-run needs the runner's preprocessor and driver (`corpusrun case
  --print-driver`) and gives only the raw entries of the result file; the
  options weighed (a second macro file, `TLBegin ""` to the console, a
  hand driver with a formatter) are not taken.
- [ ] **TED and the command-line run as libraries (idea of the user,
  2026-11-22; an idea only, not planned)**: two readings.
  - On the Amiga: TED as a `.library` with a jump table, so that other
    programs can tokenise or detokenise without starting the editor.
    Today TED is the program `ted`, which the launcher `blitz2` loads with
    `LoadSeg`. It would need a library base, reentrant code instead of
    TED's global state, and no libgcc/libnix helpers or an opened
    UtilityBase.
  - On the host: the tokenizer/detokenizer of TED and the core of the
    command-line run (`programs/blitz2/src/clirun.c`) as a host library
    (static in `tools/lib`, or a `.so`), used natively by host tests,
    `corpusrun` and `tools/exprmatrix` without the emulator. It would need
    the computing part separated from the Amiga calls, as `shared/` does
    for some files; `tedsrc tok` is a start.
- [ ] **String functions folded on the expression tree** (user decision
  2026-11-24: a candidate for after the expression tree, #1180 step 5):
  with the whole expression built before its code is written, blitz2 can
  compute string functions of known arguments and rewrite lengths of
  concatenations, as an optimization with intended byte changes
  (`-DPREV_INTENDED`) and tests of the results:
  - `Len` and `Asc` of a string literal at compile time (`Len("abc")` = 3;
    `Asc("")` = -1, the library's value); further constant string
    expressions such as `Chr$(65)` or `"a"+"b"`.
  - `Len` of a concatenation as the sum of the lengths:
    `Len(a$+b$)` = `Len(a$)+Len(b$)`, `Len("a"+a$+"c")` = `Len(a$)+2`.
    String functions in the argument are still evaluated once, in their
    order; only the copy into the string work area goes. The original
    copies without a bound: a concatenation longer than the string buffer
    (10240 bytes by default) overwrites the memory behind it, the
    rewritten form gives the length (a deviation for `deviations.md`).
  - The argument's reading has already used the string work area's
    library and written the literal: decided on the node, the code goes
    but the library stays linked (as the dropped conversion of #1177 in
    `expr-tree-4a-emit-after-build`, its decision 4).
  - First count in the corpus how often such expressions occur
    (`Len` of a literal, of a concatenation, of a plain variable).
- [ ] **The typing pass iterative** (user decision 2026-11-26, expr-tree-5
  4.1, "Accept, document"): `exprtyping.c` (the operand-only type system,
  #1235) recurses over the tree of an expression, so blitz2 types only
  trees of at most 64 levels by it (`P5DEPTH` in `eval.c`); a deeper tree
  is typed by the type so far (`docs/blitz2/expression-types.md`, "Quick:
  every operation in 48.16"). Make the pass iterative (an explicit stack,
  as the build's precedence stack) and drop the limit, with a test of a
  tree deeper than 64 levels.
- [ ] **`x/2*2` as an even-number operation** (user decision 2026-11-24,
  expr-tree-5 Q4, F3: a candidate for after the expression tree, #1180
  step 6): the quotient of `/` of two whole operands is whole at once,
  rounded towards zero, whatever the destination (spec
  `compiler/expression-types`, "A whole division rounds towards zero";
  the exceptions under a Quick or Float destination and beside a Quick
  keep the fraction), so `r.l=i/2*2` with i=7 gives 6. The pair `/2*2`
  must not become a no-op, but its effect is "the whole number towards
  zero made even", which blitz2 can compute without the division and the
  multiplication: for whole values `x - (x Mod 2)` with the remainder
  towards zero, i.e. for x >= 0 `x AND -2`, for x < 0 `(x+1) AND -2`
  (branch-free: add the sign bit, then clear bit 0); likewise `/2^n*2^n`
  clears the low n bits after adding `2^n-1` for a negative x. For whole
  operands only: a Quick operand keeps its fraction (`r.l=q/2*2` with
  `q=7` is 7), and a whole `/` under a Quick or Float destination keeps its
  fraction (`x.q=(w/2)*2`, warning `divfrac`). An optimization with
  intended byte changes (`-DPREV_INTENDED`) and tests of the results for
  positive, negative and odd values; first count in the corpus how often
  `/2^n*2^n` occurs.
- [ ] **The `^` cells of the expression matrix without a value** (design
  of `type-system-rework`, "Findings of task 6.1", model fix 6): 318 named
  cells of `tests/corpus/tests-exprmatrix/named-cells.tsv` (the contexts dq,
  pq, the index contexts and the whole destinations beyond the Long range)
  are left out of the tests (`left-out.txt`, "named cell: no value to
  compare"): the model does not know the last bits of `SPPow`, and the
  conversion of the power (a Float beyond the Long range wrapped, a
  negative or large one to a Quick rounded down and saturated) is not the
  one before, so the value of the cell is not the measured one (`?c`).
  Measure the C library's `SPPow` (mathtranslib) for these operands, give
  the model the value, and let the cells become checks.
- [ ] **The other left-out matrix cells** (`left-out.txt`, 385 cells in all,
  318 of them the `^` cells above): 52 cells whose original value depends on
  the libraries (`If` on a folded Float constant, d1, #1187), 11 whose value
  the original compiler gives with the C libraries only through the fixes of
  the libraries (`Mod`, #1197; an agreement or baseline source has no fixed
  issue that could declare them), 4 of question Q-E (the `print-pow-*-cf` cells;
  design.md of `type-system-rework`, findings of task 2.4).
  Decide per group whether a test can declare the original's value or the
  cells stay out.
- [x] **A number with a point whose whole part is 8388608 or more is "Numeric
  Over Flow"** done (2026-12-02, change `point-literal-overflow`; #1239,
  user decision 2026-11-29, rounds/tree "seven open points", point 3, and
  the decisions of 2026-12-02 on #1239): a number with a point or an
  exponent whose whole part or fraction the original cannot read exactly
  (8388608 or more, a Long that carries, a fraction of more than 9 digits)
  is the nearest Float of its digits (`fetchnum`, `fetchpoint2`,
  `exprarith_dec_ffp`); "Numeric Over Flow" only above the largest Float.
  Tests `compiler-point-literal-overflow` with `-min`, `-limit`, `-exp`,
  `-frac` and `-wrap` (`fixed-orig = 1239`).
- [ ] **A 48.16 product of two Quicks without q48mul** (user decisions
  2026-11-26, "expr-tree-5 4.3: budgets, the compare bug, the narrow
  product", "the Word fast path q*w", "Speed review of P+: the candidates
  and the rest" and "Quick rounding: down stays; the 48.16 cut in the
  final direction (E)"): a product of two Quick values at the top under a
  wanted Long (`r=q*p`), and `q*p+l`, `l+q*p`, `q*p-l` there, call
  compilerlib's `qqmult` (the exact product rounded down); a product of
  two Quick values elsewhere in 48.16 (a comparison, a deeper chain,
  `l-q*p`, the low 32 bits under a wanted Quick) still calls `q48mul` or
  `q48mulf` (about 500 cycles). Its values must stay those of
  `exprarith_q48` and `exprarith_q48_down`
  (`tests/blitz2/expr-q48-paths.test.bas`).
- [ ] **Check the other memory-corrupting tests in `tests/bug-orig/libs`
  for the shared-session effect** (user decision 2026-12-03, round
  literals): `tests/bug-orig/libs/tests.toml`
  runs the cells `port,cd` and `orig195,cd` in one emulator session, so the
  second cell starts in the memory the first one damaged; the reason texts
  that blamed the compiler or the code layout for a differing end were
  not supported (isolated, every run of `animlib-no-delta`,
  `animlib-single-delta` and `gtlib-getoptions` returned). Those three
  now set `isolate = ["libs=cd"]` and have no `[ends]` table. Open: go
  through the other tests of the directory whose original corrupts memory
  (a `[ends]` table with `abnormal = ["any"]`, a `!= ok` behind it, a
  reason text about layout or compiler) and decide per test whether its
  cells need a session of their own and whether the alternative ends can
  go. The `shapeslib-anim-delta-bounds-*` tests are reworked in their own
  change; `rigtmenulib-createmenustrip-unchecked` looks for another way.
- [ ] **Programs not judged in a mixed configuration** (user decision
  2026-11-26, "Exclude, with reason (Recommended)"): `corpus_runerr_originals`
  does not judge t01_int in `port` (the CD's library without the fix of
  #200 and the compiler with the fix of #1216 give an output that neither
  `t01_int.orig.out` nor `t01_int.fixed-200.out` describes; the expect
  forms allow one fix per program), an entry of `CORPUS_UNJUDGED` in
  `tests/corpus/CMakeLists.txt` (tests/README.md, "Corpus"). If more such
  combinations appear, decide whether the expect forms should describe
  them (e.g. an expected file per configuration or a file for two fixes)
  instead of more entries.
- [ ] **Site: examples and screenshots in the library documentation**
  (user request 2026-11-26, step 2 of "fixed library bugs per library,
  cross-links"; rounds/tree/decisions.md): enrich the pages of the
  command reference (`site/data/libintros/`, `site/data/cmddesc/`) with
  Blitz Basic examples and screenshots where they help the reader. Step 1
  (one page of fixed bugs per library, links both ways generated from
  `site/data/fixoverview.yaml`) is done. Each example needs its entry in
  `tests/site-examples/examples.txt` (site/README.md, "Blitz Basic
  examples").

- [ ] **A test of #1204 with the scripted debugger module**: the row
  of #1204 in `docs/blitz2/deviations.md` says the test model cannot
  drive direct mode; `defaultdbug = "@SCRIPTDBUG@"` (tests/README.md,
  "Direct-mode lines") now can. Add the test and correct the row.

- [x] **The coverage build's stack at 32 KB** done (2026-12-09, #1307):
  the `amiga-cov` compilers need about 30 % more stack than the normal
  build; the coverage configuration only has a `COMPILERSTACK` of 42 KB
  (`programs/blitz2/src/main.c`), measured against expr-stack and
  expr-limits.

## 3 Only once §1 is done

- [x] **C23** done (2026-10-29): `gnu23` instead of `gnu11` on both
  sides, `static_assert` instead of `_Static_assert`, `constexpr` for
  the constant scalars (`static const` with a fixed value, constant
  local lengths). The `#define` constants stay (mostly mirrors of `equ`,
  used in `#if` and asm strings); the `enum`s are real enumerations.
  All 4732 hunk files of the build byte-identical, `ctest --preset all`
  green.
- [x] **Comparison with blitz2 2.10** done (2026-10-29): version 210,
  the `/` test (#2 fixed), the `Select` templates as Devpac encodes them;
  the compiler's output is compared with `BLITZ2/BLITZ2` of the CD
  (corpus, `corpus_cd`, `ted_ab`; `tests/data/blitz2-cd.tsv`
  regenerated), the bug-orig tests keep the 1.95 build; new corpus test
  `t14_select` (`docs/v2.10/README.md` §4). TED, acidlibs and deflibs on
  the CD are the ported state. With this the port is complete: original
  bugs may now be fixed (`CLAUDE.md`, "Original bugs are fixed deliberately"); the
  basis are the issues with the label `bug-orig`.
- [ ] **blitz2 and TED on the shared `.xtra` code** (`shared/xtra/`,
  2026-10-30, reworked the same day; `docs/formats.md` §1.4, §7): an
  intended deviation of blitz2's binary, checked functionally. TED (or
  blitz2's `loadxtra_c`) reads the source and `NAME.xtra`
  (`xtra_companion_name`) into memory, `xtra_load` (the type from
  `xtra_detect`); the caller keeps the `.xtra` buffer and the source
  header (`x->hdr` bytes) while it uses the views. `loadxtra_c` then
  copies into the gadgets (`icon` → `optreqga9`, `sw[]` →
  `optreqga10–16`/`optreq2ga1–7`, `buf[]` → `optreqsg1–6`, residents
  (`xtra_get_text`) → `resbuff` with `seg = 0`, exe path/name → `xpathname`,
  CLI argument → `argreqla8`, the maxima (iterator) →
  `findlibnoerr`/`LIBMAX_COUNT`, vers 0 → `xtra_apply_vers0`; keep the
  `ezerr` `BUG(orig)`); `savextra_c` the other way round
  (`xtra_set_text` on the gadgets' buffers, `res_ptr[i] =
  resbuff[i].seg`, `xtra_set_maxima`, `xtra_write_blitz2` into a buffer
  of `xtra_blitz2_size` bytes, one `Write`). `struct xtra` is 300 bytes
  on the m68k: it need not be a global of blitz2 (64 KB `-fbaserel`
  data), a local or allocated one will do. Open: blitz2's loader accepts
  short files, other sizes and vers > 1, which `xtra_load` refuses – a
  lenient mode in the core or a fallback; an `XTRA_DIR` like
  `FILEREQ_DIR`. TED 1.1 only calls blitz2's callbacks; with BB22 or
  `.ab3` sources it would take the cursor from the loaded header and
  keep the header bytes for saving (`xtra_write_ab3` updates them).
  `xtra convert` drops maxima between AB3 object names and library
  numbers (needs the libraries' object names).

## 4 The libraries of Red When Excited

Decision of 2026-10-29: the library sources RWE released in September
1999 (`archive/aminet/amibl2src/rwelibsrc/`, from `RWELibSourc.lha`;
origin and license: `archive/README.md`) are ported – as libraries of
their own for `blitz2:userlibs/<dir>/` (works since #2), next to the 2.10
state; `acidlibs`/`deflibs` stay byte-identical. About 45 libraries
(Reflective Images, Leading Edge Software, RWE and a few others), many in
several versions.

1. [x] **Inventory** done (2026-10-29): `docs/rwelibs/README.md` –
   about 50 libraries, 22 with a source version whose declarations
   equal a binary, about 25 only as source; `ROBNORTHFAST` not ported
   (license). Was: per library the source files and
   versions, author, library number, tokens; the matching binaries of the
   CD (`EXTRAS/BLITZLIBS/RILIBS`, `BSS2/REDBLITZLIBS`, `…/OTHERLIBS`,
   `docs/v2.10/libs.md` §3) and from that the version that is the
   reference; number clashes with acidlibs/deflibs.
   AmiBlitz3 (SourceForge `amiblitz3`, git of the SVN) helps (checked
   2026-10-29): `Sourcecodes/Includes/System/sorted_libnums.ab3` names
   number and often author of every RI/RWE library (e.g. `#Risortlib`
   = 13, `#RILVCallHook` = 27; clashes noted there, e.g. 35, 56, 74);
   `BlitzLibs/UserLibs/userlibs/` has 32 RI/RWE binaries, never changed
   in its history (all from commit `8a56975`, 2012), 27 of them
   byte-identical to `BSS2/REDBLITZLIBS/LIBRARIES/USERLIBS/` (and
   others) of the CD; only in AmiBlitz3: RIAmosFuncLib, RIDisAsm,
   RILESDEBUGLib, RILVCallHook, Rimisclib. `Docs/UserLibs/RI*.guide`
   (30 manuals) and `Docs/UserLibs/Examples/RI*` (example programs) for
   the behaviour and the tests. No library sources of RI/RWE in its
   history.
2. [x] **Tokens** (done with 5, token lists from library files): 23 of the 123 sources use tokens the list of blitz2 1.95
   (`tests/data/ted-tokens.txt`) does not know – the token list for
   reading them (`tedsrc detok`, a readable `rwelibsrc` like `bblibsrc`). The
   token tables are in the binaries (CD, for the five others AmiBlitz3);
   AmiBlitz3's `BlitzLibs/tokenlist.txt` (`NAME.obj(NUM):INDEX token`)
   lists them as well, for comparison.
3. [x] **Reference** (done: the reference build `rwe_refbuild`, 5.5): how the libraries were built from the Blitz sources
   (`libmacs.bb`, `!libheader`), and whether a reference build is
   possible here; otherwise the CD binaries.
4. [x] **Port** (done 2026-10-30: all libraries of `RWE_LIBS` are C, 5.5) per library to C (`cmake/BlitzLibrary.cmake`), with the
   checks of the acidlibs (`blitzlib check`, declarations, `refcheck asm`,
   emulator tests); output `build/<preset>/blitz2/userlibs/…`.
5. [ ] **Library variants and token lists from library files** (decision
   of 2026-10-29). Library numbers clash between libraries of different
   authors (7: RI `ArraysLib` and Oliver Michel's `OM3D`; 195 and 48
   in the history of blitz_ptplayer), so the libraries are built in
   variants, and the tokens of a source come from the library files it
   was written for, not from one fixed list:
   1. [x] **Token list from library files** done (2026-10-29):
      `bbsrc tokens` (logic `tools/lib/blitztokens`) makes the list
      as blitz2 builds it for the editor. The BASIC keywords and
      assembler mnemonics are not in library format: blitz2 keeps them
      as a linked list of nodes (`blitz2.s` 283 `tokens`, next.l num.w
      name help) in its own file; the tool finds the node of token 1
      `NEWTYPE` and follows the relocated `next` longs. Then the
      libraries in the compiler's order (`loadlibs`: acidlibs, deflibs,
      userlibs) numbered like `fixlibs` (user library libnum*128+1,
      system library from libnum, every entry counts, a nullsub has no
      token). Equal to `tests/data/ted-tokens.txt` (1821 tokens, the
      same order, so also the same choice for a name defined twice) for
      the CD's 2.10 compiler, the reference build of `blitz2.s` 1.95 and
      the port, each with the CD's acidlibs/deflibs, and for the port
      with the libraries built here (ctest `tokens_cd`, `tokens_port`,
      `tokens_broken`; unit test `blitztokens`).
   2. [x] **`tedsrc tok`/`tedsrc detok` with library files** done
      (2026-10-29): besides `TOKENS` (a list file, as before) the form
      `--blitz2 BLITZ2 [--lib LIB]...` makes the list from the files
      (`programs/ted/tests/host/tokref.c` on `tools/lib/blitztokens`);
      `bbsrc tokens` exports it as a list file for both. The
      readable `rwelibsrc` from the files of its variant: done
      (2026-10-30): `blitz2`, the variant's acidlibs/deflibs and all
      RWE userlibs built here (for rievallib its own variant), no CD
      binaries (the USES field of `RWE_LIBS` is gone); all 52 files
      identical to those read with the CD binaries.
   3. [x] **Numbers only through `libnums.h`** done (2026-10-29):
      `debuglib.c` writes its four tokens in inline assembler with
      `BL_ASMTOK(LIB_inputoutputlib, 4)`/`(LIB_printlib, 1)`
      (`blitzlib.h`); the numbers libraries gave literally or defined
      themselves are at the end of `libnums.h`: `LIB_fadelib_header`
      (157; `#fadelib` of libnums.bb is 102 and used by no library),
      `LIB_polylib` (121, `#chunkylib` in its source), and of deflibs
      `LIB_colorwheellib` (219), `LIB_mathtransoslib` (225),
      `LIB_xprzmodemlib` (2); all 994 results byte-identical. No other
      literal or local number in the libraries (`BLITZ_LIBHEADER`,
      `BLITZ_LIBS`, tokens of ALibJsr/BLibJsr all through `LIB_xxx`
      of `libnums.h`).
   4. [x] **Variant build** done (2026-10-29): `libs/variants/NAME/`
      with its own `libnums.h` (it may include another one and change
      single numbers); `libs/variants/bb2-2.10` (the former
      `libs/include/libnums.h`) is the default variant
      (`BLITZ_DEFAULT_VARIANT`), built to `blitz2/`; `acidlibs_build`/
      `deflibs_build` build the same sources with the variant's
      directory first in the include path (`blitz_library … VARIANT`,
      `blitzlib.h` includes `<libnums.h>`), the other variants to
      `build/<preset>/variants/NAME/acidlibs`, `deflibs`. The default
      build is byte-identical. Check in the build: `blitzlib numbers` in the
      join (no number twice in acidlibs, in deflibs with acidlibs),
      tests `biglib_check_clash` (must fail) and the unit test.
      Test variants (`libs/tests/variants/`): `selftest-same`
      (byte-identical to bb2-2.10), `selftest-renumbered` (fadelib 157→3, inputoutputlib
      164→4: the tokens move, debuglib's call of inputoutputlib with
      them; `variant_selftest_renumbered`). Userlibs of a variant: done with 4.5.5
      (`RWE_OWN_VARIANTS`). Further switches besides the numbers: none
      needed (decision 2026-10-30), added only when a library needs one.
   5. [ ] **First users**: variant `rwe-1999`, userlib build
      `libs/userlibs/rwe/` with the list `RWE_LIBS`, target `rwelibsrc`.
      Stage A done (2026-10-29): the 15 libraries with a byte-identical
      reference build are real C (decision 2026-10-29: declarations equal
      to the CD binary, behaviour compared with it in Amiberry,
      `libs/tests/rwe/NAME.c`, 22 test cases of `libs_emulator`; notes per
      library in `docs/rwelibs/port/`). Stage B with a binary as the
      reference: AMOS functions (the AmiBlitz3 SVN binary), Sound,
      StoneCracker and FNS (BSS2) done (2026-10-29); the reference build
      of the sources is part of the tests (`rwe_refbuild`, REFERENCE
      `refbuild`). The stage B/C libraries whose reference is the source
      (§3.2) are in `RWE_LIBS` (2026-10-29): 13 with REFERENCE
      `refbuild`, all compile in `rwe_refbuild` (BB22 sources through
      `tools/bb22`); Anim with the BSS2 binary (its source does not
      compile); LES debug not yet (`Font.bin` is missing). C ports done
      (2026-10-30), CIA tracker and ptlib (`ritrackerlib`, 58, ptlib6)
      included (the Protracker 2.3A play routine, released as "Public
      Domain"; decision 2026-10-30, `archive/README.md`). LES debug
      (`Font.bin` cut from AmiBlitz3's binary), Eval (121, variant
      `rwe-1999-eval`, polylib at 87) and stage D (§3.3, 16 libraries
      without a binary, REFERENCE `refbuild`) ported (2026-10-30): all
      52 libraries of `RWE_LIBS` are C (`docs/rwelibs/README.md` 3.1
      "Ported"); then risoundlib2 (Sound with AHI, variant `rwe-1999-ahi`
      instead of risoundlib, 2026-10-30): 53. Every `BUG(orig)` of the
      RWE libraries has its GitHub issue (#344–#922, risoundlib2's #924–#934,
      2026-10-30; the numbers in the code, port notes and tests). **Reference build in the build** done (2026-10-29,
      `libs/userlibs/rwe/refbuild.cmake`): residents by `tools/blitzres`
      from the NDK (contents equal to blitz2's, `rwe_residents_cd`),
      staging (target `rwe_refstage`; `INCDIR` neutralised on the bytes
      by `bbsrc comment`, `LIBNUMS.BB` with the numbers of `libnums.h`),
      ctest `rwe_refbuild` (`corpusrun cd` `source=`, Amiberry, fixture) to
      `build/<preset>/libs/userlibs/rwe/ref/NAME.obj`; stage A byte for
      byte equal to its binaries (`rwe_refbuild_NAME`). For the
      libraries whose reference is the source (§3.2 "Source", §3.3):
      REFERENCE `refbuild` in `RWE_LIBS`. `AHI.res` of risoundlib2
      done (2026-10-30): constants only, from the AHI SDK of the
      toolchain (`rwe_residents_cd`). Open: the further includes of the
      sources not yet buildable (`docs/rwelibs/README.md` §3.1). The RWE userlibs (their numbers: AmiBlitz3's
      libnums, the matching binaries, `#riarrayslib` = 7 from
      `defaultdbug50.bb2`; `docs/rwelibs/README.md` §3.1). ptlib is
      ported after all (decision 2026-10-30, `archive/README.md`); no
      replacement around Frank Wille's ptplayer (decision 2026-10-29).

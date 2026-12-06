# Tasks

No result changes in this change (CLAUDE.md rule 3): every executable
the compilers write, every file TED writes, `acidlibs`, `deflibs` and
every library file stay byte-identical; the programs change, and each
group's commits name the programs that change. Every task's check
includes a clean rebuild without warnings and `ctest --preset host`;
"prev identical" means `cmake --preset amiga -DBLITZ2_PREV=<commit
before the group>` and `ctest -R 'prev|corpus|compiler_|ab3_cli|site_examples|ted_ab'`
with no difference and no `PREV_INTENDED`. Groups depend on each other
in order; the tasks inside a group in the order given. Start after
#1267, #1268 and #1270 are merged (design.md D14) and after the user's
answers to Q1, Q3-Q7 of design.md.

## 1. The a4 area (design D2)

- [x] 1.1 With the report `tasks/baserel-data-analysis.md` of the decisions repository: apply the option of D2 the planning record names ((A): `const` for the data never written, large zero buffers to the heap at the session start or to `__far` bss, the initialised writable images left; (B): the compiler's sources without `-fbaserel`, with `-ffixed-a4`), until the a4 areas of `blitz2` and `ted` (and of `blitz2-ab3` and `ted` if Q7 (b)) together are at least 4 KB below 65,534 bytes. A build check after the links of `blitz2`, `ted` and `blitz2-ab3` (CMake reading the maps' `__edata`/bss end or `hunkcheck`, rule 6) fails when the sum exceeds that limit; a test with broken input (a map with a larger data size) fails it. TED's `checkdata.tsv` entries of symbols that moved to the heap are adjusted and named. Verify: prev identical; the check's broken-input test; the a4 sums and the programs' sizes (`m68k-amigaos-size`) before and after in the commit message.

## 2. The compiler as a static library (design D1, D3)

- [ ] 2.1 `blitz2_core` becomes a STATIC library built with the toolchain's `gcc-ar` (LTO members), linked by `blitz2` and `blitz2-ab3` with `--whole-archive`; the program-level parts of `main.c` (`main`, the stack switch, `blitz2main`) move to a program file of `blitz2`, the stack switch into the library as `b2_runonstack` (D5); `begin()` is split into `b2_start` (up to the editor's load) and `b2_end` (after its main loop) with the editor's load between them still in `blitz2`. `checklink-ks13`, `checkcore` and the keyword check stay on the programs. Verify: prev identical; `blitz2_checkcore_broken`, `blitz2_checklink_broken_*`, `blitz2_keywords_broken` pass; `ab3_cli` passes.
- [ ] 2.2 `b2api.h` (the calls of D1) and `b2host.h` (the 17 services and their data as C functions); the compiler's `ed_*` call sites call `b2host.h`; the `comdata` binding (today's `ed_*` wrappers with `callregs`, `REGSTUB(menu/loadxtra/savextra)`, the markers) moves into one host file of `blitz2` and `blitz2-ab3`; the 20 symbols of design "Context" renamed or shared (D4). Doxygen comments on both headers (`docs/development.md`, "Function comments"). Verify: prev identical; `ted_ab` (Cc, Pc) and `ted_ab_originals` pass unchanged (C5 and Rc still exist here); `ctest --preset all`, `bug-orig`, `originals` with a clean rebuild (D-026, the group's batch).

## 3. Headless hosts and the port cells (design D8, D10)

- [ ] 3.1 `shared/edstub/` split into the services (an implementation of `b2host.h` without a screen) and the `comdata` binding (`start.c`, the table: kept for `tedstub` and the original compilers); `ab3cli`'s `main.c`/`hooks.c` become the driver of a command-line run, linked into `blitz2-ab3` with the services; `PROGDIR:ab3cli` and the target `ab3cli` go. Verify: `ab3_cli`, `ab3_cli_prev` identical, the `tests/ab3` model cells and `ab3_*` pass; `blitz2-ab3 -h` and the usage tests of `ab3-compat/command-line` pass.
- [ ] 3.2 New program `blitz2-compiler` (`programs/blitz2/`): library + `ext_bb2.c` + the services + the driver of 3.1, the command line of Q4 (spec `compiler/command-line-compiler`); no `defaultdbug` load. Tests in `tests/blitz2/` or a CMake test group of their own (label `emulator`): each scenario of the spec, among them a source compiled with `blitz2-compiler` and with CREATE EXECUTABLE through `tedstub-c` (byte-identical), an error (rc 10), a warning (rc 5), `-mode` refused (rc 20), `-r`. Verify: the new tests pass; each has a twin with broken input where the spec names an error (development.md "Checks in the build"); `checklink-ks13` on the new program.
- [ ] 3.3 `tedstub.c` split into the job logic and two bindings; new test-only program `tedstub-c` (library + `ext_bb2.c` + job logic as direct host) in `tests/corpus/amiga/`; the runners (`cmake/basic-test-model.cmake`, `cmake/prev.cmake`, the corpus runner `corpusrun`, `libs_emulator`, the site examples) start `tedstub-c JOBLIST` for the port's cells and keep `blitz2` + `tedstub` for the original compilers; the form chosen by what the compiler directory holds (D10), so that prev (old form) and current (new form) are compared. `progress=off` accepted without effect (named in `tedstub`'s header). Verify: prev identical over every port cell (corpus 339 registrations, `bug_orig`, `blitz2_*`, `libs_emulator`, site examples, `compiler_prev`, `corpus_cd_prev`); `originals` cells unchanged; the runner's host tests cover both forms; `tests/README.md` ("The prev build", "Corpus", the BASIC test model's cells) updated; `ctest --preset all`, `bug-orig`, `originals` with a clean rebuild.

## 4. TED with the compiler, the launcher, comdata removed (design D4-D7, D9, D10)

- [ ] 4.1 `ted` links the library (LTO, libnix13 startup, `-fbaserel`, `checklink-ks13` in place of TED's `checklink.cmake` and the start layout checks of `hunkcheck start`); TED's `glue_start.c`, `outside`, the `comdata` table and its register adaptors go, its services are the `b2host.h` implementation; TED's COMPILER menu, `loadxtra`/`savextra` and `tokone` call `b2api.h`; the start in the original order (D4) with `blitz2main` and `b2_runonstack` (D5). The `blitz2` of this task is still the compiler program with its `comdata` host until 4.2. `refcheck labels` and `refcheck data` (`ted_sym`) run on the new `ted`. Verify: TED host tests; `ted_ab` Cc against Pc identical (Pc: the prev build's `blitz2` + `ted`); the direct-mode tests of #1268/#1270, the STOP/PANIC jobs and the TED bug-orig tests pass.
- [ ] 4.2 The launcher `blitz2` (D6, D7): no libnix, `LoadSeg` of `Blitz2:ted` or `Blitz2:blitz2-compiler`, call in its own process with the CLI registers, `UnLoadSeg`, its return code; a size limit and `hunkcheck` in the build with broken-input tests. The compiler program `blitz2` of 4.1 and the library's `comdata` host go. Emulator tests (label `emulator`) for each scenario of `editor/program-start`: CLI start with a file on the A500 (1.3) and the A1200 (3.1), Workbench start with a project icon on both, the return code, `Blitz2:ted` missing (rc 20), the stack from the icon, a compiler command line. Verify: the new tests pass with their broken twins (an `ted` missing, a wrong stack); `teddrive`, `memdrv` and the release start scripts run unchanged.
- [ ] 4.3 `ted_ab`: C5 and Rc removed from `tedab` (combinations, pairs, `exe_info`, lint), pairs `R5-Cc` and `Cc-Pc`; the five `@fixed-orig` lines rewritten as design D10 says; `PREV_INTENDED` keeps `ted_ab:CASE[:Cc-Pc]`. TED bug-orig tests: `bug_orig_ID_originals` and the `Cc` form as Q6 decides; the 22 scripts that start `blitz2:ted` alone start `blitz2:blitz2`, their allocation sizes checked, their `ID.orig` recorded again from R5 where the observation changes (`bug-orig-record`, CD). Verify: `ted_ab_lint` and its lint tests (`ted_ab_lint_fixed`, `..._wrong`), `test_tedab`, `bug_orig_ted_lint` pass; `ted_ab`, `ted_ab_originals` and every TED bug-orig test pass; the re-recorded `ID.orig` files listed in the commit message with the reason.
- [ ] 4.4 If Q7 (b): `ted-ab3` (TED's objects + library + `ab3*.c`), run by `blitz2-ab3` without `-s` as the launcher runs `ted`. If Q7 (a): the requirement of `ab3-compat/command-line` removed by a delta added to this change. Verify: (b) an emulator test that `blitz2-ab3` without arguments opens the editor and compiles an `.ab3` source from it; (a) `openspec validate compiler-static-library --strict`.
- [ ] 4.5 Documentation of the group: `docs/architecture.md` (a section on the port's structure: three programs, the library, `b2api.h`/`b2host.h`; sections 2-3 kept as the original's, marked so), `docs/ted/comdata.md` (the original interface, used by `tedstub` only), `docs/structure.md`, `README.md` (the programs built), `tests/README.md` ("TED A/B", "bug-orig tests of TED", the launcher tests), `docs/blitz2/deviations.md` if a start detail differs from 2.10 (TED alone). Verify: `check-readme` and the docs checks of the build pass; `ctest --preset all`, `bug-orig`, `originals` with a clean rebuild.

## 5. Integration

- [ ] 5.1 After groups 1-4: clean rebuild without warnings; `ctest --preset all`, `bug-orig`, `originals` with the prev build of the commit before group 1 (no `PREV_INTENDED`); the memory measurement of acidlibs-on-demand task 6.1 (`memdrv`) if it exists, else the analysis' procedure by hand: free memory after start and load and after CREATE EXECUTABLE on the 1 MB A500, against the prev build, and the largest free block before `ted` is loaded (design D12). Verify: the logs' summaries and the memory figures (port, prev, original) in `openspec/changes/compiler-static-library/reports/integration.md`; a difference of more than 3 KB against prev goes to the coordinator.

## Workflow follow-up

- `testing/test-model` Purpose: remove "and with C5 in `originals`" when
  the change is archived (a Purpose is not changed by a delta).
- `acidlibs-on-demand`: D6 and tasks 4.1-4.3 updated to the direct call
  (`openspec-update-change`), before its group 4.
- `first-release`: tasks 2.2, 2.3, 2.6, 3.1, 5.3 and design D7 updated to
  the three programs and the answer to Q5.
- Sync the delta specs and archive the change after group 5.

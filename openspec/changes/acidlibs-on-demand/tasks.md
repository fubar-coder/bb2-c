# Tasks

Agents run the tests their task names, the tests of what they touch and
`ctest --preset host` (rule 5). Every task that changes the compiler is
checked against the prev build (`cmake --preset amiga -DBLITZ2_PREV=ON`,
`ctest -R prev`, the corpus and `compiler_prev`): no result may differ
and no `PREV_INTENDED` is set for a result; the programs `blitz2`,
`blitz2-ab3` and `ted` change and are named in the commit message.
The tasks follow option (a) of Q1, Q2, Q3 and Q4 (design.md, "Open
Questions"), the user's answers of 2026-12-05.
Implementation waits for the user's approval of the change (rounds
entry "Memory work in parallel", rule (1)).

## 1. Header walk, compaction and help lookup (pure C)

- [x] 1.1 A pure-C module in `programs/blitz2/src/` (no AmigaOS calls, compiled into `blitz2_core` and a host test): walk one library hunk with bounds checks as `fixlibs` does and return its code start; compact its header (every help text empty, name/0/0 padded to even; every header long that a `HUNK_RELOC32` entry inside the header marks and whose value lies below the code start mapped to its new place; refuse to compact when `initsub`, `finitsub` or a `!libfin` long points into the header without a relocation); find the help text of entry N in an uncompacted header (design D4, D5). Verify: new snitch test `programs/blitz2/tests/host/test_libhdr.cpp` on every library of the built `acidlibs`, `deflibs`, `compilerlib.big` and the RWE variants (same entries, names, forms, token count after compaction; every remapped offset at the same entry or name; every help lookup equal to the file's text; the counts of design "Context" reproduced) and broken inputs (a header past the hunk end, a relocation outside the hunk, a truncated reloc block: refused); also with `-DHOST_SANITIZE=ON`.
- [x] 1.2 A pure-C module for the reads of design D3 (a): given the copy in the library area, the applied relocations (code offsets), `outaddr`, `codeoff`, the copied range and a fallback reader, return the original bytes of a range. Verify: snitch test `test_libcode.cpp` on every `acidlibs` library: a simulated `uselib3a` copy (runtime error checking on and off, a library area that ends inside the library, a relocation series cut by `nomemleft`) read back at every even offset (1, 2, 4 and inline-length bytes) equals the file's bytes; with `-DHOST_SANITIZE=ON`.

## 2. One access path for library code (code still resident)

- [ ] 2.1 The record in front of every library structure (design D1: code pointer or file position, `codeoff`, group, allocation size), filled in by `linklibgroup` (also for `compilerlib`) and `loadalib`; one shared free function used by `freeblitzlibs` and `ab3libs.c` `ext_loaduserlibs`. Every code read of design "Context" through one access function with a file-relative offset; `codeoff` used for every code-offset computation, `maxinfo` only for the max-info block. The grep audit of design D2 in `openspec/changes/acidlibs-on-demand/reports/access-sites.md` (each site: header or code, converted or why not). No behaviour change: the code is still the resident copy. Verify: clean rebuild without warnings; `ctest --preset host`; the prev comparison (`ctest -R 'prev|corpus|compiler_'`, `ab3_cli_prev`) identical; `blitz2-ab3`'s `tests/ab3` cells pass.

## 3. Code read at compile time (acidlibs)

- [ ] 3.1 Loading (design D8): `acidlibs` and `deflibs` read one library at a time through one temporary buffer of the largest library's size; per library the header (as in the file, until group 4) in its own allocation with the record, the code and relocations resident for `LIBF_CONSTOK` libraries and for `deflibs`, file position and lengths for the rest of `acidlibs`; per group the file's size and date recorded (design D7). AB3 mode's groups keep their code resident. Out of memory at load: the library left out with the notice, as `loadlibgroup` does today (#369). Verify: prev comparison identical; a debug count (not committed) shows no `acidlibs` code resident except the three `LIBF_CONSTOK` libraries.
- [ ] 3.2 `uselib3a` reads the code and relocations at the first use in a pass into a temporary buffer, copies, relocates and scans `tokejsr`s from it as today, records the applied relocations, frees the buffer; later reads through the module of 1.2 (fallback: the file); the kept relocations freed at the next pass start, on RELOAD ALL LIBS and at the end (design D3 (a), D9). Verify: prev comparison identical (all of `ctest --preset all` that compiles: corpus, CD corpus, compiler tests, `ab3_cli`, site examples, `ted_ab`), also with "make smallest code" (an existing corpus pass or a compiler test with the option) and a compile that overflows the library area (a compiler test with small buffers: the "Not Enough Object Memory" requester as before).
- [ ] 3.3 The file per compile (design D7): opened at the first read of a compile, size and date checked, closed by the function that ends a compile on every path (normal end, `err`, the requester's cancel, STOP); direct mode and the help call open and close it themselves. Verify: prev comparison identical; the tests of 3.4.
- [ ] 3.4 Errors: file not openable, changed, short read through `err` at the current line with the texts of Q2 (a); out of memory through `nomemerr`. Extension tests in `tests/blitz2/` (`extension = N`, the issue opened by the coordinator; the original's behaviour declared as deviations of `compiler=orig195` where it applies): the file renamed after the start, replaced by one of another size, truncated; RELOAD ALL LIBS then compiles. The test form that changes the file between start and compile (a driver step of the test runner or a `teddrive` script with a CLI step) is chosen here and described in `tests/README.md`. Out of memory: a test with the memory-eater technique if the runner has one, else named as untested in `reports/access-sites.md`. Verify: the new tests pass; each fails when its error is disabled (a broken-input twin per check, development.md "Checks in the build").
- [ ] 3.5 Direct mode and the calculator after a compile: a `ted_ab` script (or a test of the model) that compiles and runs a program from the editor and then calls, in direct mode, a library command with inline code and one with a Blitz-mode variant. Verify: `ted_ab` Cc against Pc identical for the script; the script fails with a deliberately broken read (twin).

## 4. Help texts on demand

- [ ] 4.1 TED-C: one more entry in the comdata block of `'TEDm'` (the data long `helpcall`, 0 at start; the entry count grows by one), `help` (`programs/ted/src/mouse.c`) calls it for an empty help text when it is set and shows the result as a text from the list (design D6); `docs/ted/comdata.md`, `docs/architecture.md` 3.2. Verify: ted host tests (`test_services_core` and a new case for the call with a stub); `ted_ab` Cc against Pc identical; TED-C under the original blitz2 (`ted_ab_originals`, C5) unchanged.
- [ ] 4.2 blitz2: when the editor announces the entry, fill it in before `loadlibs` and compact the headers of `acidlibs` and `deflibs` with the module of 1.1 (not `LIBF_CONSTOK` libraries); the help call reads the library's header from the file, walks to the entry, copies the text (design D5, D6). The edstub announces the entry by default; an edstub option turns it off. Verify: prev comparison identical (the corpus and compiler tests now run with compacted headers); one compiler test run once with the option off; `ted_ab` 27-help identical Cc/Pc; `ted_ab_originals` R5-Rc of 27-help unchanged; host test of 1.1.
- [ ] 4.3 The help text that cannot be read (Q3 (a)): a `ted_ab` script that renames `acidlibs` after the start and presses Help on a library token: the title shows the name only, the editor goes on. Verify: the script passes for Cc; its twin with the file present shows the help text.

## 5. Documentation

- [ ] 5.1 `docs/blitz2/extensions.md` (the new errors, the help call), `docs/architecture.md` 3.1 (the token list: help texts empty under TED-C, layout unchanged), `docs/structure.md` (the new modules and `tests/memory/`), `tests/README.md` (the test form of 3.4, the memory test of 6.1). Verify: the docs checks of the build pass (`check-readme`, the test-registration checks).

## 6. Measurement

- [ ] 6.1 `tests/memory/`: `memdrv.c` from the analysis (decisions repository `tasks/memory-analysis.md`, end), built with the Amiga toolchain, a committed synthetic source like the analysis' (about 870 lines, 20 KB tokenised), and the registration: the port and the CD's original on the a500 machine with 512 KB chip + 512 KB slow (spec testing/memory-measurement), samples into `build/amiga/tests/memory/`, judged port against original after start and load and after CREATE EXECUTABLE; label `originals`, and `bug-port` with an issue while it fails (design D10). Verify: the test runs both columns; a deliberately broken expectation (the port's figure raised by a constant in a test-only twin) fails.
- [ ] 6.2 The measurement run on the merged groups 1-4 and the prev build: the report `openspec/changes/acidlibs-on-demand/reports/memory.md` (the table of the analysis repeated: after boot, started, started with source, lowest point, after CREATE EXECUTABLE, largest blocks; port, prev, original), the criterion met or by how many KB missed at each point, the figure X of Q1. Verify: the report names the commit, the command and the raw samples.
- [ ] 6.3 Timing (design D10): start and CREATE EXECUTABLE from the ADF in `DF0:` (real drive speed) and from the hard file, port and prev build, in emulated seconds; also one Help press on a library token from the floppy. Result in `reports/timing.md`; the time limits that `first-release`'s floppy tests need, for the coordinator. Verify: the report names the commands and the emulator settings (floppy speed, no warp, D-013).

## 7. Integration

- [ ] 7.1 After groups 1-6: clean rebuild without warnings, `ctest --preset all`, `bug-orig` and `originals` with the prev build of the commit before group 2 (D-026); `ted_ab_originals`. Verify: the logs' summaries in the coordinator's report; no result differs; the memory test's state (pass, or `bug-port` with the KB missing) named.

## Workflow follow-up

- Sync the delta specs to `openspec/specs/` and archive the change after
  the merge.
- The per-library rounds on the `acidlibs` growths start after 6.2
  (rounds entry "Memory work in parallel; the library rounds after it",
  rule (2)).

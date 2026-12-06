# Proposal

## Why

Today `blitz2` is the started program and loads the editor as
`blitz2:ted`; the two talk through the original's register interface
(`edstruct` one way, the `comdata` table of 17 editor services the
other, `main.c:485`, `docs/architecture.md` 2-3). The user decided on
2026-12-06 (decisions repository, `rounds/first-release/decisions.md`,
entry "2026-12-06 Architecture: compiler as a static library, three
programs, comdata removed"): the compiler becomes a static library;
TED links it (LTO) and calls it directly; `blitz2-compiler` is the
command-line compiler; `blitz2` is only a program that runs one of the
two ("nichts weiter als ein Executable, das ein Executable aufruft.
Keine Tricksereien."); the `comdata` interface is removed from the
port. The entry "2026-12-06 Architecture: plan first; the ted_ab cross
tests go" asks for this plan first (the user then decides the timing,
before or after 2.10-c1) and removes the crossed pairings of `ted_ab`
(C5, Rc) without replacement; the original compilers' cells keep
running through `tedstub`.

The goal stays parity with the user's experience of BB2 2.10 (entry
"2026-12-05 Parity means the user's experience, not the code's
organisation"); every executable the compilers write, every file TED
writes and every library file stay byte-identical (CLAUDE.md rule 3).

## What Changes

- The compiler's sources (`blitz2_core` today, an object library)
  become a static library with two C interfaces: the calls a host
  program makes (start and end of a compiler session, the ten items of
  the COMPILER menu, `.xtra` load and save, the token list, the help
  text of a token) and the editor services the host program provides
  (the 17 `comdata` services and their data, as C functions).
- **BREAKING (file roles)** `ted` becomes the started program: TED with
  the compiler linked in (LTO), one process as today, started from the
  CLI or the Workbench; it does what `blitz2` does at start today
  (stack, arguments, libraries, object buffers, `defaultdbug`).
- **BREAKING (file roles)** `blitz2` becomes a launcher of a few
  hundred bytes: it runs `Blitz2:ted` (or `Blitz2:blitz2-compiler` for a
  compiler command line) in its own process, passes the arguments on,
  waits for the program and returns its return code; Kickstart 1.3
  compatible, CLI and Workbench.
- The calls of a host take an opaque handle of the compiler (create,
  destroy; one instance at a time, the compiler's globals stay global)
  and the host program is the master: TED's `main` creates and ends the
  compiler, the editor is no longer called from inside the compiler's
  start (decisions repository, `rounds/first-release/decisions.md`,
  entry "2026-12-06 Compiler instances: handle API and TED as master
  now, context later"). Out of memory ends the compile cleanly and is
  returned as a status; TED shows its alert, the command-line compilers
  print the error (`decisions.md` D-040). The globals in the instance
  (#1277) and the rest of D-040 (#1278) come after 2.10-c1.
- New program `blitz2-compiler`: the command-line compiler (BB2 mode),
  the compiler library with the headless source loader that `ab3cli`
  has today; same command-line syntax as `blitz2-ab3` without `-mode`
  (open question Q4 of design.md).
- **BREAKING (interface)** `comdata`, `edstruct`, the register stubs of
  the callbacks, the markers `'TEDp'`/`'TEDm'` and the entry `outside`
  are removed from the port. TED-C no longer runs under the original
  `blitz2`, the port's compiler no longer under the original TED.
- `blitz2-ab3` absorbs `ab3cli` (one program; command line unchanged);
  its editor start depends on Q7 of design.md.
- Tests: the port cells that compile through `blitz2` + `tedstub`
  (corpus, bug-orig, `blitz2_*`, `libs_emulator`, site examples, the
  prev comparisons) move to `tedstub-c`, a test-only program of the
  library and `tedstub`'s job logic (job list and log unchanged); the
  original compilers' cells keep `tedstub` on the original interface.
  `ted_ab` loses C5 and Rc; its fixed pairs become `R5-Cc`. TED scripts
  that start `blitz2:ted` alone start the full program.
- The a4 data area: blitz2 (38,276 bytes data+bss) and ted (27,544)
  together exceed the 64 KB that `-fbaserel` reaches; a first step makes
  them fit (two options, chosen with the report
  `tasks/baserel-data-analysis.md` of the decisions repository).

Not in scope: any change of a result (executables, saved files,
libraries); the memory levers of the criterion (acidlibs-on-demand, the
library rounds, the single expression emitter); a `.library`; AB3 mode
in the release; the release packaging itself (`first-release` adapts
its tasks, design.md "Other changes"); help on demand (acidlibs-on-demand
group 4, redesigned there as a direct call).

## Capabilities

### New Capabilities
- `editor/program-start`: how BB2 is started: the launcher `blitz2`,
  TED as the program with the compiler, the start from CLI and
  Workbench on Kickstart 1.3 and later, arguments, stack, return code,
  the shell waiting for the editor.
- `compiler/command-line-compiler`: `blitz2-compiler`, compiling a BB2
  source from the shell: arguments, console messages, return codes.

### Modified Capabilities
- `compiler/compile-progress`: the progress call is a direct service of
  the editor, no marker; the requirement that TED-C keeps the original
  interface for the original compiler is removed.
- `compiler/literal-characters`: the comparison with the original
  compiler called from TED-C (C5) is removed.
- `testing/bug-orig`: the scenario of a TED original that crashes names
  the TED-C run instead of C5 (depends on Q6).

## Impact

- Code: `programs/blitz2/` (library, `main.c` split, the launcher, the
  new `blitz2-compiler`), `programs/ted/` (start, `glue*.c`, the
  services as C functions, `CMakeLists.txt`), `programs/ab3cli/`
  (merged into `blitz2-ab3`), `shared/edstub/` (stays for the original
  compilers' `tedstub`), `tests/corpus/amiga/` (`tedstub-c`),
  `tests/ted-ab/` (runner pairs, scripts), `tests/bug-orig/ted/`,
  `cmake/basic-test-model.cmake`, `cmake/prev.cmake`, the corpus runner.
- Results: none change (rule 3). The programs change: `blitz2` (launcher),
  `ted` (with the compiler), `blitz2-ab3`; new `blitz2-compiler`,
  `tedstub-c`; removed `ab3cli`.
- Docs: `docs/architecture.md` (the port's structure beside the
  original's), `docs/structure.md`, `docs/ted/comdata.md` (the original
  interface, used by `tedstub` only), `README.md`, `tests/README.md`.
- Other changes: `acidlibs-on-demand` (D6, tasks 4.1-4.3), `first-release`
  (three programs, ADF/LHA, start tests, ReadMe, task 5.3),
  `console-break-option`, `blitz-coverage`, `coverage-ted-libs`,
  `compiler-function-optimizer`, `buffer-access-annotations`; the fixes in
  progress #1267, #1268, #1270 (design.md "Other changes").
- Installation: `Blitz2:` only (Q7 (a) of first-release holds).

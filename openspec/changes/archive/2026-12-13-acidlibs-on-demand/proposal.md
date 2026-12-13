# Proposal

## Why

On a 1 MB A500 the port with `acidlibs` has 46 KB free after start and
cannot load a 20 KB source; the original BB2 2.10 has 254 KB free after
start and load and 141 KB after compiling (decisions repository,
`tasks/memory-analysis.md`). The largest item is `acidlibs`, which blitz2
reads whole (282.7 KB: headers 57.7, code 199.8, relocations 20.4; the
help texts of `acidlibs` and `deflibs` together 26.5 KB). The user decided
on 2026-12-05 (`rounds/first-release/decisions.md`, entry "2026-12-05
Memory: criterion, on-demand acidlibs, stack, help texts, 1.3 crash"):
the criterion is at least as much free memory as BB2 2.10 on a 1 MB A500
after start and load and after compiling; blitz2 keeps the `acidlibs`
headers resident and reads a used library's code and relocations at
compile time, "Ja, ohne Cache (Recommended)", the file format stays; help
texts are loaded on demand. The first release (`first-release`) needs
this work.

## What Changes

- At start blitz2 reads each library of `acidlibs` once and keeps only its
  header (the 48-byte structure, the token table, the max-info block) and
  where its code and relocations lie in the file. The code of the three
  libraries that constant evaluation runs in place (`LIBF_CONSTOK`,
  594 bytes) stays resident, as do `deflibs`' code (2 KB), the
  compiler's own `compilerlib`, the userlibs of `blitz2:userlibs/` and
  the four library files of AB3 mode.
- When a compile uses a library for the first time (`uselib3a`), blitz2
  reads its code and relocations from the file into a buffer that lives
  only while that library is copied into the program; the relocations it
  applied are kept until the next compile. Later reads of the library's
  code (the routine's first word in `tokecode`, the inline and Blitz-mode
  prefixes and inline code in `doajsr2`/`ajsruse`) go to the copy in the
  program buffer with the relocation undone, or to the file where nothing
  was copied. No cache between compiles (Q1 (a), design.md).
- The library file is opened at the first use in a compile and closed
  when the compile ends; a file that is missing, changed since the start
  (size or date), unreadable, or memory that runs out end the compile
  with an error at the line that used the library (texts: Q2 (a),
  design.md).
- blitz2 always keeps the headers of `acidlibs` and `deflibs` without
  their help texts (not the `LIBF_CONSTOK` libraries and not the ones the
  header module refuses). TED and the compiler are one program
  (`programs/blitz2/src/b2api.h`), so TED's Help key gets the text of a
  library token from a new function of that interface,
  `b2_helptext(h, token, buf, size)`, which reads it from the library
  file; there is no announcement between editor and compiler. A help text
  that cannot be read leaves the title with the name only (Q3 (a)). A
  test option of the headless editor (`shared/edstub`) turns the
  compaction off for one compiler test, so that the uncompacted path
  stays checked.
- Results stay byte-identical (rule 3): the executables, the files TED
  writes, `acidlibs`, `deflibs` and all library files; the programs
  `blitz2`, `blitz2-ab3` and `ted` change.
- The memory measurement of the analysis becomes repeatable: the
  measuring driver and a test source committed, run for the port and the
  original on the 1 MB A500; a report in this change states the free
  memory after start and load and after compiling against the criterion,
  and the compile time from floppy and from hard disk.

Not in scope: the compiler stack (an analyst determines its worst case;
decisions entry above, rule (3)), the Kickstart 1.3 crash at COMPILE &
RUN (another analyst, rule (4)), DEFAULTDBUG and the object buffers (stay
loaded at start, rule (4)), linking only the used routines (#1196), the
per-library rounds on the `acidlibs` growths (they wait for this change:
entry "2026-12-05 Memory work in parallel; the library rounds after it",
rule (2)), the online help `blitz2:help NNNN` (Right Amiga + HELP; not
shipped, first-release Q2), userlibs on demand, a change of the library
file format.

No original bug is fixed (rule 4 does not apply). The new compile errors
are behaviour the original does not have; their tests set
`extension = N` (an issue to be opened by the coordinator, D-008).

## Capabilities

### New Capabilities

- `compiler/library-loading`: what of the library files blitz2 keeps in
  memory, when it reads a library's code, how it handles the file
  (missing, changed, unreadable) and out of memory, and that the results
  do not depend on it.
- `editor/help-text`: where the help text of a token comes from when the
  Help key is pressed, the call of TED into the compiler
  (`b2_helptext`), and what is shown when the text cannot be read.
- `testing/memory-measurement`: the repeatable measurement of free memory
  and compile time on the 1 MB A500, port against original.

### Modified Capabilities

(none)

## Impact

- `programs/blitz2/src/`: `asmlibs.c` (`loadlibgroup`, `linklibgroup`,
  `uselib3a`, `tokecode`, `handlejsrs`, `uselib2`, `fixlibs`,
  `freeblitzlibs`, `freelibs`, `resetlibs`, `loadalib`), `libcall.c`
  (`doajsr2`, `ajsruse`, `sendmd`), `data.c` (`maxit`), `structs.h`,
  `asmlibs.h`, `main.c` (`begin`: the order of editor init
  and `loadlibs`), `compile.c` (the end of a compile), `ab3libs.c` (the
  freeing of userlibs through the shared function); a new pure-C module
  for the header walk, compaction and help lookup and one for the code
  reads (compiled into `blitz2_core` and the host tests).
- `programs/blitz2/src/b2api.h` and its implementation (`b2_helptext`),
  `programs/ted/src/mouse.c` (`help`), `shared/edstub/` (the test option
  that turns the compaction off).
- Tests: `programs/blitz2/tests/host/` (new snitch programs), new emulator
  tests in `tests/blitz2/` (extension tests), `tests/memory/` (driver,
  source, registration), `tests/README.md`.
- Docs: `docs/architecture.md` (1.2, 3.1), `docs/blitz2/extensions.md`, `docs/structure.md`.
- Overlaps with open changes: `asmlibs.c` is also edited by `ab3-mode-g5`
  (assembler tables) and `compiler-function-optimizer` (assembler label
  references) - other functions; `libcall.c` by `console-break-option`
  (`makelsub3`) - another function; `compile.c` by `blitz-coverage`,
  `compiler-function-optimizer`, `console-break-option`; `ab3libs.c` by
  `ab3-libs-variant` (the file list per set); `tests/README.md` by most
  open changes (own sections). No order needed (design.md, "Overlaps").
- `first-release`: its emulator tests run blitz2 from the ADF in `DF0:`;
  with this change a compile reads from the floppy (time limits of its
  scripts), and its memory task 4.3 measures after this change (design.md,
  "Relation to first-release").

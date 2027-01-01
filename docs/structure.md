# Structure of the repository

```
CMakeLists.txt, CMakePresets.json
archive/                     unchanged originals (sources, reference data),
                             see archive/README.md
cmake/m68k-amigaos.cmake     toolchain (the only one)
cmake/BlitzLibrary.cmake     blitz_library(), biglib_join()
cmake/warnings.cmake         own_warnings(): the warnings of the own targets
                             on top of their -Wall (-Wshadow)
cmake/release.cmake          the target release-packages (not ALL): the
                             work disk, the Extras disk and the LHA in
                             build/<preset>/release/ (docs/release.md)
cmake/release/               its steps: pack.cmake (staging, ADFs with
                             hdftool create, the LHA), dhandler-compile.cmake
                             (the test dhandler_bb2_compile), ReadMe.in, Install
                             (for the Installer), Install-Shell (AmigaDOS)
                             (the files of the packages; the icons are
                             made by tools/wbicon, icons/ the pixel grids
                             of those drawn for the port)
programs/blitz2/             the compiler library blitz2_core (src/: sections of
                             blitz2.s + glue; b2api.h, b2host.h: the boundary
                             to the programs), the launcher blitz2
                             (launcher/) and the command-line compiler
                             blitz2-compiler (src/clirun.c ...); pure C
                             without an AmigaOS call, with host tests
                             (tests/host/): libhdr.c (a library's header:
                             walk, compaction without the help texts),
                             libcode.c (the original bytes of the code a
                             compile copied, from the file), offlist.c
                             (the relocation offsets in blocks of 4-byte
                             entries), libent.c (a library's entry table:
                             the words read at a routine's start),
                             errscope.c (the open blocks and what the first
                             pass leaves behind about SetErr, and the places
                             of the Defers)
programs/ted/                the editor, linked with the compiler library into
                             the program ted (src/: Amiga part,
                             host.c: calls of b2host.h, src/compui/: the
                             COMPILER menu and the compiler's dialogs,
                             src/core/: OS-free core)
programs/defaultdbug/        the debugger module blitz2:defaultdbug (src/:
                             main.c the handlers and the window, src/core/:
                             OS-free core with host tests in tests/host/;
                             src/dbgmodel.h the window's text model the test
                             drivers read; docs/defaultdbug/README.md)
libs/include/                blitzlib.h & co. (conventions of the libraries)
libs/variants/               the variants of the libraries (NAME/libnums.h:
                             the library numbers; bb2-2.10 the default)
libs/userlibs/               userlibs of a variant (rwe/: Red When Excited,
                             variant rwe-1999; rievallib: rwe-1999-eval,
                             risoundlib2: rwe-1999-ahi; testlib/: the Blitz
                             test library, 81, with host tests of its logic)
libs/blitzlib.ld             linker script: one code hunk, header at offset 0
libs/acidlibs/               one C file per library
libs/deflibs/                one C file per AmigaOS library
libs/gosublib/               gosublib (library 64020): the checked Return and
                             Pop Gosub (#1439), the check of Next and Pop
                             For (#1440), embedded with compilerlib
libs/seterrlib/              seterrlib (library 64010): the registered SetErr
                             handlers (#1466) and Defers (#1477), embedded
                             with compilerlib
libs/compilerlib/            compilerlib (library 64030): routines of the
                             generated code no library set has (#1178),
                             embedded in blitz2 (asmlibs.c loadlibs) with
                             its unit table compilerlib.lunits (linked by
                             units)
libs/tests/                  libs_tests: the libraries against their
                             originals in the emulator (m68k, snitch);
                             variants/: the test variants, check.cmake;
                             unitlib/: the test library of the linking
                             by units (host tests only) and the library
                             of units_pcrel_broken
shared/filereq/              file requester of freqlib and TED (one source,
                             compiled by both with their own options)
shared/edstub/               a headless editor: the calls of b2host.h
                             without a screen, linked with the compiler
                             (direct: blitz2-compiler; with run.c, which
                             runs programs, tedstub-c), or the table
                             comdata, loaded by the original compilers as
                             blitz2:ted (tedstub)
shared/progrun/              what the hosts of the compiler that run a program
                             share (TED, tedstub-c): progrun.c, the program's
                             process, !PANIC! and the debug module;
                             directtrap.c, the trap of direct mode;
                             stopexc.c, the exec exception of the STOP
                             window; runglue.c, the start of the program and
                             the VBR
shared/cmdline/              the command line of blitz2-compiler and the job of
                             its run (C99, no libc)
shared/libunits/             the unit table of a library (NAME.lunits):
                             its format, reader and the placement of a
                             unit with its closure (C99, no libc;
                             compiled by blitz2 and the host tools)
shared/xtra/                 the companion settings of a source (.xtra)
                             as one structure: Blitz 2 .xtra, BB22
                             header, AmiBlitz3 embedded header (C99, no
                             libc; compiled by each user: blitz2-compiler,
                             the host tools)
Doxyfile                     the API reference (Doxygen, Pages workflow;
                             docs/development.md)
site/                        the website (Astro Starlight, site/README.md); data/
                             libraries/: the command tables of the
                             libraries (blitzlib cmdref, checked by the build)
shared/basictest/            the result file of the Blitz test library:
                             writer and reader of its entries, the CRC32
                             of its string values (C99, no libc, no
                             libgcc; writer and CRC32 compiled by the
                             test library, all by the host tools); the
                             macro text of the test drivers (macros.bas)
host/                        the host side: everything built with the
                             native compiler (tools, host tests), as
                             ExternalProject (build/<preset>/host)
programs/ted/fonts/          TED-C's screen fonts: the glyph sources of
                             $80-$FF (glyphs8.txt, glyphs6.txt) and
                             fonts.cmake (the build step with tedfont:
                             256-glyph fonts in the build directory)
programs/ted/tests/host/     host tests of the TED core (snitch)
programs/ted/tools/          host tools on the TED core: tedsrc/ (tok:
                             tokenize like TED, detok: source as TED
                             shows it, target bblibsrc; README.md)
programs/ted/tests/oracle/   TED oracle: original TED as a library (m68k)
examples/                    the example programs of the release (text,
                             tokenised by the build like TED saves them;
                             change first-release, design D12)
tests/data/                  generated test data (oracle hashes, token list,
                             CD reference of blitz2 2.10)
tests/ted-ab/                TED A/B: original TED against TED-C in the
                             emulator; amiga/: teddrive, teddrivetest,
                             tedprobe
                             scripts/: the tests (.drv), src/: sources,
                             runner/: tedab (host: the runs and the
                             screen dumps, runner/README.md); host/: tests
tests/debugger/              the debugger module in the emulator: TED with
                             defaultdbug driven by teddrive (session.cmake,
                             scripts/*.drv; tests/README.md, "The debugger")
tests/memory/                memory measurement: blitz2-c and the CD's
                             BB2 2.10 on the 1 MB A500 (memdrv.c,
                             memsrc.bas; tests/README.md, "The memory
                             test")
tests/release/               the checks of the release packages (label
                             release, preset release; tests/README.md,
                             "Release checks"); host/: the programs that
                             read the packages back and check the ReadMe
tests/examples/              the test of the examples: compiled and run on
                             the A1200 and the 1 MB A500, the output
                             against expect/ (tests/README.md,
                             "Examples"); showfile.bas prints what they
                             write, data/ their input
tests/corpus/                corpus: blitz2-c against blitz2 2.10 in the
                             emulator; amiga/: tedstub (blitz2:ted for
                             the original compilers), tedstub-c
                             (the port's compiler on the job
                             lists of the tests), reqtrap, reqclose, reqclosetest,
                             patchblocktest (patchblock.h: the patches of
                             reqtrap, teddrive, bug-orig inject and wbrun),
                             wbmode (the Workbench in another mode, also
                             on the graphics card), reqtraptest
                             (ctxwrite.h: handlers that make no DOS call in
                             the context of the requesting task)
                             tests*/: the test programs (plain text, .bas),
                             runner/: corpusrun (host: one pass, the CD
                             through a compiler; runner/README.md)
tools/                       host tools (overview: tools/README.md):
  lib/                       the logic as libraries: hunk (read the hunk
                             format), blitzlib (header, token table,
                             check rules), biglib (write/read BigLib),
                             blitztokens (the token list of compiler
                             and libraries),
                             hunkcheck (bytes in the first hunk, the
                             layout, hunks stored whole),
                             amiga_emulation (scripts in Amiberry),
                             vasmlisting (read vasm listings), sha256,
                             checklabels (labels of ted.s in the C code),
                             checkdata (data against the reference build),
                             asmcmp (assembler routines against originals),
                             bytepatch (a checked patch of bytes at an
                             offset of a file),
                             mktestdata (binary test data from a text
                             description: 8SVX, ILBM, modules),
                             bb22 (the BB22 source format of RWE, in
                             TED's format),
                             blitzres (residents: constants written,
                             contents read; NDK FD files and includes),
                             bblines (line edits of tokenised sources),
                             bbdetok (tokenised sources as text, TED's or
                             AmiBlitz's rules),
                             xtra (shared/xtra compiled for the host),
                             cmdline (shared/cmdline for the host),
                             basictest (shared/basictest for the host),
                             teststats (the @stat line of the emulator
                             sessions, statistics of JUnit files),
                             hdf (AmigaDOS hardfiles: RDB or raw
                             partition, OFS/FFS files read and written),
                             wbicon (Workbench icons: read, type, default
                             tool and tool types changed, an image drawn
                             as a pixel grid, written),
                             cmdref (the command table of a library file
                             as JSON, the website's command reference),
                             cli (cli.hpp: the command-line shell of the
                             tools on CLI11, cmake/CLI11.cmake),
                             tedfont (TED-C's screen fonts from the
                             glyph sources and TED's font files),
                             ffpref (the mathffp reference data: the
                             generator's text, the binary file), ffp
                             (the C FFP with the ROM mathffp's results),
                             libunits (the unit table of a library built
                             from C, with shared/libunits);
                             blitzlib also compares declarations
  NAME/                      the tools: main.cpp around lib/ (C++ on
                             CLI11: the subcommands in cmd_NAME.cpp),
                             README.md (usage, exit codes, callers):
  blitzlib/                  library files: join, extract, numbers,
                             check, compare, cmdref, units, unitmatch
  bbsrc/                     sources and tokens without TED: tokens,
                             detok, comment, bb22; also the target
                             archive_text (archive/sources/ as text)
  refcheck/                  the port against the originals: asm,
                             labels, data, listing-*
  hunkcheck/                 the hunks of a load file: start, layout,
                             stored
  results/                   results against expectations and the prev
                             build: match, prev, cd-update, cd-reference
  testinfo/                  test statistics and coverage: stats, map,
                             select
  blitzres/                  resident files: create, dump, source
  amiga_run/                 runs a script in Amiberry
  mktestdata/                binary test data from a text description
  bytepatch/                 a checked patch of bytes at an offset
  xtra/                      .xtra files: dump, check, convert
  hdftool/                   AmigaDOS hardfiles: info, list, cat, check,
                             edit; create (the release's floppy images)
  wbicon/                    Workbench icons: make, draw (the release's
                             icons), show
  tedfont/                   TED-C's screen fonts of 256 glyphs: build,
                             check
  ffpref/                    the mathffp reference data: convert; amiga/:
                             its generator ffpgen (m68k, the target
                             ffp-rom-reference, by hand)
  mathffplib/                the port's mathffp.library (m68k, a target of
                             the amiga preset): lib/ffp as an Amiga
                             shared library, loaded by every host
                             compile under volamos (--libs-dir)
  tests/                     tests of lib/ with inputs from memory
openspec/                    OpenSpec: specs/ (what is specified),
                             changes/ (planned and archived changes)
.claude/agents/              agent definitions for Claude Code; the
                             OpenSpec skills and commands
                             (.claude/skills/, .claude/commands/,
                             .agents/skills/) are
                             created locally by `openspec init` or
                             `openspec update` and are not in git
```

The libraries are compiled with the Blitz conventions
(`-ffixed-a3/a4/a5`: strings, locals and globals of the Blitz program;
freestanding; one hunk; optimised for size, `-Os`, except the
libraries of `ACIDLIBS_SPEED` in `libs/acidlibs/CMakeLists.txt`, built
with the profile `speed` of `blitz_library(OPTIMIZE ...)` in
`cmake/BlitzLibrary.cmake`), blitz2 and TED as normal programs with
`-fbaserel` (a4 = base of their global data). That is why
`libs/acidlibs` (freqlib) and `programs/ted` each compile the shared file
requester themselves; each side provides its own `filereq_env.h` for it.

Every target of the project's own code, C and C++, m68k and host, gets
the common warnings of `cmake/warnings.cmake` on top of its own `-Wall`:
`own_warnings(TARGET)` next to its `target_compile_options`, or
`${OWN_WARNINGS}` where the options are a list (`BLITZLIB_OPTIONS_AFTER`,
`EDSTUB_COMPILE_OPTIONS`) or a directory's (`tools/`). That is plain
`-Wshadow`; third-party code (snitch, CLI11) does not get it.

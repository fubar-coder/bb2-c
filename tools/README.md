# Host tools

The programs the build and the tests run on the host: they check, convert
and judge what the m68k build makes. Each tool has a README with its usage
(the help text, checked against the program by the build) and the place of
its logic.

| Tool | What it covers |
|---|---|
| [`blitzlib`](blitzlib/README.md) | Blitz Basic 2 library files and BigLib files (`acidlibs`, `deflibs`): join, extract, library numbers, checks of a library built from C, comparison with the original, the command table as JSON for the website |
| [`bbsrc`](bbsrc/README.md) | Blitz Basic 2 and AmiBlitz sources without TED: the token list of a compiler, detokenising, editing lines of a tokenised source, the BB22 format, tokenising as AmiBlitz3 does |
| [`blitzres`](blitzres/README.md) | resident files (`.res`): write one with constants, print one, its constants as Blitz source |
| [`xtra`](xtra/README.md) | the companion settings of a source: `.xtra` files, the editor header of BB22 sources, AmiBlitz3's embedded header (read, check, convert) |
| [`hunkcheck`](hunkcheck/README.md) | the hunks of an AmigaDOS load file the build made: bytes at offsets, layout, CODE/DATA stored whole |
| [`refcheck`](refcheck/README.md) | the port against the originals: the assembler routines of the acidlibs, the labels and data of TED, vasm listings of the reference builds |
| [`results`](results/README.md) | a result against its expectation or the previous build: test output against expect files, the library files against the `prev` build, the CD result table, the TED oracle data |
| [`testinfo`](testinfo/README.md) | records of test runs: statistics from JUnit files, coverage per test, the tests a change can affect |
| [`mktestdata`](mktestdata/README.md) | binary test data (8SVX, ILBM, modules, `.xtra`, fixed layouts) from a text description |
| [`bytepatch`](bytepatch/README.md) | a copy of a file with bytes replaced at an offset, only where the file holds the expected bytes (the original library the benchmark measures with one fix) |
| [`hdftool`](hdftool/README.md) | AmigaDOS hardfiles (RDB or raw partition, OFS/FFS): read, adapt and write floppy images; sets up the Workbench hardfiles from Amiga Forever, writes the release's ADFs |
| [`wbicon`](wbicon/README.md) | Workbench icons (`.info`): make one with the image of another icon or with an image drawn as a pixel grid, and a type, default tool and tool types (the release's icons), show one |
| [`tedfont`](tedfont/README.md) | TED-C's screen fonts of 256 glyphs: TED 1.1's font files and the glyph text sources joined, and the check of that build step |
| [`siteexamples`](siteexamples/README.md) | the Blitz Basic examples of the website: every fenced block has an entry in a manifest (run or compiled only, with the reason) and is written as a source for the emulator tests |
| [`testreg`](testreg/README.md) | the Blitz tests that judge themselves (`ID.test.bas`): their sources and run configurations checked at build time and registered as ctest tests, one per case and side |
| [`exprmatrix`](exprmatrix/README.md) | the expression matrix of blitz2: every cell (context, operator, operand kinds in order, value set) a keyed line of a generated Blitz source |
| [`exprtables`](exprtables/README.md) | readable tables of the type rules of an expression in blitz2 (operator, operand types, destination), the generated page `docs/blitz2/expression-type-tables.md` and its check in the build |
| [`toklist`](toklist/README.md) | the compiler's own token list (`programs/blitz2/src/toklist.h`): its BASIC keywords as the website's JSON `site/data/compiler/blitz2.json` and its check in blitz2's build step |
| [`ffpref`](ffpref/README.md) | the mathffp reference data: the text of the generator `ffpgen` (the ROM's `mathffp.library` in the emulator, results and condition codes) as the committed binary file `tests/data/ffp-rom-reference.bin`; made again only by hand (the target `ffp-rom-reference`); `ffpref check-library` runs the port's `mathffp.library` against it |
| [`amiga_run`](amiga_run/README.md) | an AmigaDOS script in Amiberry, without a window and isolated (front end of `lib/amiga_emulation`) |

Three tools live with the component they belong to:

| Tool | What it covers |
|---|---|
| [`tedsrc`](../programs/ted/tools/tedsrc/README.md) | a source through TED's C core on the host: tokenised or detokenised exactly as TED does it |
| [`tedab`](../tests/ted-ab/runner/README.md) | the TED A/B tests in Amiberry, their lint, and the screen dumps of `teddrive` |
| [`corpusrun`](../tests/corpus/runner/README.md) | the emulator passes of the compiler tests (corpus, bug-orig) and the run of the whole CD |

## Layout

* `TOOL/`: the program (`main.cpp` and the subcommands); the command line
  is CLI11 with the helpers of `lib/cli`.
* `lib/`: the logic, in C, one directory per topic; the tools and the
  tests link it.
* `tests/`: the host tests of the logic, with inputs from memory.

## Building

The tools are built with the host side: `cmake --build --preset amiga`
puts them in `build/amiga/host/tools/TOOL/`; `cmake --preset native`
builds only the host side, every tool a target of its own
(`docs/development.md`, "IDE").

## Command line

Every tool has subcommands (except `mktestdata`, `bytepatch` and `amiga_run`) and
`--help` on every level. Exit status: 0 success, 1 the check failed or
an error, 2 a wrong command line, 77 skipped (a missing input such as the
CD or Amiberry); a tool's README names the codes it adds.

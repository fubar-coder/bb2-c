# Documentation: analysis and translation

Findings from the analysis of the original sources (`blitz2.s`, `ted.s`,
libraries) and notes on the translation to C: surveys, reviews,
deviations from the original, conventions. This is where the reasons for
code comments like `BUG(orig)`, `DIFF`, `ted.s:NNN` or `blitz2.s:NNN`
are given.

## Index

For working with the repository:

| File | Content |
|---|---|
| [development.md](development.md) | IDE profiles (CLion and others), `.clangd`, the checks the build runs on its results |
| [testing.md](testing.md) | how the tests work, for people: the model, the suites, walkthroughs, glossary |
| [testing-old-form.md](testing-old-form.md) | the bug-orig tests that are not yet BASIC-model tests (`.expect`/`.orig`, `.drv`), by category, with what would let them move |
| [structure.md](structure.md) | the directory structure of the repository in full |
| [release.md](release.md) | the steps of a release: the work before it, the acceptance, the packages in a fresh clone, the smoke check, the tag and the GitHub release |
| [releases/](releases/) | the release notes of each release, one file per version (`2.10-c1.md`) |
| [blitz2/extensions.md](blitz2/extensions.md) | what `blitz2` accepts beyond Blitz Basic 2 |
| [blitz2/call-frames.md](blitz2/call-frames.md) | the frames of the main program, procedures and SetInt routines and the list of active Gosubs with runtime error checking, and the rule for A4 |
| [blitz2/for-loops.md](blitz2/for-loops.md) | the code of For, Next and Pop For and what a loop has on the stack |
| [blitz2/expression-types.md](blitz2/expression-types.md) | the type of an expression in `blitz2`: the original's type so far, the operand-only rules of the port, the exceptions of the destination, the conversions, the warnings |
| [blitz2/expression-type-tables.md](blitz2/expression-type-tables.md) | the type rules of an expression as tables, generated from the rules of the type system (`tools/exprtables`) |
| [external-bugs/](external-bugs/README.md) | bugs found in third-party tools (Doxygen, ...), with reproductions and what they mean here |
| [libs/variants.md](libs/variants.md) | variants of the libraries, userlibs of a variant, the reference build of the RWE sources |
| [libs/readable-sources.md](libs/readable-sources.md) | the library sources as TED shows them (`bblibsrc`, `tedsrc detok`, `bbsrc bb22`, `xtra`); other tokenised sources as text (`bbsrc detok`) |

Outside `docs/`: [../README.md](../README.md) (overview),
[../tests/README.md](../tests/README.md) (the test suites),
[../AMIGA-EMULATION-SETUP.md](../AMIGA-EMULATION-SETUP.md) (local setup of
the emulator tests),
[../tools/lib/amiga_emulation/README.md](../tools/lib/amiga_emulation/README.md)
(the emulation tool).

The analysis of the originals and the notes on the translation:

| Directory or file | Content |
|---|---|
| [architecture.md](architecture.md), [documentation.md](documentation.md), [formats.md](formats.md), [token-table.md](token-table.md) | the overall architecture, the documentation of the originals, file formats, the token table |
| [blitz2/](blitz2/) | compiler: surveys, reviews, conventions, changes, [deviations](blitz2/deviations.md) |
| [ted/](ted/) | editor: plans, deviations, conventions |
| [libs/](libs/) | libraries: deviations, declaration notes, conventions |
| [rwelibs/](rwelibs/README.md) | Red When Excited's libraries |
| [v2.10/](v2.10/README.md) | the CD's compiler 2.10 against 1.95 |

## Origin of the texts

**Taken over from the working repository bb2, state `ee6174b`
(28.10.2026), unchanged in content and translated to English line by
line.** Paths, commands and line references have since been adapted to
this repository: paths point to the files here, line references into
the C code (`file.c:NNN`) were determined anew by content, commands and
tools of bb2 are replaced by their counterparts here (e.g.
`tools/refcheck`, `blitzlib compare`, `tests/ted-ab/`, ctest names).
Line references into the originals (`blitz2.s:NNN`, `ted.s:NNN`, library
sources) are unchanged; the originals are the same files. The line
structure of the files is mostly that of bb2.

| here | bb2 |
|---|---|
| `architecture.md`, `documentation.md`, `formats.md`, `token-table.md` | `architektur.md`, `dokumentation.md`, `formate.md`, `token-tabelle.md` in the top-level directory |
| `blitz2/` | `blitz2-c/notes/`; `CONVENTIONS.md` from `blitz2-c/`, `bb2-readme.md` = `blitz2-c/README.md` |
| `ted/` | `ted-c/notes/`; `deviations.md` = `abweichungen.md`, `bb2-readme.md` = `ted-c/README.md` |
| `libs/` | `libs-c/notes/`; `deviations.md` = `abweichungen.md`, `bb2-readme.md` = `libs-c/README.md` |

Not taken over: the work orders (`*BRIEF*.md`), the detokenised library
sources (`libs-c/bb2src/*.bb`, from material without a clear licence;
the same files are generated locally by the build target `bblibsrc`, see
`libs/readable-sources.md`), the results of the corpus runs (`compilerlauf/`), token
dumps (`tokens/`), `toolchain.md` and `ci-exploration.md`.

Reading the texts:

* In `blitz2/` and `ted/`, paths like `src/…` or `tests/host/…` are
  relative to the component: `programs/blitz2/`, `programs/ted/`.
* Phase plans and logs (`ted/PLAN.md`, `ted/PHASE3-PLAN.md`,
  `ted/PHASE3-LOG.md`, `blitz2/PHASE-B.md`), reviews, surveys and the
  former READMEs (`bb2-readme.md`) are the history of the work in bb2:
  their content is unchanged, only paths to things that exist here are
  adapted. Tools, build directories and results mentioned there that
  have no counterpart here (Python scripts `*.py`, `results/`,
  `build/host/…`, `tools/amiberry.cmake` …) are those of bb2 and were
  not taken over.
* Remaining historical mentions of bb2 paths read as follows:

| bb2 | here |
|---|---|
| `quelltext/amibl2src/files/amiblitz2source/bb2src.zip.dir/blitz2.s` | `archive/sources/blitz2-1.95/blitz2.s` |
| `…/bb2src.zip.dir/tedt/ted.s` | `archive/sources/ted-1.1/ted.s` |
| `…/bb2src.zip.dir/`, `…/bblibsrc.lha.dir/bblibsrc/` | `archive/aminet/amibl2src/bb2src/`, `…/bblibsrc/` |
| `blitz2-c/src/`, `ted-c/src/` | `programs/blitz2/src/`, `programs/ted/src/` |
| `libs-c/libs/`, `libs-c/deflibs/`, `libs-c/include/` | `libs/acidlibs/`, `libs/deflibs/`, `libs/include/` |
| `cd/` | `archive/cd/ultimate-blitz-basic-2.1/` (upper case, see `archive/README.md`) |
| `compilerlauf/corpus/`, `compilerlauf/tedstub/` | `tests/corpus/`, `tests/corpus/amiga/` |
| `ted-c/tests/amiga/`, `ted-c/tests/emu/` | `tests/ted-ab/amiga/`, `tests/ted-ab/scripts/` |
| `libs-c/bb2src/NAME.bb` | `build/<preset>/bblibsrc/NAME` (build target `bblibsrc`) |

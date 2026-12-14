# Proposal

## Why

The port has no release: whoever wants blitz2 and TED must install the
cross compiler and build the repository (`README.md`, "Building"). The
user decided on 2026-12-05 to prepare a first release (decisions
repository, `rounds/first-release/decisions.md`, entry "2026-12-05 Scope,
content, packages, platforms, BUG(orig) markers"): everything except the
AB3 mode and its variants; only what this repository builds without a
fetch, since the goal is parity with the original Blitz Basic 2 2.10;
packages ADF and LHA. This change plans the parts that are decided and
records the user's answers to the open questions (design.md, "Decisions of the user").

Revised on 2026-12-13 to main `3d04aa69f`: since the plan of 2026-12-05
the compiler is a static library linked into `ted`, `blitz2` is a small
launcher and `blitz2-compiler` the command-line compiler
(`compiler-static-library`); blitz2 reads the code of `acidlibs` and
loads `defaultdbug` when a compile needs them (`acidlibs-on-demand`), so
`Blitz2:` must be reachable at every compile; the library rounds made
the libraries smaller. The files with `defaultdbug` no longer fit on one
floppy; the user agreed to a second disk ("Extras") for `blitz2-compiler`
(round `issues-2026-12`, entry "2026-12-12 acidlibs-on-demand: speed and
crash analyses": "Ja, das ist sinnvoll").

## What Changes

- A release target outside the default build (`release-packages`) that
  stages the release contents from the build results and writes three
  packages into `build/amiga/release/`: two ADFs (880 KB floppy images,
  OFS), the **work disk** `bb2c-VERSION.adf` (volume `BB2C`) and the
  **Extras disk** `bb2c-VERSION-extras.adf` (volume `BB2C-Extras`), and an
  LHA archive with the files of both disks (plus the drawer `Extras` with
  the RWE userlibs).
- Work disk (everything blitz2 and TED read while the user works, so
  that one drive with this disk is enough for a compile): `blitz2` (the
  launcher), `ted` (the editor with the compiler), `acidlibs` and
  `deflibs` of the default variant `bb2-2.10`, the debugger module
  `defaultdbug` (the C port of change `debugger-c-port`,
  `programs/defaultdbug/`; `dhandler.bb2`, put into git as
  `archive/sources/dhandler-2.10/` by Q1, stays a compile test),
  the icons `blitz2.info` from `archive/sources/` and `Disk.info`,
  `ReadMe.info`, `Install.info`, `Install-Shell.info` made from the
  original ReadMe icon there (Q3, the user's Amiberry test),
  the licence files `LICENSE` and `RUNTIME-LIBRARY-EXCEPTION`, a short
  read-me in English, an empty drawer `userlibs`, an AmigaDOS script
  `Install-Shell` and an Installer script `Install` (no Installer
  binary; Q6).
- Extras disk: `blitz2-compiler` (the command-line compiler, which the
  original did not have), the licence files, the read-me and the icons
  `Disk.info` and `ReadMe.info`. The launcher
  runs `Blitz2:blitz2-compiler`; floppy users run it from the Extras disk
  or copy it into `Blitz2:`; `Install` and `Install-Shell` copy it.
- LHA: the drawer `Blitz2/` with the files of the work disk and
  `blitz2-compiler`, and `Blitz2/Extras/` with the RWE userlibs and their
  variants (Q5). No online help (Q2), the port's own examples instead of the originals (D12), assign `Blitz2:`
  only (Q7).
- The release version is `2.10-c1`; `blitz2` and `ted` get a `$VER:` string
  with it (Q8; the programs change on purpose; whether `blitz2-compiler`
  gets one too is an open question, design.md).
- Not in the release: `blitz2-ab3`, `ab3cli` and the AB3 library variants
  (scope, rule (1) of the round; not built since `ab3-switch-off`); the
  test program `tedstub-c` and the test libraries; nothing that
  `cmake/fetch-originals.cmake` fetches, nor anything built from it (rule
  (2)); no file of the CD (system files, `help`, `help.dat`, icons,
  examples) and no Commodore program (the Installer).
- ADF writing in C++/C: `tools/lib/hdf` gains directory creation and
  writing from host files; `hdftool` gains a subcommand that creates an
  ADF from a list of host files (rule 6 of CLAUDE.md). Its host tests and
  help test as for every subcommand (`openspec/specs/tooling/host-tools`).
- LHA writing with the `lha` program that the toolchain ships
  (`${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`, LHa for UNIX 1.14i-ac), found as
  the build finds `vasmm68k_mot`; the user settled this on 2026-12-05.
  CMake calls it like any other build program; nothing of it is in the
  repository or in the packages.
- Package checks: host tests that read the ADFs back (`hdftool check`,
  `list`, `cat` compared with the staged files) and unpack the LHA (its
  `lha t` and the files compared); emulator tests that boot the Workbench
  of the A500 machine (Kickstart 1.3) and of the A1200 machine (3.1) with
  the work disk in `DF0:` and the Extras disk in `DF1:`, assign `Blitz2:`
  to the work disk, start blitz2 up to the editor (the "OKEE DOKEE"
  requester answered), compile and run from the editor, compile with
  `blitz2-compiler` from the Extras disk, and end. Their time limits come
  from the floppy timing of `acidlibs-on-demand` (its
  `reports/timing.md`, design D10).
- Versioning and release notes: the version `2.10-c1` (Q8), set once in
  the build and used for the package names, the read-me and the `$VER:`
  strings; release notes as a file in the repository (`docs/releases/`),
  the GitHub release text taken from it. The tasks use `VERSION` for it.
- The release procedure in `docs/release.md`: what the user placed
  before the release done first (the BUG(orig) markers, round rule (5);
  #1280; `coverage-ted-libs` directly before the release), the full
  acceptance on the release commit with a clean rebuild, the packages
  built from a clean clone without fetched material, their checks, the
  manual smoke check on a second emulator (Q9), then the tag and the
  GitHub release (the user runs `gh release create`; Q10; CLAUDE.md,
  "Git"). The release waits for the licence inventory of the toolchain
  code linked into the programs (D9).
- The website: a page "Download" with the packages of the latest release
  (links to the GitHub release assets and their SHA-256), the
  installation steps, the two disks, and what the release does not
  contain.

Results that change (rule 3): none. The `$VER:` strings change the
programs `blitz2` and `ted` (and `blitz2-compiler` if the open question
says so), which rule 3 lets change; the rework is named in the commit
message. No file they write changes; `acidlibs`, `deflibs` and all
library files stay byte-identical (`ctest -R prev` with a prev build). The
release target is not part of the default build.

No original bug is fixed here (rule 4 does not apply).

## Capabilities

### New Capabilities

- `tooling/release-packages`: what the release packages contain, how
  they are built (outside the default build, from this repository alone),
  and the ADF and LHA formats they use.
- `testing/release-checks`: the checks of the packages on the host and
  in the emulator, and the acceptance on the release commit.

### Modified Capabilities

(none)

## Impact

- `tools/lib/hdf/` (`hdf.c`, `hdf.h`), `tools/hdftool/` (`cmd_hdf.cpp`,
  `cmds.h`, `main.cpp`, README), `tools/tests/test_hdf.cpp`, the help
  test of `hdftool`; `tools/lib/wbicon/` and `tools/wbicon/` (the icons of
  the packages, made from original icons or drawn as pixel grids in
  `cmake/release/icons/`), `tools/tests/test_wbicon.cpp`.
- New `cmake/release.cmake` (the target, the staging, the calls of
  `hdftool` and `lha`), `cmake/release/` (the ReadMe template, the
  `Install` and `Install-Shell` scripts), included from the top-level
  `CMakeLists.txt`; `cmake/m68k-amigaos.cmake` (the `lha` path next to
  `VASM`); `CMakePresets.json` (test preset `release`).
- New tests in `tests/release/` (registration, the emulator jobs);
  `tests/README.md` (a section on the release checks).
- New `docs/release.md`, `docs/releases/VERSION.md`; `README.md`
  ("Building": the release target); `docs/structure.md`.
- `programs/blitz2/launcher/launcher.c`, `programs/ted/src/` (the `$VER:`
  string; `programs/blitz2/src/climain.c` if `blitz2-compiler` gets one)
  and the version define in `programs/blitz2/CMakeLists.txt` and
  `programs/ted/CMakeLists.txt`; `archive/sources/dhandler-2.10/` with
  `archive/README.md` and `cmake/fetch-originals.cmake` (Q1).
- `site/`: a new page under `src/content/docs/docs/introduction/`
  (download and installation), the sidebar.
- Overlaps with open changes (design.md, "Overlaps"): `programs/blitz2/
  CMakeLists.txt` with `compilerlib-routine-linking` (being implemented;
  the embed of compilerlib's unit table) and `programs/ted/CMakeLists.txt`
  with `coverage-ted-libs`; `tests/README.md`, the top-level
  `CMakeLists.txt`, `README.md` and `docs/structure.md` with several open
  changes (own sections or lines). The release layout under
  `blitz2:ab3libs/` that `ab3-libs-variant` leaves open is outside this
  release (AB3 is out of scope).

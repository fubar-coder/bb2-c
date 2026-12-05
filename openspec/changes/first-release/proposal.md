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

## What Changes

- A release target outside the default build (`release-packages`) that
  stages the release contents from the build results and writes two
  packages into `build/amiga/release/`: an ADF (an 880 KB floppy image,
  OFS) and an LHA archive with the same files (the LHA also the drawer `Extras`).
- Contents: `blitz2`, `ted`, `acidlibs` and `deflibs` of the default
  variant `bb2-2.10` (`build/amiga/blitz2/`), the debugger module
  `defaultdbug` built with the port's `blitz2` from `dhandler.bb2` (put
  into git as `archive/sources/dhandler-2.10/`; Q1), the icons
  `blitz2.info` and `ReadMe.info` from `archive/sources/` (Q3), the
  licence files `LICENSE` and `RUNTIME-LIBRARY-EXCEPTION`, a short read-me
  in English (what the package is, the `Blitz2:` assign, where the sources
  and the documentation are), an empty drawer `userlibs` (blitz2 reads
  `blitz2:userlibs/`), an AmigaDOS script `Install` and an Installer script
  `Install-Installer` (no Installer binary; Q6). The LHA also holds the
  drawer `Extras` with the RWE userlibs and their variants (Q5). No online
  help (Q2), no examples (Q4), assign `Blitz2:` only (Q7).
- The release version is `2.10-c1`; `blitz2` and `ted` get a `$VER:` string
  with it (Q8; the programs change on purpose).
- Not in the release: `blitz2-ab3`, `ab3cli`, the AB3 library variants
  (scope, rule (1) of the round); nothing that `cmake/fetch-originals.cmake`
  fetches, nor anything built from it (rule (2)); no file of the CD
  (system files, `help`, `help.dat`, icons, examples) and no Commodore
  program (the Installer).
- ADF writing in C: `tools/lib/hdf` gains directory creation and a whole
  image layout for a raw floppy image; `hdftool` gains a subcommand that
  creates an ADF from a list of host files (rule 6 of CLAUDE.md). Its host
  tests and help test as for every subcommand
  (`openspec/specs/tooling/host-tools`).
- LHA writing with the `lha` program that the toolchain ships
  (`${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`, LHa for UNIX 1.14i-ac), found as
  the build finds `vasmm68k_mot`; the user settled this on 2026-12-05
  (coordinator's message). CMake calls it like any other build program;
  nothing of it is in the repository or in the packages.
- Package checks: host tests that read the ADF back (`hdftool check`,
  `list`, `cat` compared with the staged files) and unpack the LHA (its
  `lha t` and the files compared); an emulator test that boots the
  Workbench of the A500 machine (Kickstart 1.3) and of the A1200 machine
  (3.1), assigns `Blitz2:` to the ADF in `DF0:` and starts blitz2 from it
  up to the editor (the "OKEE DOKEE" requester answered) and back.
- Versioning and release notes: the version `2.10-c1` (Q8), set once in
  the build and used for the package names, the read-me and the `$VER:`
  strings; release notes as a file in the repository (`docs/releases/`),
  the GitHub release text taken from it. The tasks use `VERSION` for it.
- The release procedure in `docs/release.md`: the BUG(orig) marker task
  done first (round rule (5); a task of its own that the coordinator has
  started, not planned here), the full acceptance of D-026 on the release
  commit with a clean rebuild, the packages built from a clean clone
  without fetched material, their checks, the manual smoke check on a
  second emulator (Q9), then the tag and the GitHub release (the user
  runs `gh release create`; Q10; CLAUDE.md, "Git"). The release waits
  for the licence inventory of the toolchain code linked into `blitz2`
  and `ted` (D9).
- The website: a page "Download" with the packages of the latest release
  (links to the GitHub release assets and their SHA-256), the
  installation steps and what the release does not contain.

Results that change (rule 3): the programs `blitz2` and `ted` (the
`$VER:` string, Q8; named with `-DPREV_INTENDED` and in the commit
message). No file they write changes; `acidlibs`, `deflibs` and all
library files stay byte-identical. The release target is not part of the
default build.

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

- `tools/lib/hdf/` (`hdf.c`, `hdf.h`), `tools/hdftool/` (subcommand,
  README), `tools/tests/test_hdf.cpp`, the help test of `hdftool`.
- New `cmake/release.cmake` (the target, the staging, the calls of
  `hdftool` and `lha`), `cmake/release/` (the ReadMe template, the
  `Install` and `Install-Installer` scripts), included from the top-level `CMakeLists.txt`;
  `cmake/m68k-amigaos.cmake` (the `lha` path next to `VASM`).
- New tests in `tests/release/` (registration, the emulator job);
  `tests/README.md` (a section on the release checks).
- New `docs/release.md`, `docs/releases/VERSION.md`; `README.md`
  ("Building": the release target); `docs/structure.md`.
- `programs/blitz2/` and `programs/ted/` (the `$VER:` string),
  `archive/sources/dhandler-2.10/` with `archive/README.md` and
  `cmake/fetch-originals.cmake` (Q1).
- `site/`: a new page under `src/content/docs/docs/introduction/`
  (download and installation), the sidebar.
- Overlaps with open changes: `tests/README.md` is also edited by
  `ab3-libs-variant`, `ab3-mode-g5`, `blitz-coverage`, `coverage-ted-libs`
  and `perf-hot-path-coverage` (each a section of its own; no order
  needed); the top-level `CMakeLists.txt` by `ab3-libs-variant`,
  `buffer-access-annotations`, `coverage-ted-libs` and
  `perf-hot-path-coverage` (one `include()` line here; no order needed);
  `README.md` by `ab3-libs-variant` and `ab3-mode-g5` (other sections).
  The release layout under `blitz2:ab3libs/` that `ab3-libs-variant`
  leaves open is outside this release (AB3 is out of scope).

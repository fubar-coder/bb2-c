# Tasks

Agents run the tests of what they touch and `ctest --preset host`
(D-026, addition); the full acceptance is group 6, on the release
commit only. Nothing here changes a result of rule 3: `blitz2`, `ted`,
`acidlibs`, `deflibs` and all library files stay byte-identical (check:
`ctest -R prev` of the programs after groups 1-3, with
`-DBLITZ2_PREV=ON`). The open questions Q1-Q10 (design.md) are not
assumed here; what they add is listed under "Pending the answers".

## 1. ADF writing in hdftool

- [ ] 1.1 `tools/lib/hdf`: `hdf_mkdir(h, path, ...)` (a user directory block in the parent's hash chain, the bitmap updated, the date of the parent) and a `hdf_format` variant for a 1760-block floppy image (the bitmap block after the root, as AmigaDOS formats a DD floppy); `tools/tests/test_hdf.cpp` cases: a directory made, a file in it, `hdf_check` clean, the same inputs give the same bytes, a full image refused with the missing blocks named. Verify: `ctest -R test_hdf` passes, also with `-DHOST_SANITIZE=ON`.
- [ ] 1.2 `hdftool create [--volume NAME] [--days N] OUT [--mkdir PATH]... [--put PATH HOSTFILE]...`: formats an ADF (`DOS\0`, no boot code), applies the operations in order, checks the file system and writes `OUT` only then (never over an existing file); exit codes as the other subcommands. README section, help test (`openspec/specs/tooling/host-tools`, "Every subcommand is covered by a help test"). Verify: the help test and a host test that creates an ADF from two files and a directory and reads it back with `info`, `list`, `cat`, `check`.
- [ ] 1.3 Check that Amiberry mounts an ADF written by 1.2 in `DF0:` through a configuration line of a session (`floppy0=`) on the A500 machine (Kickstart 1.3) and lists it; if it does not, use the raw-hardfile fallback of design.md, "Risks". Verify: a one-off emulator job (not committed) shows `Dir DF0:` with the files; result noted in `reports/adf-mount.md` of this change.
- [ ] 1.4 The licences of the toolchain code in `blitz2` and `ted` (design D9): from the link maps, list the libraries linked (libnix, libgcc, NDK stubs, others) and the licence of each, in `reports/linked-licences.md` of this change. Verify: the report names every input object of the link map; anything not GPL-3-compatible or unclear goes to the coordinator before group 2 starts.

## 2. The release target

- [ ] 2.1 `cmake/m68k-amigaos.cmake`: `LHA` = `${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`, next to `VASM`; no check at configure (the default build does not need it). Verify: a configure without `lha` in that directory succeeds.
- [ ] 2.2 `cmake/release.cmake` (included from the top-level `CMakeLists.txt`): the target `release-packages`, not in `ALL`, depending on `blitz2`, `ted`, the default `acidlibs` and `deflibs`; stages `build/amiga/release/stage/` with the contents of design D7 (the `ReadMe` from a template in `cmake/release/ReadMe.in`, `VERSION` from `project()`); refuses an input under a fetched directory (`archive/cd/`, `archive/aminet/`, `archive/bernd/`, `archive/amiblitz3/`, `archive/ancient/`) with the file named; writes `bb2c-VERSION.adf` with `hdftool create` (volume `BB2C`, the date from the commit) and `bb2c-VERSION.lha` with `lha` (`-lh5-`, header level 1, paths `Blitz2/...`), and a `.sha256` for each with `cmake -E sha256sum` (CMake's own command). A missing `lha` fails the target with the path named. Verify: the target builds both files; a second run gives the same ADF; a test configuration with a staged file under `archive/cd/` fails as the spec says (a ctest with deliberately broken input, `release_stage_fetched_broken`).
- [ ] 2.3 The `ReadMe` template: version, the files, `Assign Blitz2: BB2C:` for the floppy and `Assign Blitz2: <drawer>` for a copy (with the place of the line: `S:User-Startup` on 2.0 and later, `S:Startup-Sequence` on 1.3), the requirements (filled in after 4.3), the licence and the Corresponding Source (the URL of the tag), the website, what is not included (AB3 mode, the CD's files; the rest after the answers). English, plain text, lines of at most 76 characters (readable with `More` on 1.3). Verify: `release_readme` host test checks the line length and that no `@...@` is left.
- [ ] 2.4 `README.md` ("Building": the release target in one line and a pointer to `docs/release.md`), `docs/structure.md` (the new files). Verify: `check-readme` and the docs checks of the build pass.

## 3. Host checks of the packages

- [ ] 3.1 `tests/release/`: host test `release_packages` (label `release`): reads the ADF with `hdftool check`/`list`/`cat` and the LHA with `lha t` and an unpack into the test's work directory, compares every file with `build/amiga/release/stage/` and `blitz2`, `ted`, `acidlibs`, `deflibs` with `build/amiga/blitz2/`; fails on a missing, extra or different file, and with a message naming the release target when the packages are missing. The logic in C++ (snitch program) or an existing tool, no script. Verify: the test passes on built packages; `release_packages_broken_adf` (one byte changed in `deflibs`' data) and `release_packages_broken_lha` (an archive without `ted`) fail as expected.
- [ ] 3.2 `CMakePresets.json`: test preset `release` (label `release`); `host`, `emulator`, `all` exclude the label. Verify: `ctest --preset host -N` lists no `release_` test; `ctest --preset release -N` lists them.
- [ ] 3.3 `tests/README.md`: a section "Release checks" (what they need, the preset, the broken-input twins). Verify: the docs check of the test registrations passes.

## 4. Emulator checks of the packages

- [ ] 4.1 A `teddrive` script `tests/release/start.drv`: assign `Blitz2:` to `DF0:`, start `Blitz2:blitz2`, `wait req "OKEE DOKEE"`, type a three-line program (it prints `BB2C release` and ends), COMPILE/RUN, check the console line, quit without saving the options. Verify: the script passes `ted_ab_lint`-like checks of the runner, if it applies to this script form.
- [ ] 4.2 Emulator test `release_start_a500` and `release_start_a1200` (label `release`): the ADF in `DF0:` (1.3), the script of 4.1; nothing written to `DF0:` or `SYS:`. Verify: both pass on the built packages; a run with an ADF without `acidlibs` fails (twin `release_start_broken`).
- [ ] 4.3 The memory measurement of design D6: the same script on the A500 configuration with `bogomem_size=0` (1 MB chip only), and with 512 KB if 1 MB passes. Verify: the result (passes, or where it stops) in `reports/memory.md`; if 1 MB fails, the coordinator brings it to the user before 2.3's requirements line is filled in.

## 5. Release notes, procedure, website

- [ ] 5.1 `docs/release.md`: the steps of the release in order: the BUG(orig) marker task done (round rule (5); its own task, referenced here, not repeated), version set, release notes written, the full acceptance of D-026 on the release commit (clean rebuild without warnings, `all`, `bug-orig`, `originals`), the packages built in a fresh clone without fetched material and compared with those of the checkout (contents), `ctest --preset release`, the manual cross-check if Q9 asks for it, the tag and the GitHub release by the user (CLAUDE.md, "Git"). Verify: every step names its command or check.
- [ ] 5.2 `docs/releases/VERSION.md`: contents, requirements, named limitations, the link to the site's overview of fixed bugs. Verify: read against the staged files and the answers to Q1-Q7.
- [ ] 5.3 Site: a page "Download and install" under `site/src/content/docs/docs/introduction/` (the packages of the latest release with a link to `releases/latest`, the SHA-256 note, installing from the floppy and to a hard disk drawer, the assign, compiling from the editor since the release has no command-line compiler, what is not included); sidebar entry. Verify: `ctest --preset site` passes (internal links, no warnings).

## 6. Release commit (integration)

- [ ] 6.1 On the release commit: the steps of `docs/release.md`; every check passes on exactly that commit. Verify: the acceptance logs and `ctest --preset release` summary named in the coordinator's report to the user; the packages' SHA-256 in the release notes.

## Pending the answers (not tracked)

- Q1 (b): `archive/sources/dhandler-2.10/` with its `archive/README.md`
  row and the check in `fetch-originals.cmake`; a build step of
  `defaultdbug` (volamos, else the emulator) in the release target; a
  runtime-error run in 4.1; the user's decision recorded first (rule 7:
  a new directory in `archive/` with its origin).
- Q3 (b): `blitz2.info` and `ReadMe.info` copied by the staging, their
  default tool checked on 1.3.
- Q4 (b), Q5 (b)/(c): the drawers `Examples` and `Extras`, the size
  check of the ADF.
- Q6 (b)/(c): the `Install` script and its emulator test on both
  machines with `S:` in `TEST:`.
- Q7 (b): the drawer `BlitzLibs` and the second assign.
- Q8 (b): the `$VER` strings, the prev comparison of `blitz2` and `ted`
  named as intended (`-DPREV_INTENDED`).
- Q9 (b): the manual check in `docs/release.md`.
- Q10 (b): a workflow file.

## Workflow follow-up

- Sync the delta specs to `openspec/specs/` and archive the change after
  the release.

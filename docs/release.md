# Releasing

The steps of a release of the port, in order (change `first-release`,
specs `tooling/release-packages` and `testing/release-checks`). Each step
names its command or its check. `VERSION` is the release string,
`BB2C_RELEASE_VERSION` in the top-level `CMakeLists.txt` (`2.10-c1` for
the first release); the tag is `vVERSION`, the packages are
`bb2c-VERSION.adf`, `bb2c-VERSION-extras.adf` and `bb2c-VERSION.lha`.
The user pushes and runs `gh release create`; no workflow file builds or
publishes anything (design Q10, CLAUDE.md, "Git").

## 1. Work before the release

Each is its own piece of work, named here and not repeated. State of
2026-12-14 (checked against `gh issue view`, `openspec/changes/` and
`git log`):

| Work | Decision | State |
|---|---|---|
| The `BUG(orig)` markers follow the issues (round rule (5), "Ja, sollte bereinigt werden") | before | done 2026-12-05: `c76246bf7`, `fc03fab8f`, `e76c64a2c` |
| #1280 (`inject track` reports blocks another task freed as left) | before (the user, 2026-12-13: "#1280 vor dem Release") | done 2026-12-14: `fd20c71f0` |
| `coverage-ted-libs` (coverage of TED and the Blitz libraries) | directly before the release (the user, 2026-12-10: "Erst direkt vor dem Release") | done 2026-12-15, archived (`openspec/changes/archive/2026-12-15-coverage-ted-libs`); open: #1413, #1414 (after the release) |
| `perf-hot-path-coverage` and its 19 library issues #1391-#1409 (the hot-path loops at least as fast as the original) | before (the user, 2026-12-14) | done 2026-12-14/15 |
| `original-products-commands` (#1036, bb2mullib) | before (the user, 2026-12-14) | done 2026-12-14, archived |
| #1412 (PopOutput after Str$) | before (the user, 2026-12-14) | done 2026-12-14 |
| #1282 (run on a 1 MB Amiga 500) | answer B | closed |
| #1367, #1309, #1335, #1315 | after the release (the user, 2026-12-13) | open, not part of this release |
| `compilerlib-routine-linking` | after the release (answer E) | open, not part of this release |

Check: the open items above are done or the user has moved them; re-read
the table against `TODO.md` and `openspec/changes/` before going on.

## 2. Version and notes

* The version: `grep -n BB2C_RELEASE_VERSION CMakeLists.txt` names the
  release string; the `$VER:` strings of `blitz2`, `ted` and
  `blitz2-compiler` and the ReadMe take it from there (host test
  `version_strings`, `release_readme`).
* The release notes: `docs/releases/VERSION.md`. Its placeholders (the
  packages' SHA-256, the Q9 smoke check) are filled on the release commit
  (step 8). Check: `grep -n '<<' docs/releases/VERSION.md` finds none.
* The website's download page (`site/src/content/docs/docs/introduction/`)
  names the same version; `ctest --preset site` passes.

## 3. The full acceptance (CLAUDE.md, rule 5)

On the release commit, a clean rebuild without warnings, then the
presets of the batch, each with its output in a log:

```
cmake --preset amiga -DBLITZ2_PREV=ON
cmake --build --preset amiga --clean-first > LOG 2>&1
grep -E 'warning:' LOG                        # none, also none of blitzlib check
ctest --preset all > LOG 2>&1                 # includes the comparison with prev
ctest --preset bug-orig > LOG 2>&1            # the open bugs fail as recorded
ctest --preset originals > LOG 2>&1           # needs the CD (cmake/fetch-originals.cmake)
ctest --preset site > LOG 2>&1
```

Check: no warning, every failure of `bug-orig` is a REPRODUCED verdict as
before, `all` and `originals` pass; the logs are named in the report to
the user. Results stay byte-identical to the previous release candidate
unless a change is named (CLAUDE.md, rule 3).

## 4. The packages in a fresh clone

The packages must not depend on fetched material
(`archive/cd/`, `archive/aminet/`, `archive/bernd/`, `archive/amiblitz3/`,
`archive/ancient/`): the staging refuses such an input and the test
`release_no_fetched_inputs` checks it. The clean-clone case is this step
(it is not a test, as it needs a second build):

```
git clone --no-local . SCRATCH/clone          # the release commit, nothing fetched
cd SCRATCH/clone
cmake --preset amiga
cmake --build --preset amiga --target release-packages
```

Check: the clone builds `defaultdbug` and all three packages; the two
ADFs are byte-identical to the checkout's
(`cmp build/amiga/release/bb2c-VERSION.adf SCRATCH/clone/build/amiga/release/bb2c-VERSION.adf`,
likewise the Extras disk: their date comes from the commit); the LHA's
contents are equal (`lha x` both into empty directories, `diff -r`). The
toolchain's `lha` is required (`${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`); a
missing one fails the target with its path.

## 5. The release checks

```
cmake --build --preset amiga --target release-packages   # before step 8.1: as a trial
ctest --preset release > LOG 2>&1             # about 20 minutes
```

Check: all tests pass (the host checks of the packages, the starts and
installs on the A500 and A1200 machines, the examples' runs and the
broken-input twins; `tests/README.md`, "Release checks"). They read the
packages in `build/amiga/release/`: on the release commit the packages
are those built in step 8.1, not built again here.

## 6. The licence inventory (design D9)

`openspec/changes/first-release/reports/linked-licences.md` lists the
toolchain code linked into `ted`, `blitz2-compiler`, the launcher and the
licence of each (libnix, libgcc). Check: the inputs of the link maps of
the release commit (`build/amiga/programs/ted/ted.map`,
`build/amiga/programs/blitz2/blitz2-compiler.map` and
`build/amiga/programs/defaultdbug/defaultdbug.map`, the sections `LOAD`
and "Archive member included") are all in the report, nothing is
incompatible with GPL-3 or unclear. The report was written before the C
module `defaultdbug` replaced the build of `dhandler.bb2` (its last
paragraph describes the old one); the map of `defaultdbug` names
`libgcc.a` as a `LOAD` input and no archive member, which the report
does not cover yet.

## 7. The manual smoke check (design Q9)

The work disk on a second emulator with the user's own Kickstart 1.3:
vAmigaWeb (or vAmiga, Denise), an A500 configuration, the ADF
`bb2c-VERSION.adf` in the first drive. Start `blitz2` (a double-click
is enough: the launcher assigns `Blitz2:`), type or load one program,
COMPILE AND RUN it from the editor. Check: the program runs; the result
(emulator, version, Kickstart, what was seen) goes into the smoke check
of the release notes. If the emulator does not take the ROM or the disk,
that is reported and the check is repeated with another emulator; a
failure of the emulator itself is not counted against the release.

The interactive tests of the user in Amiberry (the install scripts, the
editor) go into the same section of the notes.

## 8. The release commit

One commit `R` on `main`, after steps 1 to 7. It differs from its parent
`H` only in `docs/releases/VERSION.md` (the sums and the smoke check), so
every check of steps 3 to 5 that passed on `H` holds for `R`'s tree; run
them on `R` all the same (task 6.1 of `first-release` asks for exactly
that commit).

1. On the clean tree of `H`, build the packages once:
   `SOURCE_DATE_EPOCH=$(git log -1 --format=%ct) cmake --build --preset
   amiga --target release-packages`. The packages are the ones the user
   uploads, and their sums are fixed by this build: the ADFs carry the
   day of the commit in their root block (`SOURCE_DATE_EPOCH` or else
   `git log -1`), and the LHA stores the times of the staged files, so a
   later build gives other sums for the LHA, and for the ADFs when it
   runs on another day than `H`'s commit date or on another commit. Keep
   `build/amiga/release/` until the upload; do not run the target again.
2. Copy the SHA-256 of the three packages (`build/amiga/release/*.sha256`)
   into `docs/releases/VERSION.md` and fill the smoke check; commit.
3. Run `ctest --preset release` and the checks of step 3 on `R`
   (`ctest --preset release` reads the packages of 1, it does not build
   them).
4. Check: `git status` clean, `grep -n '<<' docs/releases/VERSION.md`
   empty, `sha256sum -c` of the three `.sha256` files passes in
   `build/amiga/release/`.

## 9. Tag and GitHub release

The user tags and publishes (CLAUDE.md, "Git"; nothing is pushed by an
agent):

```
git tag -a vVERSION -m "Blitz Basic 2 C port VERSION"
git push origin main vVERSION
gh release create vVERSION --title "VERSION" \
    --notes-file docs/releases/VERSION.md \
    build/amiga/release/bb2c-VERSION.adf build/amiga/release/bb2c-VERSION.adf.sha256 \
    build/amiga/release/bb2c-VERSION-extras.adf build/amiga/release/bb2c-VERSION-extras.adf.sha256 \
    build/amiga/release/bb2c-VERSION.lha build/amiga/release/bb2c-VERSION.lha.sha256
```

Check: `gh release view vVERSION` lists the six assets; `sha256sum` of a
downloaded package equals the notes'; the ReadMe's and the site's links
(`.../tree/vVERSION`, `releases/latest`) resolve.

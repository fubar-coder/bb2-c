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
* The draft of the release notes: `docs/releases/VERSION.md`, short and
  for the users of the release: what it is, the packages, requirements, the
  start, the differences from the original, known limitations, the
  packages' SHA-256 (a placeholder until step 9). No hard line breaks:
  GitHub shows them. Measurements and the results of the checks go into
  the record of the release, `reports/release-record.md` of its OpenSpec
  change.
* The website's download page (`site/src/content/docs/docs/introduction/`)
  names the same version; `ctest --preset site` passes.

## 3. The full acceptance (CLAUDE.md, rule 5)

On the commit that will be tagged, a clean rebuild without warnings, then
the presets of the batch, each with its output in a log:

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

## 4. The packages, also in a fresh clone

The packages must not depend on fetched material
(`archive/cd/`, `archive/aminet/`, `archive/bernd/`, `archive/amiblitz3/`,
`archive/ancient/`): the staging refuses such an input and the test
`release_no_fetched_inputs` checks it. The clean-clone case is this step
(it is not a test, as it needs a second build):

First the packages themselves, once, on the clean tree of the commit that
will be tagged:

```
SOURCE_DATE_EPOCH=$(git log -1 --format=%ct) \
    cmake --build --preset amiga --target release-packages
```

These are the packages the user uploads. The ADFs carry the day of the
commit in their root block (`SOURCE_DATE_EPOCH` or else `git log -1`), and
the LHA stores the times of the staged files, so a later build gives other
sums. Keep `build/amiga/release/` until the upload; do not run the target
again. When another commit lands before the tag, the packages are built
again on it. Then the clone:

```
git clone --no-local . SCRATCH/clone          # the commit to be tagged, nothing fetched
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
ctest --preset release > LOG 2>&1             # about 20 minutes
```

Check: all tests pass (the host checks of the packages, the starts and
installs on the A500 and A1200 machines, the examples' runs and the
broken-input twins; `tests/README.md`, "Release checks"). They read the
packages in `build/amiga/release/`, which are those of step 4; they are
not built again here.

## 6. The licence inventory (design D9)

`openspec/changes/archive/2026-12-15-first-release/reports/linked-licences.md`
lists the
toolchain code linked into `ted`, `blitz2-compiler`, the launcher and the
licence of each (libnix, libgcc). Check: the inputs of the link maps of
the commit to be tagged (`build/amiga/programs/ted/ted.map`,
`build/amiga/programs/blitz2/blitz2-compiler.map` and
`build/amiga/programs/defaultdbug/defaultdbug.map`, the sections `LOAD`
and "Archive member included") are all in the report, nothing is
incompatible with GPL-3 or unclear.

## 7. The manual smoke check (design Q9)

The work disk on a second emulator with the user's own Kickstart 1.3:
vAmigaWeb (or vAmiga, Denise), an A500 configuration, the ADF
`bb2c-VERSION.adf` in the first drive. Start `blitz2` (a double-click
is enough: the launcher assigns `Blitz2:`), type or load one program,
COMPILE AND RUN it from the editor. Check: the program runs; the result
(emulator, version, Kickstart, what was seen) goes into the smoke check
of the record of the release. If the emulator does not take the ROM or the disk,
that is reported and the check is repeated with another emulator; a
failure of the emulator itself is not counted against the release.

The interactive tests of the user in Amiberry (the install scripts, the
editor) go into the same section of the record.

## 8. The tag

The checks of steps 3 to 5 have passed on the commit; no commit is made
for the release itself. Check: `git status` is clean, `HEAD` is the commit the
packages were built on, and `sha256sum -c` of the three `.sha256` files
passes in `build/amiga/release/`. The user tags and pushes (CLAUDE.md,
"Git"; nothing is pushed by an agent):

```
git tag -a vVERSION -m "Blitz Basic 2 C port VERSION"
git push origin main vVERSION
```

## 9. The release notes and the GitHub release

1. Put the SHA-256 of the three packages (`build/amiga/release/*.sha256`)
   into `docs/releases/VERSION.md` and the summary of the checks into the
   record. Check: `grep -n '<<'` finds none in both. They are committed on
   `main` after the tag; the tag keeps the drafts.
2. The user publishes:

```
gh release create vVERSION --verify-tag --title "VERSION" \
    --notes-file docs/releases/VERSION.md \
    build/amiga/release/bb2c-VERSION.adf build/amiga/release/bb2c-VERSION.adf.sha256 \
    build/amiga/release/bb2c-VERSION-extras.adf build/amiga/release/bb2c-VERSION-extras.adf.sha256 \
    build/amiga/release/bb2c-VERSION.lha build/amiga/release/bb2c-VERSION.lha.sha256
```

Check: `gh release view vVERSION` lists the six assets; `sha256sum` of a
downloaded package equals the notes'; the ReadMe's and the site's links
(`.../tree/vVERSION`, `releases/latest`) resolve.

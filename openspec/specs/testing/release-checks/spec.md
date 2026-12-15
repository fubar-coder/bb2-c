# testing/release-checks Specification

## Purpose

The checks that a release package works before it is published: the
packages read back on the host, blitz2 and TED started from the work
disk and `blitz2-compiler` from the Extras disk in the emulator, and the
acceptance run on the release commit.

## Requirements

### Requirement: The packages are read back on the host
A host test SHALL read both ADFs with `hdftool` (`check`, `list`, `cat`) and the LHA archive with the toolchain's `lha` (`t`, then unpacked into the test's work directory) and SHALL compare every file with the staged file (the LHA's `Blitz2/` being the work disk plus `blitz2-compiler`, and `Blitz2/Extras/`); it SHALL fail on a missing, extra or different file.

#### Scenario: A damaged package
- **WHEN** the test reads a work disk with one changed byte in a data block of `deflibs`, an Extras disk without `blitz2-compiler`, or an LHA archive without `ted`
- **THEN** it fails and names the file

### Requirement: The release checks have a preset of their own
The tests of the packages SHALL carry a label `release` and SHALL not be in the presets `host`, `emulator` and `all`, which do not build the packages; a preset `release` SHALL run them.

#### Scenario: Packages not built
- **WHEN** `ctest --preset release` runs before the release target
- **THEN** the tests fail with a message that names the release target, not with a missing-file error of a tool

### Requirement: blitz2 and TED start from the work disk in the emulator
An emulator test SHALL put the work disk into `DF0:` and the Extras disk into `DF1:` of the A500 machine (Kickstart 1.3) and of the A1200 machine (3.1), assign `Blitz2:` to `BB2C:`, start `Blitz2:blitz2` and drive TED with `memdrv` (`teddrive` needs Kickstart 2.0): the start requester answered, a three-line program typed, compiled and run from the editor, its output checked, the editor quit. The test SHALL not write to a floppy or to `SYS:`.

#### Scenario: A500 with Kickstart 1.3
- **WHEN** the test runs on the A500 machine
- **THEN** blitz2 loads `ted`, `acidlibs` and `deflibs` from the work disk, the program prints its line, and blitz2 ends with return code 0

#### Scenario: A1200 with Kickstart 3.1
- **WHEN** the test runs on the A1200 machine
- **THEN** the same steps give the same output and return code

### Requirement: blitz2-compiler runs from the Extras disk
In the same session the test SHALL compile a three-line source in `TEST:` with `BB2C-Extras:blitz2-compiler` into `TEST:` and run the program.

#### Scenario: A compile from the CLI
- **WHEN** `blitz2-compiler` runs from `DF1:` on either machine
- **THEN** it ends with return code 0 and the program prints its line

### Requirement: Time limits from the floppy timing
Each step of the emulator tests SHALL have a time limit taken from the floppy timing of `acidlibs-on-demand` (`reports/timing.md`, "Time limits for `first-release`'s floppy tests"), not one shorter.

#### Scenario: The start
- **WHEN** the editor is started from the work disk
- **THEN** the test waits up to 145 s for the idle editor before it fails

### Requirement: The debugger module works from the work disk
In the same emulator test a program with a runtime error SHALL be run from the editor with error checking on and the debugger window of `defaultdbug` seen with the line of the error.

#### Scenario: A runtime error
- **WHEN** the program `Dim a(5)`, `i=10`, `a(i)=1` runs into its error
- **THEN** the debugger window of `defaultdbug`, loaded from the work disk at that compile, opens and shows the line `a(i)=1`

### Requirement: The Install-Shell script is run in the emulator
An emulator test SHALL run `Install-Shell` from the work disk (the Extras disk in `DF1:`) on the A500 and the A1200 machine into `TEST:`, with `S:` assigned to a copy in `TEST:`, and check the copied drawer with `blitz2-compiler` and the `S:User-Startup` line after two runs (on 1.3 the printed line). No test SHALL write to `SYS:` or a floppy.

#### Scenario: A second run
- **WHEN** `Install-Shell` runs a second time on the A1200 machine
- **THEN** `S:User-Startup` still holds one `Assign Blitz2:` line

### Requirement: The Installer script is run as far as it can be
`Install` SHALL be run on the A1200 machine with the Installer of Workbench 3.1 as far as it can be run unattended; where it cannot, the release notes SHALL name it as untested.

#### Scenario: Not unattended
- **WHEN** the Installer of Workbench 3.1 cannot be run without a user
- **THEN** the release notes name `Install` as not tested in the emulator

### Requirement: The licence inventory precedes the release
The release SHALL not be tagged before the licences of the toolchain code linked into `blitz2`, `ted` and `blitz2-compiler` (libnix, libgcc, NDK stubs, anything else of the link maps) are listed in `reports/linked-licences.md` of the change and none is GPL-3-incompatible or unclear; anything else SHALL go to the user first.

#### Scenario: An unclear licence
- **WHEN** the inventory finds a linked part whose licence is unclear
- **THEN** the release waits and the coordinator brings the finding to the user

### Requirement: A second emulator checks the work disk by hand
Before the tag, `docs/release.md` SHALL have a step in which the work disk is started on an emulator with another core than Amiberry (vAmigaWeb first; vAmiga or Denise as alternatives) on an A500 configuration with Kickstart 1.3: start blitz2, compile and run one program from the editor. The result SHALL be named in the record of the release (`reports/release-record.md` of the change). It is a manual step; no automated test depends on it.

#### Scenario: The emulator refuses the ROM or the image
- **WHEN** the second emulator does not accept the Kickstart 1.3 ROM or the work disk
- **THEN** the step is repeated with another emulator and the failure is reported, not counted as a defect of the release

### Requirement: The work placed before the release is done
`docs/release.md` SHALL list the work the user placed before the release (the BUG(orig) markers, #1280, `coverage-ted-libs` directly before the release), and the release commit SHALL contain it.

#### Scenario: An item not done
- **WHEN** an item of that list is not merged
- **THEN** the release is not tagged

### Requirement: The acceptance runs on the release commit
The release SHALL be made from one commit on which the full acceptance (`all`, `bug-orig`, `originals`, a clean rebuild without warnings) and `ctest --preset release` passed, after the packages were built from a fresh clone without fetched material and after the licence inventory and the manual check on a second emulator were done. The tag and the GitHub release SHALL name that commit.

#### Scenario: A commit after the acceptance
- **WHEN** a commit lands after the acceptance and before the tag
- **THEN** the acceptance and the release checks run again on the new commit before it is tagged

### Requirement: The GitHub release is made by the user from local packages
The GitHub release SHALL be created by the user with `gh release create` from the locally built packages, their `.sha256` files and the release notes; no workflow file builds it. Commits that only change comments, test labels or docs need no acceptance run of their own.

#### Scenario: Publishing
- **WHEN** the release commit is accepted
- **THEN** `docs/release.md` gives the `gh release create` command and the Download page of the site links `releases/latest`

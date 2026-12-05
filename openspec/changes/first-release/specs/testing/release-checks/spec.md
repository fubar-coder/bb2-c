# testing/release-checks

## Purpose

The checks that a release package works before it is published: the
packages read back on the host, blitz2 and TED started from the ADF in
the emulator, and the acceptance run on the release commit.

## ADDED Requirements

### Requirement: The packages are read back on the host
A host test SHALL read the ADF with `hdftool` (`check`, `list`, `cat`) and the LHA archive with the toolchain's `lha` (`t`, then unpacked into the test's work directory) and SHALL compare every file with the staged file; it SHALL fail on a missing, extra or different file. The tests SHALL carry a label `release` and SHALL not be in the presets `host`, `emulator` and `all`, which do not build the packages; a preset `release` SHALL run them.

#### Scenario: A damaged package
- **WHEN** the test reads an ADF with one changed byte in a data block of `deflibs`, or an LHA archive without `ted`
- **THEN** it fails and names the file

#### Scenario: Packages not built
- **WHEN** `ctest --preset release` runs before the release target
- **THEN** the tests fail with a message that names the release target, not with a missing-file error of a tool

### Requirement: blitz2 and TED start from the ADF in the emulator
An emulator test SHALL put the ADF into `DF0:` of the A500 machine (68000, Kickstart 1.3, Workbench 1.3) and of the A1200 machine (Kickstart and Workbench 3.1), assign `Blitz2:` to the floppy (`BB2C:`), start `Blitz2:blitz2` and drive TED with `teddrive`: the start requester answered, a three-line program typed, compiled and run from the editor, its output checked, the editor quit. The test SHALL not write to the floppy or to `SYS:` (TED's options file is not saved).

#### Scenario: A500 with Kickstart 1.3
- **WHEN** the test runs on the A500 machine
- **THEN** blitz2 loads `ted`, `acidlibs` and `deflibs` from the floppy, the program prints its line, and blitz2 ends with return code 0

#### Scenario: A1200 with Kickstart 3.1
- **WHEN** the test runs on the A1200 machine
- **THEN** the same steps give the same output and return code

### Requirement: The acceptance runs on the release commit
The release SHALL be made from one commit on which the full acceptance of D-026 (`all`, `bug-orig`, `originals`, a clean rebuild without warnings) and `ctest --preset release` passed, after the packages were built from a fresh clone without fetched material. `docs/release.md` SHALL list these steps; the tag and the GitHub release SHALL name that commit.

#### Scenario: A commit after the acceptance
- **WHEN** a commit lands after the acceptance and before the tag
- **THEN** the acceptance and the release checks run again on the new commit before it is tagged

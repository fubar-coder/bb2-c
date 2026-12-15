# Spec Delta

## MODIFIED Requirements

### Requirement: Build of the previous commit on request
A CMake option (`BLITZ2_PREV`, default `HEAD~1`, or a path to a build directory) SHALL build the Amiga side of the given commit in a build subdirectory (`prev/`) from `git archive`: blitz2, ted, acidlibs, deflibs, the variants and the userlibs. The default configure SHALL NOT build it.

#### Scenario: Not requested
- **WHEN** the project is configured without the option
- **THEN** no second build is made and no ctest depends on it

#### Scenario: Requested
- **WHEN** the project is configured with the option and built
- **THEN** the results of the commit are in `prev/blitz2/` and the current checkout is untouched

## ADDED Requirements

### Requirement: The prev build compiles the drivers of the BASIC test model
With a `prev` build, a test of the model in `tests/blitz2`, and a bug-orig test of the model whose subject is the
compiler, SHALL have the driver of all its cases compiled by the current
and by the previous commit's compiler,
once for each value of runtime error checking among its cells on the side
port. The executables and compile results SHALL be the same unless the
difference is named in `PREV_INTENDED`.

#### Scenario: Unchanged rework
- **WHEN** a commit changes no executable and the comparison of a test of the model runs
- **THEN** it passes

#### Scenario: Unintended change
- **WHEN** the executable of a test's driver with runtime error checking differs from the one the previous commit's compiler writes and no entry names it
- **THEN** the comparison fails naming `ID-runerrs`

## REMOVED Requirements

### Requirement: The tests of the BASIC test model are compared with the prev build
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its AB3 scenario goes, and a MODIFIED block may not drop a scenario.
**Migration**: Replaced by the added requirement "The prev build compiles the drivers of the BASIC test model" with the same text without AB3 mode.

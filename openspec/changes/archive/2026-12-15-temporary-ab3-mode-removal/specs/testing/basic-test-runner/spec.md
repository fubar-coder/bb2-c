# Spec Delta

## MODIFIED Requirements

### Requirement: Time limit and source of a registered test
The time limit of a registered test SHALL include the session limits of
the cells of its side and the build margin. The test SHALL name its source
by its absolute path.

#### Scenario: Two cells on a side
- **WHEN** the side with original material of a case has two cells with a time limit of 60 seconds each
- **THEN** its registered test has a time limit of 120 seconds plus the build's margin

#### Scenario: A source given by a relative path
- **WHEN** the build step is given a test source by a path relative to its directory
- **THEN** the registered test names the source by its absolute path

### Requirement: Names of the registered tests
A registered test SHALL be named `PREFIX_ID__CASE` for the port side,
or `PREFIX_ID__CASE_originals` for the side with original material. The name SHALL use only
lower-case letters, digits and underscores (`-` of the id becomes `_`)
and depend only on the file, case and side. Two tests with the same name SHALL fail the
registration.

#### Scenario: An added axis
- **WHEN** a machine axis is added to a test's matrix
- **THEN** the names of its registered tests do not change

### Requirement: A warning line that cannot be read
A warning line that the runner cannot read, and a NAME
that is none of the compiler's warning names, SHALL make the cell
cannot-be-judged, naming the line.

#### Scenario: An unknown name
- **WHEN** the compile reports a warning whose NAME is none of the compiler's warning names
- **THEN** the cell cannot be judged and the report names that line

## ADDED Requirements

### Requirement: Registration of the tests at build time without the emulator
A build step SHALL register the ctest tests from the sources and their
resolved configurations, without the emulator: one test per case and side
(the cells with original material, the others), and the
bundle tests of `testing/basic-test-bundles`. A side without cells SHALL
NOT be registered. Labels, time limit, cost and fixtures SHALL come from
the configuration; the step SHALL depend on every configuration file it
read.

#### Scenario: A changed directory configuration
- **WHEN** a `tests.toml` changes and the project is built
- **THEN** the registration of the tests below it is rebuilt

#### Scenario: A test without cells of the original
- **WHEN** a test's matrix has only port cells
- **THEN** only the port test is registered for each case

### Requirement: The cases that may share a session with another source
A case SHALL share a run with other sources of its session key only if
it is on the side port, its source has one cell there, with no session of
its own (`isolate`, `serial`), no test-local data, no run from the editor
and no `hang-after` of its own, its key is that of the default settings
with the environment's time limit, 30 or 60
seconds, and the case would not run on its own in the run of all cases.

#### Scenario: A plain case
- **WHEN** a source with one cell on the side port and the default settings has a case that asserts only check results
- **THEN** that case may share a session with other sources

#### Scenario: A case that asserts the output
- **WHEN** the same source has a case that asserts the printed output
- **THEN** that case does not share a session with other sources

#### Scenario: A test that sets hang-after
- **WHEN** a source with one port cell and otherwise the default settings sets `hang-after = 20`
- **THEN** none of its cases shares a session with other sources

#### Scenario: Two cells on the side
- **WHEN** a source has the cells `port,cd` and `port,clib`
- **THEN** none of its cases shares a session with other sources

### Requirement: The query of a compile's warnings lists each warning
The query `compile.warnings` SHALL be the warnings of the driver's compile,
one line per warning in the order the compiler gave them, each line
`PLACE NAME TEXT` ended by a newline: PLACE the line of the test source the
warning names, `driver:N` for a line N of the driver outside the test
source, the place as the compiler names it for another file, or `-`
without a place; NAME the warning's name, or `-` where the compiler names
none; TEXT the message.

#### Scenario: A warning of the editor path
- **WHEN** a test's cell of `compiler = "port"` compiles a source whose resident has a constant that another resident defines too (`Clash in Residents: #c`)
- **THEN** `compile.warnings` is `- - Clash in Residents: #c` followed by a newline: the editor path gives no place and no name for a warning of the compile, and no type warning (`Data.b -1.5,1.0` gives none)

#### Scenario: A warning in the driver's own text
- **WHEN** the compiler names a warning at a driver line that belongs to no line of the test source
- **THEN** its PLACE is `driver:N` with that driver line

## REMOVED Requirements

### Requirement: The query of a compile's warnings
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its scenario named a cell of `compiler = "ab3"` on the command line, and a MODIFIED block may not rename a scenario.
**Migration**: Replaced by the added requirement "The query of a compile's warnings lists each warning", the same text, its scenario on a cell of `compiler = "port"`.

### Requirement: Registration at build time without the emulator
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its AB3 scenario goes, and a MODIFIED block may not drop a scenario.
**Migration**: Replaced by the added requirement "Registration of the tests at build time without the emulator" with the same text without AB3 mode.

### Requirement: The cases that may share a session with other sources
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its AB3 scenario goes, and a MODIFIED block may not drop a scenario.
**Migration**: Replaced by the added requirement "The cases that may share a session with another source" with the same text without AB3 mode.

### Requirement: The compilers of AB3 mode
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: The Blitz3 tree of an AB3 session
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: The source mode of the driver
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: Line joining in an AB3 test source
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: The header block of an AB3 test source
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: The compile result of a command-line compile
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: The side oracle
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: Retry an AmiBlitz3 session that times out before running
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: The warnings of the command line
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: The return code of a command-line compile
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

### Requirement: No warnings query of AmiBlitz3
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the compilers `ab3` and `amiblitz3`, the side `oracle` and the command-line compile of the BASIC test model served only AB3 mode.
**Migration**: None; the cells of `compiler = "port"`, `orig195` and `orig210` are unchanged.

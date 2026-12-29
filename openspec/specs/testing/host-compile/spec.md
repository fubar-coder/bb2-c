# testing/host-compile Specification

## Purpose

Lets the tests that only compile run their compiles under volamos on the
host instead of in an emulator session, without changing any verdict and
without comparing results across two runtimes.

## Requirements

### Requirement: Only the named compile-only tests are candidates
The runners SHALL consider a host compile only for a pass or cell that its
registration or runner marks as a candidate: a comparison with the prev
build of one source (`PREFIX_ID_prev`, `NAME_prev`), its selftests
(`blitz2_selftest_model_*_prev`, `compiler_selftest_*_prev`), and a cell
on the side port of a case test that asserts `end.run = "not exists"` and
whose program does not run (the next requirement).

#### Scenario: A batch pass
- **WHEN** `compiler_prev` or `corpus_cd_prev` runs with volamos in `PATH`
- **THEN** its compiles run in the emulator as before

#### Scenario: A compile-only case
- **WHEN** the case test of a compile-error case whose cell asserts `end.run = "not exists"` runs with volamos in `PATH`
- **THEN** its cell is compiled under volamos and no emulator session is started

#### Scenario: A case that runs its program
- **WHEN** a case test whose cell keeps the default `end.run = "exists"` runs
- **THEN** its cell runs in the emulator

### Requirement: A case whose program runs is no candidate
A cell SHALL NOT be a candidate when its case asserts, beyond the
defaults, what only a run of its program shows (the requester, the
output, the serial data, inject's report, a started program) or announces
a runtime error or starts a program (`!ExpectError`, `!RunProgram`); the
output SHALL name the reason.

#### Scenario: A program that stops at a runtime error
- **WHEN** a case's cell asserts `end.run = "not exists"` and `requester = "contains \"Software Failure\""` (its program stops before the end entry of its run)
- **THEN** its cell runs in the emulator without a host compile tried and the output names the reason

### Requirement: A candidate that needs the emulator stays there
A candidate SHALL compile in the emulator when its test asks for it
(`emulator-compile = "on"`), or when it has a machine other
than the default, `uae` or `rtg` settings, floppies, mounts, the serial
port, a compiler through inject, a run from the editor, a `jobline` job
with `run=`, a removed file or a debugger module of its compile
environment, original material, more than one
source, or a source whose size, weighted when runtime error checking is
on, is over the limit the project sets from measured host and emulator
times; the output SHALL name the first such reason.

#### Scenario: A compiler through inject
- **WHEN** a compile-only case's cell has a `wrap` of inject
- **THEN** it compiles in the emulator and the output names `wrap` as the reason

#### Scenario: A large source
- **WHEN** a `PREFIX_ID_prev` test compiles a driver of 100000 bytes with runtime error checking on (`corpus_exprmatrix_i2_i_c_agree_01_prev`)
- **THEN** it compiles in the emulator without a host compile tried, and the output names the source's size and the limit

#### Scenario: A test that asks for the emulator
- **WHEN** a `PREFIX_ID_prev` test whose settings have `emulator-compile = "on"` runs with volamos in `PATH` (`blitz2_expr_string_compare_prev`)
- **THEN** every configuration compiles in the emulator without a host compile tried, and the output names `emulator_compile=on` as the reason

#### Scenario: A Kickstart 1.3 machine
- **WHEN** a candidate's cell is on the machine `a500`
- **THEN** it compiles in the emulator

### Requirement: The selection rule has tests with broken input
Every condition of the selection rule SHALL have a host test that gives a
candidate with exactly that condition and expects the emulator and the
reason, and one plain candidate that is selected for the host.

#### Scenario: Each condition alone
- **WHEN** the host test gives a candidate pass that is plain but for `machine=a600`
- **THEN** the rule refuses the host and names the machine

#### Scenario: A source over the size limit
- **WHEN** the host test gives a candidate pass that is plain but for a source over the limit, or a source below it that the weight for runtime error checking puts over it
- **THEN** the rule refuses the host and names the size

#### Scenario: The plain candidate
- **WHEN** the host test gives a candidate pass with `run=off`, one source and no other key of the list
- **THEN** the rule selects the host

### Requirement: volamos is found through PATH with a minimum version
The runners SHALL use the program `volamos` found through `PATH` only if
its reported version is at or above the minimum the project sets, with no
upper bound; the environment
variable `BB2C_VOLAMOS=0` SHALL turn the host compiles off. The check
SHALL have tests with a fake `volamos` below the minimum, at it and above
it and with an unreadable version.

#### Scenario: A version below the minimum
- **WHEN** the `volamos` in `PATH` reports a version below the minimum
- **THEN** the candidates compile in the emulator and the output names the version and the minimum

#### Scenario: A newer version
- **WHEN** the `volamos` in `PATH` reports a version above the minimum, of a later minor or major release
- **THEN** the candidates compile under volamos

#### Scenario: Turned off
- **WHEN** `BB2C_VOLAMOS=0` is set
- **THEN** no compile runs under volamos

### Requirement: Without a usable volamos the tests run as before
A candidate SHALL compile in the emulator, with the verdict and exit
status it has without this capability, when volamos is missing, below
the minimum or turned off; the output SHALL say so in one line. A missing
volamos alone SHALL NOT make a test return 77.

#### Scenario: No volamos
- **WHEN** a `PREFIX_ID_prev` test runs with no `volamos` in `PATH` and Amiberry present
- **THEN** it compiles in emulator sessions and passes or fails as before

#### Scenario: Neither runtime
- **WHEN** a candidate runs with no `volamos` and no Amiberry
- **THEN** it returns 77 as before

### Requirement: Both sides of a comparison in one runtime
The compiles of the current and the previous build of a comparison with
the prev build SHALL run in the same runtime: when one configuration
cannot be finished under volamos, the whole pass SHALL run again in the
emulator, and only the emulator's results SHALL be judged.

#### Scenario: The prev compiler fails under volamos
- **WHEN** the `clib` compile of a `PREFIX_ID_prev` test ends normally under volamos and the `prev` compile ends with exit status 98
- **THEN** both configurations are compiled again in the emulator and the comparison judges those executables

### Requirement: How a volamos run ends
The exit status of volamos SHALL map to the end of a session: 97 is
`timeout`, the compiler's own return code is `done` with that code as the
`rc=` line of `blitz2.out`; 98, a signal or a failure to start SHALL send
the compile to the emulator, keeping volamos' messages in the run
directory.

#### Scenario: volamos ends a compile at the session's limit
- **WHEN** volamos ends the compile of prev at its time limit with exit status 97 (`compiler_selftest_volamos_timeout_prev`, a fake volamos)
- **THEN** the compile ends as `timeout` and the test reports it without a result, as in the emulator

### Requirement: A host compile that takes too long falls back
A host compile SHALL have a time limit of its own, shorter than the
session's limit and set by the project from measured host and emulator
times (a pass key may set it for a test); a volamos call still running at
that limit SHALL be stopped and the compile SHALL fall back to the
emulator as for exit status 98 (the whole pass of a comparison, a cell
alone), with one line naming the limit. A host compile SHALL NOT end a
test as `timeout` when the session's limit is above the host limit.

#### Scenario: A compile slower than the host limit
- **WHEN** the volamos call of the prev compile of a `PREFIX_ID_prev` test is still running at the host limit (`volamos_fallback_slow`, a fake volamos that waits)
- **THEN** it is stopped, both configurations compile in the emulator and the comparison judges those executables, and the output names the host limit

#### Scenario: A compiler that never ends
- **WHEN** a prev compiler never ends under volamos and the session's limit is above the host limit
- **THEN** the call is stopped at the host limit and the pass compiles in the emulator, where it ends as before

#### Scenario: A deadlock falls back to the emulator
- **WHEN** the prev compiler waits for a signal no task can send (hangstub's `Wait(0)` in `blitz2_selftest_model_differs_prev`) and volamos ends it with exit status 98
- **THEN** both configurations compile in the emulator, where the compile ends by the session's limit as before, and the output names the volamos failure

#### Scenario: An unhandled library call
- **WHEN** volamos ends a compile with exit status 98
- **THEN** that compile runs in the emulator and the output names the volamos failure

### Requirement: A compile-only case that writes an executable runs in the emulator
When the host compile of a compile-only case's cell leaves an executable
that the cell's run would start, the cell SHALL run in the emulator as
before, compile and run, and the host compile SHALL NOT be judged.

#### Scenario: The compile succeeds after all
- **WHEN** a regression makes the compile of a compile-error case succeed under volamos
- **THEN** the cell runs in the emulator and the case fails there as it would without this capability

### Requirement: Host compiles share a slot limit
The volamos calls of all runners of the machine SHALL together hold at
most a number of host slots (the slot mechanism of the emulator sessions
in a directory of its own), set by the project from measured times and
changeable by an environment variable and a file of the slot directory;
a host compile SHALL wait for a free slot, and that wait SHALL be the
`wait` of its `@stat` line.

#### Scenario: All host slots taken
- **WHEN** a host compile starts while every host slot is held by other volamos calls
- **THEN** it waits until one is free, compiles, and its `@stat` line gives the time it waited as `wait`

#### Scenario: The limit of the slots
- **WHEN** the host test sets the limit by the environment variable, by the file of the slot directory, by neither, and by broken values
- **THEN** the environment variable wins, the file comes next, the project's default applies otherwise and for every broken value, and `0` in the variable means no limit

### Requirement: A host compile is reported like a session
A runner SHALL write for each host compile a `@stat` line with
`machine=volamos` and `snapshot=host`, the time of the compile as
`session` and `timed`, the wait for its host slot as `wait`, and the end
of the run; `testinfo
stats` and the measured COST SHALL count it as a warm session.

#### Scenario: A host compile in the statistics
- **WHEN** `testinfo stats` reads a JUnit file with a line `@stat v=1 test=T config=clib machine=volamos snapshot=host session=0.21 wait=0.00 timed=0.21 limit=90 end=done verdict=same`
- **THEN** it counts the line as a session of 0.21 s of T without a slot wait

### Requirement: volamos uses no state of the user
Every volamos call SHALL run with `--no-config` and a volumes directory
inside the run directory, so that it neither reads nor writes the user's
volamos configuration or volumes.

#### Scenario: A run that passes
- **WHEN** a candidate passes under volamos
- **THEN** nothing is left in the run directory, and `~/.volamos` and `~/.volamos.d` are not read or written by the run

### Requirement: A host compile uses the port's mathffp.library
Every volamos call of a host compile SHALL load the project's own mathffp.library, an FFP written in C and built for the 68000 whose results equal the Kickstart ROM's mathffp.library on the ROM reference data of the tests, in place of volamos' built-in one, so that a value the compiler computes through mathffp is the same under volamos as in the emulator. The library SHALL be built by the project; without it the host compile SHALL NOT run under volamos.

#### Scenario: The arguments of a host compile
- **WHEN** a comparison with the prev build compiles a source under volamos
- **THEN** the volamos call names the directory of the project's mathffp.library as its library directory

#### Scenario: The library's results
- **WHEN** the host test of the C FFP runs over the ROM reference data
- **THEN** every result equals the ROM's, bit for bit

#### Scenario: Without the library
- **WHEN** the project's mathffp.library is not built
- **THEN** the candidates compile in the emulator and the output names the reason, as without a usable volamos

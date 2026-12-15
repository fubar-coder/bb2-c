# Spec Delta

## MODIFIED Requirements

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

### Requirement: A candidate that needs the emulator stays there
A candidate SHALL compile in the emulator when it has a machine other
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

#### Scenario: A Kickstart 1.3 machine
- **WHEN** a candidate's cell is on the machine `a500`
- **THEN** it compiles in the emulator


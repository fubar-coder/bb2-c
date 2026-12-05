# Spec Delta

## MODIFIED Requirements

### Requirement: A hanging program ends its session early in the normal run
In the normal run of a bug-orig test (port and clib sessions) a session whose first program run has started and whose job has changed no file for `BUG_ORIG_RUN_HANG_AFTER` seconds SHALL end like a session that reached its time limit (state `timeout`, same observation). The silence SHALL count from the first program run, never from the start of the job, so a compile that is silent for long on a loaded host SHALL NOT end a session.

#### Scenario: The program crashes into the alert
- **WHEN** the program of an open bug crashes and the machine stays in the alert
- **THEN** the session ends about 2 seconds after the crash with the observation `crash`, not at the silence or the limit, and the verdict is the one a run to the limit gave before the migration

#### Scenario: A slow compile
- **WHEN** the compile is silent for longer than the silence limit and the program then runs normally
- **THEN** the session is not ended early

#### Scenario: A pass that cannot arm
- **WHEN** a pass file has `hang_from=run` without `hang_after=`, or with `run=off`
- **THEN** the runner refuses it

## ADDED Requirements

### Requirement: A crashing program ends its session by the crash detection in the normal run
A test that only compiles (`run=off`) SHALL have no silence check. A test whose program is silent for longer SHALL set its own limit (`; @pass hang_after=N`). A program that crashes SHALL end its session by the crash detection (`testing/crash-detection`) with the observation `crash`, before the silence ends it. The verdict of every bug-orig test SHALL be the same as with the time limit alone, its recorded observation migrated from `timeout` to `crash` where the wait was a crash.

#### Scenario: A real hang
- **WHEN** the program of an open bug loops without a crash
- **THEN** the session ends after the silence with `timeout`, as before

#### Scenario: A compile-only test
- **WHEN** a test has `run=off` and its compile is silent for a long time
- **THEN** the session is not ended early

### Requirement: The observation names a crash
The observation of a bug-orig test of the old form (`[session]`) SHALL
accept `crash` beside `done`, `timeout` and `halt`, and that of a TED
bug-orig test SHALL accept `CRASH` beside `OK`, `FAIL`, `TIMEOUT` and
`HALT`; a recorded observation and a live one that differ only in
`timeout` against `crash` SHALL differ.

#### Scenario: A TED original that crashes
- **WHEN** the recorded `ID.orig` of a TED bug-orig test says `CRASH` and C5 crashes the same way
- **THEN** the verdict is REPRODUCED

#### Scenario: An old record
- **WHEN** an `ID.orig` still says `TIMEOUT` and the session now ends with a crash
- **THEN** the verdict is DIFFERS, naming both observations

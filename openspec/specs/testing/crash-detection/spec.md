# testing/crash-detection Specification

## Purpose
Ends an emulator session soon after its program crashed, instead of at
the hang check or the time limit, and records what crashed, so that the
test runs wait less and the tests can name the crash.

## Requirements

### Requirement: Exceptions are watched before the job may run
Every emulator session SHALL watch the exceptions of the vectors 2 to 7,
10 and 11 from before its job can start: after a restore before the job
is handed to the machine, in a booted session from the boot on. A stop
before the job has started SHALL be continued without a record. Vector 8
and the trap vectors SHALL NOT be watched.

#### Scenario: A restored session
- **WHEN** a session restores a snapshot and its job divides by zero in the first instruction
- **THEN** the division is recorded as a crash with vector 5

#### Scenario: The CPU detection of a cold boot
- **WHEN** a cold session on a 68000 machine boots and the system's CPU detection raises an illegal-instruction exception
- **THEN** the session continues, records nothing and runs its job

### Requirement: An untrapped exception is a crash
A watched exception SHALL count as a crash if it happened in supervisor
mode or if the current task's trap code lies in the Kickstart ROM. An
exception whose task has a trap code in RAM SHALL be continued without a
record: the program handles it.

#### Scenario: A division by zero in a CLI program
- **WHEN** a program started from the shell divides by zero without a handler of its own
- **THEN** the session records a crash with vector 5 and the program's task

#### Scenario: A program with its own handler
- **WHEN** a program installs its own trap code and raises an address error it handles
- **THEN** the session records no crash and ends as it would without the check

### Requirement: A dead-end alert is a crash
Once a second the session SHALL read exec's last alert and the long at
address 0, and SHALL count as a crash a change of them since the job
started whose alert code has bit 31 set or is below `$100`.

#### Scenario: Software Failure of a corrupted free list
- **WHEN** the job's program frees memory twice and exec raises the alert `$81000005`
- **THEN** the session records a crash with that alert code

#### Scenario: An alert from before the job
- **WHEN** a restored state already holds a last alert and the job runs without one
- **THEN** no crash is recorded

### Requirement: A recoverable alert ends a session only by opt-in
A recoverable alert (bit 31 clear, a code from `$100`) SHALL NOT end a
session unless the session is started with the setting that every alert
ends it; with it, it SHALL be recorded and end the session like a crash.

#### Scenario: Without the setting
- **WHEN** a job raises the recoverable alert `$0100000F` and the session has no such setting
- **THEN** the session goes on to its own end

#### Scenario: With the setting
- **WHEN** the same job runs in a session started with the setting
- **THEN** the session ends with the state `crash` and the alert code `$0100000F`

### Requirement: The session ends after a grace
After the first crash the machine SHALL run on for a grace, by default
about 2 seconds, settable per session; then the session SHALL end with
the state `crash`. If the job ends within the grace, the state SHALL be
`done` with the crash kept. A time limit, hang or halt within the grace
SHALL give `crash`.

#### Scenario: The requester is still seen
- **WHEN** a program crashes and the system shows "Software Failure" within the grace
- **THEN** the session ends with `crash` and its output holds the requester's line

#### Scenario: The job ends in the grace
- **WHEN** a child process crashes and the job's script ends one second later
- **THEN** the session ends `done` and its crash is still recorded

### Requirement: A crash is recorded
A session with a crash SHALL give its runner the vector or alert code,
the PC, the task's name and, for a bus or address error, the fault
address of the first crash; its `@stat` line SHALL say `end=crash`, and
with the state of a timed out session kept, `timeout.txt` SHALL hold the
record.

#### Scenario: An address error on a 68000
- **WHEN** a program on the a500 reads a word from address 1
- **THEN** the record has vector 3 and fault address 1, and the `@stat` line has `end=crash`

#### Scenario: The statistics read it
- **WHEN** `testinfo stats` reads JUnit files with `@stat` lines of `end=crash`
- **THEN** it counts them as crashes, not as timeouts, and reports no broken line

### Requirement: The check can be switched off per session
A session started without the check SHALL watch no exception and poll
no alert, and SHALL end as before: `done`, `timeout`, `halt`, `exited`
or `failed`.

#### Scenario: A test that needs the job after a crash
- **WHEN** a session without the check runs a program that crashes in a child process while the job goes on
- **THEN** the session ends when its job ends, as before the check existed

### Requirement: An emulator without the exception mask is refused
A session that cannot arm the exception check SHALL end with the state
`failed` and a message naming the reply and the Amiberry version the
check needs, instead of running without the check.

#### Scenario: A refused mask
- **WHEN** Amiberry answers the request for the exception mask with an error
- **THEN** the session fails, and its message names Amiberry 8.5

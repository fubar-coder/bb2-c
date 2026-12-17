# testing/memory-measurement Specification

## Purpose

A repeatable measurement of the free memory and of the compile time of
blitz2 and TED on a 1 MB A500, the port's free memory judged against
reference values of its own, so that a change that costs memory is seen
and taken over deliberately.

## Requirements

### Requirement: Free memory sampled on the 1 MB A500
A measurement SHALL run on the A500 machine (68000, Kickstart 1.3) with
512 KB chip and 512 KB slow memory with the port's `blitz2`, `ted`,
`acidlibs`, `deflibs`, started from the CLI with the test source and a
fixed stack, and SHALL write free memory samples (total, chip, fast, the
largest blocks) to a report.

The test sources SHALL be the committed `memsrc.bas` and the CD's
`BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2`, whose `.XTRA` copy names a RAM
path as the executable path (the CD file stays unchanged).

#### Scenario: The points sampled
- **WHEN** the measurement runs
- **THEN** the report holds the samples after boot, after the start without a source, after the start with the source loaded, at the lowest point of the compile and after CREATE EXECUTABLE, for each test source

### Requirement: The reference values are committed
The reference values SHALL be committed in one file, per test source the
port's measured total free memory (chip and fast together, in bytes)
after the start with the source loaded and after CREATE EXECUTABLE, with
one tolerance of 256 bytes for all of them. The file SHALL name the
build that set the values. A change that frees memory SHALL raise the
values it frees in the same commit; a change that costs more memory than
the tolerance SHALL lower them, a decision named in its commit message.

#### Scenario: A change that frees memory
- **WHEN** a change gives the port more free memory at a point than the tolerance above its reference value
- **THEN** the test reports it and the change raises that reference value in the same commit

### Requirement: The criterion is judged
A test SHALL fail, for each test source, when the port's total free
memory after the start with the source loaded or after CREATE EXECUTABLE
is more than the tolerance below its reference value, or when the port's
compile does not finish. The original BB2 is not judged. The lowest
point of the compile SHALL be logged, not judged. It needs the CD and
carries the label `originals`.

#### Scenario: The criterion missed
- **WHEN** the port has more than 256 bytes less free memory than its reference value after CREATE EXECUTABLE of a source
- **THEN** the test fails and names the source, the point, the reference value and the difference in KB and bytes

#### Scenario: Within the tolerance
- **WHEN** the port has less free memory than its reference value at a point, but no more than 256 bytes less
- **THEN** the test passes

### Requirement: A missed criterion is a regression or a lowered value
A missed criterion SHALL be either fixed before the change is merged or
taken over by lowering the reference value, as the requirement "The
reference values are committed" says; the test carries no `bug-port`
label for it.

#### Scenario: Memory taken over deliberately
- **WHEN** a change costs more memory than the tolerance and is kept
- **THEN** its commit lowers the reference values to the new measurement and names that in its message, and the test passes

### Requirement: Driver and source are committed
The measuring driver SHALL be a committed C program built with the Amiga
toolchain, and the test source SHALL be committed.

#### Scenario: A fresh clone
- **WHEN** the measurement is built in a fresh clone with the CD fetched
- **THEN** it runs without any file outside the repository and the CD

### Requirement: Compile time from floppy and from hard disk
The driver SHALL measure in emulated time the start and CREATE
EXECUTABLE with the files on an ADF in `DF0:` (real drive speed) and on
a hard file, for the port and for the `prev` build; the result is
reported, not judged.

#### Scenario: Floppy
- **WHEN** the measurement runs with `Blitz2:` on the ADF in `DF0:`
- **THEN** the report gives the start and compile times of the port and of the prev build in seconds of emulated time

# testing/memory-measurement Specification

## Purpose

A repeatable measurement of the free memory and of the compile time of
blitz2 and TED on a 1 MB A500, the port against the original BB2 2.10,
so that the memory criterion of the first release can be checked after
every change that affects it.

## Requirements

### Requirement: Free memory sampled on the 1 MB A500
A measurement SHALL run on the A500 machine (68000, Kickstart 1.3) with
512 KB chip and 512 KB slow memory, once with the port's `blitz2`,
`ted`, `acidlibs`, `deflibs` and once with the original BB2 2.10 from
the CD, both started from the CLI with the same test source and stack,
and SHALL write free memory samples (total, chip, fast, the
largest blocks) to a report.

The test sources SHALL be the committed `memsrc.bas` and the CD's
`BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2`, whose `.XTRA` copy names a RAM
path as the executable path (the CD file stays unchanged).

#### Scenario: The points sampled
- **WHEN** the measurement runs
- **THEN** the report holds the samples after boot, after the start without a source, after the start with the source loaded, at the lowest point of the compile and after CREATE EXECUTABLE, for both

### Requirement: The criterion is judged
A test SHALL fail, for each test source, when the port has less free
memory than the original after the start with the source loaded or after
CREATE EXECUTABLE, or when the port's compile does not finish. The
lowest point of the compile SHALL be logged, not judged. It needs the CD and carries the
label `originals`.

#### Scenario: The criterion missed
- **WHEN** the port has less free memory than the original after CREATE EXECUTABLE of a source
- **THEN** the test fails and names the source, the point and the difference in KB

### Requirement: A missed criterion is a known defect
While the port misses the criterion, the test SHALL carry the label
`bug-port` with an issue (tests/README.md, "bug-port tests") and lose it
with the change that meets the criterion.

#### Scenario: Not yet met
- **WHEN** the port misses the criterion after this change
- **THEN** the test fails under `ctest --preset bug-orig -L bug-port` and is not in `all`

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

# compiler/routine-linking Specification

## Purpose

Which parts of a library blitz2 links into a program: the used units of a
library that carries a unit table (compilerlib), every other library
whole, and what that guarantees for size, runtime error checking, "make
smallest code" and direct mode.

## Requirements

### Requirement: Only the used units of compilerlib are linked
A program SHALL contain of compilerlib only the units that hold an entry
the program calls and the units these reference, each once, and nothing
of compilerlib when it calls none. A unit is a range of the library's
code or data that the build lists in the library's unit table.

#### Scenario: One routine
- **WHEN** a program's only compilerlib call is `q48divq` (a 48.16 division under a Quick)
- **THEN** its executable contains the unit of the 48.16 divisions and no other byte of compilerlib

#### Scenario: Two calls of one unit
- **WHEN** a program calls `qmxns` in two statements
- **THEN** both calls go to the one copy of its unit

#### Scenario: No call
- **WHEN** a program uses no compilerlib routine
- **THEN** its executable is byte-identical to the one the previous blitz2 writes

### Requirement: Libraries without a unit table are linked whole
A library without a unit table (every library of `acidlibs`, `deflibs`,
the CD's, AmiBlitz3's, RWE's and the userlibs) SHALL be linked as before,
byte for byte:
its whole code, without the error check area when runtime error checking
is off.

#### Scenario: A program without compilerlib
- **WHEN** a corpus program that calls no compilerlib routine is compiled with the CD's libraries and with the port's
- **THEN** both executables are byte-identical to the previous blitz2's

### Requirement: The values and the run do not change
A program SHALL compute, output and report exactly what it did when the
whole of compilerlib was linked: values, errors and their line info,
label addresses and Data.

#### Scenario: The test runs
- **WHEN** the tests of the presets `all` and `bug-orig` run after the change
- **THEN** every result is the same as with the prev build; only executables that use compilerlib differ in bytes

### Requirement: No executable grows
An executable SHALL NOT be larger than the one the previous blitz2 writes
from the same source and options.

#### Scenario: The size gate
- **WHEN** the prev comparison runs with `PREV_NOTLARGER` on and `PREV_GROW` empty
- **THEN** it passes

### Requirement: Error checks are linked only with runtime error checking
A compilerlib error check routine SHALL be linked only into a program
compiled with runtime error checking that calls an entry with that check,
and it SHALL report the error as before.

#### Scenario: Division by zero with runtime error checking
- **WHEN** a program with runtime error checking divides a 48.16 value by 0 through `q48divq`
- **THEN** it stops with the same error as before, and the executable contains the error check unit

#### Scenario: Without runtime error checking
- **WHEN** the same program is compiled without runtime error checking
- **THEN** its executable contains no error check unit of compilerlib

### Requirement: "Make smallest code" measures what it writes
With "make smallest code", the measuring pass SHALL measure the same
library area as the pass that writes the executable.

#### Scenario: The size check
- **WHEN** a program that calls compilerlib routines is compiled with "make smallest code" and `BLITZ2_SIZECHECK` on
- **THEN** the size check reports no difference

### Requirement: Direct mode reaches every compilerlib routine of a used library
After a compile of a program that uses compilerlib, a direct mode line
that calls a compilerlib routine SHALL run it, also when the program did
not link that routine's unit.

#### Scenario: A routine the program did not link
- **WHEN** a program that calls only `q48divq` is run from the editor and a direct mode line then multiplies two Quicks with fractions
- **THEN** the line prints the product as with the previous blitz2

#### Scenario: A program without compilerlib
- **WHEN** a program that calls no compilerlib routine is run and a direct mode line needs one
- **THEN** the line gives "Library not Available in Direct Mode", as before

### Requirement: A unit brings the units it references
When a unit is linked, every unit it references SHALL be linked too,
each once, also through a chain or a cycle, and every reference SHALL
address the linked copy of its target. The test library's placement on
the host proves it; no compiler of the tree links the test library.

#### Scenario: A chain
- **WHEN** the host test places only the unit of the test library's entry `UnitChain`, which calls a second unit that calls a third
- **THEN** exactly those three units are placed and each reference between them holds the address of its target's copy

#### Scenario: A shared helper
- **WHEN** the host test places the units of `UnitH1` and `UnitH2`, which both call one helper unit
- **THEN** the helper unit is placed once and both references to it hold its address

#### Scenario: A cycle
- **WHEN** the host test places the unit of `UnitCyc`, whose two units call each other
- **THEN** each of the two units is placed once and both references hold the other's address

#### Scenario: Shared data
- **WHEN** the host test places the units of `UnitCount` and `UnitGet`
- **THEN** their data unit is placed once and both entries' references to it hold its address

#### Scenario: An error check that calls a normal unit
- **WHEN** the host test places the error check unit of `UnitDiv`, which calls a helper unit of the normal code
- **THEN** the helper unit is placed with it

### Requirement: The unit table is written and checked in the build
The build SHALL write a library's unit table in the build step of the
library, from the sections and relocations of its objects, and SHALL
check it there; a failed check means the library is not built. Only
compilerlib and the test library of the host tests get a table, the file
`NAME.lunits`.

#### Scenario: compilerlib as built
- **WHEN** the project builds
- **THEN** compilerlib's table passes the check and blitz2 embeds it

#### Scenario: No other library
- **WHEN** the project builds
- **THEN** no library of `acidlibs`, `deflibs` or the userlibs gets a unit table and their files are byte-identical to the previous build's

### Requirement: The check refuses what linking by units cannot handle
The check SHALL refuse a library whose units do not cover its code, whose
token entry lies outside a unit, whose unit crosses the start of the error
check area, whose sections reference each other PC-relative, whose
relocations differ from the library file's, that references its header or
another library's token, that references the error check area from normal
code, or that has init, finit, max-block or `!libfin` handlers or inline
entries, naming the unit and the reference.

#### Scenario: A PC-relative reference across units
- **WHEN** the build is given a test library whose routine branches PC-relative into another section
- **THEN** the build step fails and names the routine and the target

#### Scenario: A relocation missing from the table
- **WHEN** the check is given a table that lacks one of the library file's relocations
- **THEN** it fails and names the relocation's offset

### Requirement: A table that does not match its library is ignored
A unit table SHALL name the library number, the length of the library's
code and its CRC-32. A loader SHALL ignore a table that does not match
the library it is given and link that library whole. For the embedded
compilerlib the build SHALL refuse to embed a table that does not match
`compilerlib.big`. blitz2 SHALL NOT compute the CRC over a library's
code at run time; it compares stored values only (for the embedded
compilerlib: number and length).

#### Scenario: A stale table
- **WHEN** a library file is rebuilt with other code and its old table is given to a loader
- **THEN** the loader ignores the table and links the library whole

#### Scenario: A mismatching pair in the build
- **WHEN** the build's embed check is given compilerlib's library and a table written for other code
- **THEN** the build step fails and names the mismatch

### Requirement: The table holds only what any assembler can give
A unit table SHALL hold only unit ranges, flags and the references
between units (the place of a long and its target unit), so that a
table written by blitz2 for a library assembled from BB2 source has the
same format as one written from a C build.

#### Scenario: The format
- **WHEN** the format is read
- **THEN** it holds no section name, symbol or map data of the toolchain

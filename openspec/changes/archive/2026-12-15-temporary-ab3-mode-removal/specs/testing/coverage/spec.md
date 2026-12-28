# Spec Delta

## MODIFIED Requirements

### Requirement: Coverage variants of the compilers
A separate coverage configuration SHALL build `blitz2` with every function call recorded. The variants SHALL generate byte-identical executables for the same source and options as the normal compilers, except for bytes that depend on where the compiler's own memory lies (the editor line references behind the runtime error checks' traps, padding the compiler does not write), as the corpus runner already masks them, SHALL run on Kickstart 1.3 like them, and SHALL keep base-relative addressing. The normal configuration's programs, libraries and checks SHALL NOT change.

#### Scenario: Same output
- **WHEN** a source of the corpus is compiled once with `blitz2` and once with its coverage variant
- **THEN** the two executables are byte-identical

#### Scenario: Normal build unchanged
- **WHEN** the normal configuration is built before and after this change
- **THEN** `blitz2`, TED and all library files are byte-identical

#### Scenario: Kickstart 1.3
- **WHEN** a test on the A500 machine (Kickstart 1.3) runs the coverage variant of `blitz2`
- **THEN** it compiles as the normal `blitz2` does and leaves its coverage data

### Requirement: Collecting the data of an emulator test
In the coverage configuration every emulator test that runs a compiler SHALL create the coverage directory before the run and SHALL copy the coverage files back to the test's work directory on the host afterwards, one set per ctest test.

#### Scenario: A coverage test run
- **WHEN** the coverage test preset runs the corpus tests
- **THEN** each of these tests leaves its compilers' coverage files in its work directory

### Requirement: Functions named by the map files
The coverage of a compiler SHALL be read as functions: each recorded address SHALL be mapped to the function containing it with the symbols of the program's link map.

#### Scenario: Reading a coverage file
- **WHEN** the coverage file of a test that compiled one program is read with the map of `blitz2-compiler`
- **THEN** the result names functions of `programs/blitz2/src` (for example the parser's and the code generator's), each once


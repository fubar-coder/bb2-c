# Spec Delta

## MODIFIED Requirements

### Requirement: Coverage of each test as lcov
A full run of the coverage configuration SHALL leave the coverage of every test as an lcov tracefile in the build directory (one file per test, named after the test; `TN:` holds the test's name in the form lcov accepts, every character other than `A-Z`, `a-z`, `0-9` and `_` replaced by `_`), plus a merged tracefile of all tests and a record of the commit the run was made from. Each function a test executed SHALL appear with its source file, its first and last line where known (`FN:first,last,name`) and its hit count (`FNDA`); line and branch counts (`DA`, `BRDA`) SHALL be included where the source of the data gives them. The files SHALL NOT be checked in.

#### Scenario: A function and its tests
- **WHEN** the tracefiles of a full coverage run are read for a function of the TED core that only one host test executes
- **THEN** exactly that test's tracefile lists the function with a hit count above 0

#### Scenario: Compiler functions
- **WHEN** the tracefile of a test that compiled a program with the coverage variant of `blitz2-compiler` is read
- **THEN** it lists the executed functions of `programs/blitz2/src` with their line ranges and no line counts: the only line record of such a function is one `DA` on its first line holding the function's count (its entry, so that lcov's reports show the file), none for its other lines

#### Scenario: Readable by lcov tools
- **WHEN** the merged tracefile is given to `genhtml`
- **THEN** it produces a report without errors

#### Scenario: Origin of the data
- **WHEN** the coverage data is read
- **THEN** the commit of the sources it was made from is known


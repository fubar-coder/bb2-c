# Spec Delta

## Purpose

Lets a Blitz Basic 2 source be compiled from the shell with
`blitz2-compiler`, without the editor, to the same executable that
CREATE EXECUTABLE in the editor writes.

## ADDED Requirements

### Requirement: Compile a source to an executable
`blitz2-compiler -s SOURCE -e EXE` SHALL compile SOURCE in BB2 mode
with the options of its `.xtra` (the compiler's start options without
one) and write EXE as CREATE EXECUTABLE in the editor does; no window
SHALL open. The long forms `-source` and `-exe` SHALL be accepted.

#### Scenario: Same executable as from the editor
- **WHEN** a tokenised source with its `.xtra` is compiled with `blitz2-compiler -s prog.bb2 -e RAM:prog` and with CREATE EXECUTABLE in the editor
- **THEN** both executables are byte-identical, and the return code is 0

#### Scenario: ASCII source
- **WHEN** an ASCII source is compiled with `-s` and `-e`
- **THEN** it is tokenised as TED does when loading it, and the executable is the one TED's CREATE EXECUTABLE writes for it

### Requirement: Compile errors on the console
A compile error SHALL be printed on the console with the file name,
the line number and the compiler's message; no executable SHALL be
written and the return code SHALL be 10.

#### Scenario: Syntax error
- **WHEN** a source with a syntax error in line 12 is compiled
- **THEN** the console shows the file name, line 12 and "Syntax Error", no executable exists, and the return code is 10

#### Scenario: Out of memory during a compile
- **WHEN** an allocation of the compiler fails while a source is compiled
- **THEN** the compile ends, the console shows the file name, the line and "Out of Memory", no executable exists, and the return code is 10

### Requirement: Warnings on the console
A warning SHALL be printed on the console with the file name, the line
and the warning's name; a compile with warnings and no error SHALL end
with return code 5. `-w LIST` SHALL change the warnings shown and `-werr LIST` the warnings
that are errors from the source's setting; LIST SHALL be `all` or `none`
(the whole set), `NAME` (added) or `-NAME` (removed), comma-separated,
read left to right.

#### Scenario: A warning
- **WHEN** a source with a `Data.b` value that has a fraction is compiled
- **THEN** the console shows the warning with its name `datafrac`, the executable is written, and the return code is 5

### Requirement: Usage and argument errors
`-h` SHALL print the supported options with return code 0. A missing
`-s` or `-e`, a missing source file, `-mode` or any other unknown option
SHALL print a message and the usage and end with return code 20,
without compiling.

#### Scenario: Unknown option
- **WHEN** `blitz2-compiler -s prog.bb2 -e RAM:prog -mode ab3` is run
- **THEN** the console says that `-mode` is not supported, nothing is compiled, and the return code is 20

### Requirement: Release executables
With `-r` the executable SHALL be written without runtime error
checking and without the debugger, whatever the `.xtra` says.

#### Scenario: Release build
- **WHEN** a source whose `.xtra` has runtime error checking on is compiled with `-s`, `-e` and `-r`
- **THEN** the executable has no runtime error checks

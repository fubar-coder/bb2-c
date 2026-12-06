# compiler/command-line-compiler Specification

## Purpose

Lets a Blitz Basic 2 source be compiled from the shell with
`blitz2-compiler`, without the editor, to the same executable that
CREATE EXECUTABLE in the editor writes.

## Requirements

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
written and the return code SHALL be 10. An error inside an include
SHALL be printed with the include's name, as the compiler opened it,
and the include's line; inside a nested include with the innermost
include that has a line read.

#### Scenario: Syntax error
- **WHEN** a source with a syntax error in line 12 is compiled
- **THEN** the console shows the file name, line 12 and "Syntax Error", no executable exists, and the return code is 10

#### Scenario: Out of memory during a compile
- **WHEN** an allocation of the compiler fails while a source is compiled
- **THEN** the compile ends, the console shows the file name, the line and "Out of Memory", no executable exists, and the return code is 10

#### Scenario: Error inside an include
- **WHEN** a source includes a tokenised `inc.bb2` whose line 3 has a syntax error
- **THEN** the console shows `inc.bb2:3: Syntax Error`, not the line of the `INCLUDE` in the main source, no executable exists, and the return code is 10

#### Scenario: Error inside a nested include
- **WHEN** a source includes `outer.bb2`, which includes `inner.bb2` in its line 3, and line 3 of `inner.bb2` has a syntax error
- **THEN** the console shows `inner.bb2:3: Syntax Error`; an error in line 4 of `outer.bb2`, after `inner.bb2` has ended, is shown as `outer.bb2:4`

#### Scenario: Out of memory inside an include
- **WHEN** an allocation of the compiler fails while a line of an include is compiled
- **THEN** the console shows the include's name, its line and "Out of Memory", and the return code is 10

### Requirement: Warnings on the console
A warning SHALL be printed on the console with the file name, the line
and the warning's name (inside an include the include's name and line,
as an error's); a compile with warnings and no error SHALL end
with return code 5. `-w LIST` SHALL change the warnings shown and `-werr LIST` the warnings
that are errors from the source's setting; LIST SHALL be `all` or `none`
(the whole set), `NAME` (added) or `-NAME` (removed), comma-separated,
read left to right.

#### Scenario: A warning
- **WHEN** a source with a `Data.b` value that has a fraction is compiled
- **THEN** the console shows the warning with its name `datafrac`, the executable is written, and the return code is 5

#### Scenario: A warning inside an include
- **WHEN** a source includes `inc.bb2` whose line 3 has a `Data.b` value with a fraction
- **THEN** the console shows `inc.bb2:3: warning:` with the warning's text and its name `datafrac`, the executable is written, and the return code is 5

### Requirement: Includes of text
An `INCLUDE` of a file that is neither TED's tokenised form nor a BB22
source SHALL be tokenised as TED does when loading a source and then
compiled as that file tokenised; its messages SHALL be placed at its own
name and line. The editor's CREATE EXECUTABLE keeps the original's rule
that only tokenised files are included.

#### Scenario: Text include
- **WHEN** a source includes a text file `inc.bas` and is compiled with `-r`, and the same source with the same file tokenised as `inc.bb2` is compiled with `-r`
- **THEN** both executables are byte-identical

#### Scenario: Error inside a text include
- **WHEN** a source includes a text file `inc.bas` whose line 3 has a syntax error
- **THEN** the console shows `inc.bas:3: Syntax Error`, no executable exists, and the return code is 10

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

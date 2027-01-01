# Spec Delta

## MODIFIED Requirements

### Requirement: Compile errors on the console
A compile error SHALL be printed on the console with the file name,
the line number, `error`, the message's number (`compiler/message-numbers`) and the
compiler's message; no executable SHALL be
written and the return code SHALL be 10. An error inside an include
SHALL be printed with the include's name, as the compiler opened it,
and the include's line; inside a nested include with the innermost
include that has a line read.

#### Scenario: Syntax error
- **WHEN** a source with a syntax error in line 12 is compiled
- **THEN** the console shows the file name, line 12, `error BBE010` and "Syntax Error", no executable exists, and the return code is 10

#### Scenario: Out of memory during a compile
- **WHEN** an allocation of the compiler fails while a source is compiled
- **THEN** the compile ends, the console shows the file name, the line, `error BBE001` and "Out of Memory", no executable exists, and the return code is 10

#### Scenario: Error inside an include
- **WHEN** a source includes a tokenised `inc.bb2` whose line 3 has a syntax error
- **THEN** the console shows `inc.bb2:3: error BBE010: Syntax Error`, not the line of the `INCLUDE` in the main source, no executable exists, and the return code is 10

#### Scenario: Error inside a nested include
- **WHEN** a source includes `outer.bb2`, which includes `inner.bb2` in its line 3, and line 3 of `inner.bb2` has a syntax error
- **THEN** the console shows `inner.bb2:3: error BBE010: Syntax Error`; an error in line 4 of `outer.bb2`, after `inner.bb2` has ended, is shown as `outer.bb2:4`

#### Scenario: Out of memory inside an include
- **WHEN** an allocation of the compiler fails while a line of an include is compiled
- **THEN** the console shows the include's name, its line, `error BBE001` and "Out of Memory", and the return code is 10

### Requirement: Warnings on the console
A warning SHALL be printed with the file name, the line and its number
(inside an include the include's name and line, as an error's); a compile
with warnings and no error SHALL end with return code 5. `-w LIST` SHALL
change the warnings shown, `-werr LIST` those that are errors, from the
source's setting. LIST SHALL be `all`, `none`, `ITEM` (added) or `-ITEM`
(removed), comma-separated, read left to right. ITEM SHALL be a warning's
number (`BBW007`) or name (`longwrap`), in any case.

#### Scenario: A warning
- **WHEN** a source with a `Data.b` value that has a fraction is compiled
- **THEN** the console shows the warning with its number `BBW008`, the executable is written, and the return code is 5

#### Scenario: A warning inside an include
- **WHEN** a source includes `inc.bb2` whose line 3 has a `Data.b` value with a fraction
- **THEN** the console shows `inc.bb2:3: warning BBW008:` with the warning's text, the executable is written, and the return code is 5

#### Scenario: A warning chosen by its number
- **WHEN** a source that gives `BBW002` and `BBW008` is compiled with `-w all,-BBW008`, and again with `-w all,-datafrac`
- **THEN** both runs show `BBW002` and not `BBW008`

#### Scenario: A warning that is an error
- **WHEN** line 2 of `prog.bas` gives `BBW002` and it is compiled with `-werr BBW002`
- **THEN** the console shows `prog.bas:2: error BBW002: Whole division keeps its fraction`, and the return code is 10

#### Scenario: A number that no warning has
- **WHEN** a source is compiled with `-w BBW999`
- **THEN** the console names `BBW999` as an unknown warning, nothing is compiled, and the return code is 20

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
- **THEN** the console shows `inc.bas:3: error BBE010: Syntax Error`, no executable exists, and the return code is 10

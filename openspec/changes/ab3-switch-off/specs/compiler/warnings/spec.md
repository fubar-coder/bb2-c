# Spec Delta

## MODIFIED Requirements

### Requirement: The user sees a warning
In the editor an enabled warning SHALL be shown through the editor's message requester with the prefix `Warning: `, without aborting the compile or the load. In a command-line run (`blitz2-compiler -s ... -e ...`) it SHALL be printed on the console as `SOURCE: warning: MESSAGE [NAME]` (with `:LINE` after the source name when it has a line).

#### Scenario: Editor
- **WHEN** a warning is raised outside a compile
- **THEN** the requester shows `Warning: MESSAGE`; after OK the load goes on

#### Scenario: Command line
- **WHEN** a source with clashing residents is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas: warning: Clash in Residents: #NAME (...) [resclash]`, the executable is written and the return code is 5

### Requirement: The texts of the type warnings
The type warnings SHALL have these texts: `divfrac` `Whole division keeps its fraction`, `divquick` `Whole division beside a Quick keeps its fraction`, `floattop` `Quick operation computed in Float`, `shiftfrac` `Whole shift computed with fraction bits`, `shiftwrap` `Left shift wraps instead of saturating`.

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `x.q=q LSL 2` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Left shift wraps instead of saturating [shiftwrap]`

### Requirement: Where the type warnings are shown
In the editor, the warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac` and `quickwrap` SHALL NOT be shown (no requester) until a non-blocking display of the compiler's warnings in the editor is specified. On the console every place SHALL be printed, as `SOURCE:LINE: warning: MESSAGE [NAME]`. A type warning that is an error (setting ERRORS, `-werr`) stops the compile in both.

#### Scenario: Many places in the editor
- **WHEN** a source with 10 places of `divfrac` is compiled in the editor with warnings on
- **THEN** no requester names a type warning and the executable is written

#### Scenario: Many places on the console
- **WHEN** the same source is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows 10 warning lines, the executable is written and the return code is 5

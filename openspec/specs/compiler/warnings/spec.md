# compiler/warnings Specification

## Purpose
Gives the compiler a warning level below an error: a condition the user
should know about that does not stop the compile or change its result.
Every warning has a name and can be disabled or turned into an error.

## Requirements

### Requirement: Named warnings, enabled and error sets
Every warning SHALL have a name (the first: `resclash`). The compiler SHALL keep two sets of warnings: the enabled warnings and the warnings that are errors; a disabled warning SHALL never be an error. Without a setting all warnings SHALL be enabled and none SHALL be an error.

#### Scenario: Disabled warning
- **WHEN** a condition that warns is met and its warning is disabled
- **THEN** nothing is shown and the compile or load goes on as without the check

#### Scenario: Disabled and error
- **WHEN** a warning is in the error set but not enabled
- **THEN** it is silent, not an error

### Requirement: A warning does not stop the compile
An enabled warning that is not an error SHALL be shown to the user and the compile or the load of the options SHALL go on; a warning SHALL NOT change the executable, the `.xtra` files or any other result. In direct mode (calculator) warnings SHALL be silent, as errors are.

#### Scenario: Warning, compile goes on
- **WHEN** a source is compiled whose residents give an enabled warning that is not an error
- **THEN** the warning is shown, the compile finishes and the executable is the same as without the check

### Requirement: A warning can be an error
A warning in the error set SHALL behave exactly as an error with the same text: the same requester, the same line, the same abort.

#### Scenario: Warning that is an error
- **WHEN** a condition that warns is met and its warning is enabled and in the error set
- **THEN** the compiler reports the same message as an error and stops as for an error

### Requirement: The editor's setting
The editor's second options requester SHALL have one setting for all warnings with three states: off (none enabled), on (all enabled, none an error) and errors (all enabled, all errors). A click SHALL step it off, on, errors, off; Cancel SHALL restore it with the other options.

#### Scenario: Stepping the setting
- **WHEN** the setting shows ON and the user clicks it
- **THEN** it shows ERRORS; after OK warnings are errors for the source

### Requirement: The setting is stored without changing the .xtra format
The setting SHALL be stored in the `.xtra` file in the word that was unused before (offset +24): `$0080` on, `$0000` off, `$0180` errors (read by bits: bit 7 clear is off, bits 7 and 8 set is errors). The `.xtra` file of a source whose setting is untouched SHALL be saved byte-identical.

#### Scenario: Old .xtra files
- **WHEN** a source with an `.xtra` written before this change (the word is `$0080`) is loaded
- **THEN** the setting is on, and saving it writes the same file

### Requirement: The user sees a warning
In the editor an enabled warning SHALL be shown through the editor's message requester with the prefix `Warning: `, without aborting the compile or the load. In a command-line run (`blitz2-compiler -s ... -e ...`) it SHALL be printed on the console as `SOURCE: warning: MESSAGE [NAME]` (with `:LINE` after the source name when it has a line).

#### Scenario: Editor
- **WHEN** a warning is raised outside a compile
- **THEN** the requester shows `Warning: MESSAGE`; after OK the load goes on

#### Scenario: Command line
- **WHEN** a source with clashing residents is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas: warning: Clash in Residents: #NAME (...) [resclash]`, the executable is written and the return code is 5

### Requirement: Clashing resident constants warn
After the residents are loaded, a constant name defined more than once in the residents with a value different from its first definition SHALL give the warning `resclash` with the text `Clash in Residents: #NAME`, once per name, at most 8 names followed by one `Clash in Residents: N more`; a name defined again with the same value SHALL NOT warn. The first definition SHALL stay the one the compiler uses. Types and macros SHALL keep the error "Clash in Residents".

#### Scenario: Two residents, different values
- **WHEN** one resident defines `#c=1` and another `#c=2`
- **THEN** one warning `Clash in Residents: #c` is shown and the program using `#c` gets 1

#### Scenario: Same value
- **WHEN** two residents both define `#c=1`
- **THEN** no message is shown

#### Scenario: Many clashes
- **WHEN** two residents define 10 constants with the same names and different values
- **THEN** 8 warnings name the first 8 constants and one says `Clash in Residents: 2 more`

#### Scenario: Clash as an error
- **WHEN** the same residents as in the first scenario are loaded with `resclash` as an error
- **THEN** "Clash in Residents: #c" is an error, the residents are dropped as for a clashing type, and no `#c` is defined

### Requirement: The type exceptions warn
Each place where a type exception of `compiler/expression-types` gives another type or conversion than the standard rules SHALL give that exception's warning, also where the value is the same, in both modes: `divfrac` (the whole-division exception), `divquick` (a whole division beside a Quick), `floattop` (the top operation under a Float destination), `shiftfrac` (the shift exception), `shiftwrap` (the left-shift wrap of a Quick left operand). The standard rules SHALL NOT warn; the left-shift wrap of a whole left operand is the conversion of a whole value to a Quick and SHALL NOT give `shiftwrap`.

#### Scenario: A whole division under a Quick destination
- **WHEN** a source evaluates `x.q=w/9` with `w.w=200` and `y.q=4/2`
- **THEN** each line gives the warning `divfrac`, and the executable is the same as with the warning disabled

#### Scenario: A typed parameter and no destination
- **WHEN** a source with `Statement pq{x.q}` calls `pq{1/16}` and executes `NPrint q+w/2`
- **THEN** the first line gives `divfrac` and the second `divquick`

#### Scenario: No exception
- **WHEN** a source evaluates `r.l=w/9` and executes `NPrint w+v`
- **THEN** no warning is given

#### Scenario: A shift under a Quick destination
- **WHEN** a source evaluates `x.q=1 LSR 7`, `z.q=q LSL 2` with a Quick variable `q` and `y.q=w LSL 4` with a Word variable `w`
- **THEN** the first line gives `shiftfrac`, the second `shiftwrap` and the third none

### Requirement: The texts of the type warnings
The type warnings SHALL have these texts: `divfrac` `Whole division keeps its fraction`, `divquick` `Whole division beside a Quick keeps its fraction`, `floattop` `Quick operation computed in Float`, `shiftfrac` `Whole shift computed with fraction bits`, `shiftwrap` `Left shift wraps instead of saturating`.

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `x.q=q LSL 2` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Left shift wraps instead of saturating [shiftwrap]`

### Requirement: A Float conversion that wraps warns
A conversion of a Float to a Long that the compiler can tell at compile time wraps beyond the Long range SHALL give the warning `longwrap` with the text `Float beyond the Long range wraps`; a conversion known only at run time SHALL NOT warn.

#### Scenario: A constant beyond the Long range
- **WHEN** a source evaluates `r.l=1e10` and `s.l=f` with a Float variable `f`
- **THEN** the first line gives `longwrap`, the second gives none

### Requirement: A Data.b value with a fraction warns
A `Data.b` value with a point whose fraction is not zero SHALL give the warning `datafrac` with the text `Fraction of a Data.b value discarded`.

#### Scenario: Data.b values
- **WHEN** a source contains `Data.b -1.5,1.0`
- **THEN** one warning `datafrac` is given, for -1.5

### Requirement: A whole constant that wraps in a Quick warns
A whole constant expression converted to a Quick whose value loses bits in the wrap SHALL give the warning `quickwrap` with the text `Whole constant wraps in a Quick`: of `$` or `%` patterns only beyond -32768..65535, any other beyond -32768..32767. A `#` constant whose value comes only from `$` and `%` constants (and such `#` constants) SHALL count as a pattern, any other `#` constant as decimal. A value known only at run time SHALL NOT give it.

#### Scenario: A left shift at the top
- **WHEN** a source evaluates `y.q=1 LSL 16` and `y=w LSL 4` with a Word variable `w`
- **THEN** the first line gives `quickwrap` only, the second none

#### Scenario: `#` constants
- **WHEN** a source defines `#HIRES=$8000`, `#BIG=$10000`, `#D=40000` and `#M=$7FFF+1` and evaluates `fl.q=#HIRES`, `fl=#BIG`, `fl=#D` and `fl=#M`
- **THEN** the first line gives no warning and each of the others `quickwrap`

#### Scenario: `#` constants of a resident
- **WHEN** a resident defines `#HIRES=$8000`, `#BIG=$10000` and `#D=40000` and a source evaluates `fl.q=#HIRES`, `fl=#D` and `fl=#BIG`
- **THEN** the first two lines give no warning and the third `quickwrap`

#### Scenario: Constants that lose bits
- **WHEN** a source evaluates `fl.q=$10000`, `fl=40000` and `fl=32768`
- **THEN** each line gives `quickwrap`

#### Scenario: Patterns of 16 bits and run-time values
- **WHEN** a source evaluates `fl.q=$8000`, `fl=$FFFF` and `mx.q=w AND $fffc` with a Word variable `w`
- **THEN** no warning is given

### Requirement: Where the type warnings are shown
In the editor, the warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac`, `quickwrap` and `constfrac` SHALL NOT be shown (no requester) until a non-blocking display of the compiler's warnings in the editor is specified. On the console every place SHALL be printed, as `SOURCE:LINE: warning: MESSAGE [NAME]`. A type warning that is an error (setting ERRORS, `-werr`) stops the compile in both.

#### Scenario: Many places in the editor
- **WHEN** a source with 10 places of `divfrac` is compiled in the editor with warnings on
- **THEN** no requester names a type warning and the executable is written

#### Scenario: Many places on the console
- **WHEN** the same source is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows 10 warning lines, the executable is written and the return code is 5

### Requirement: A fraction cut from a constant warns
A constant with a point that is taken as a Quick variable of its value where a whole number is wanted (the count of a shift, an operand of `AND`, `OR`, `EOR`, `&`, `|`, `NOT`, an operand or bit number of `BitTst`, `BitSet`, `BitClr`, `BitChg`; a constant expression with a fraction too; requirements "A shift count is a whole number" and "Bit operators take the whole part of a fraction" of `compiler/expression-types`) and whose fraction is not 0 SHALL give the warning `constfrac` with the text `Fraction of a constant discarded`. A fraction of 0 (`b LSL 2.0`), a shifted operand (it keeps its fraction bits; the user: "Nur wo etwas wegfällt (Recommended)") and a value known only at run time SHALL NOT give it. An expression SHALL give it once, however many of its constants lose a fraction. The warning SHALL NOT change the executable.

#### Scenario: A count and an operand with a fraction
- **WHEN** a source evaluates `r.l=b LSL 1.5` and `s.l=b AND 2.5` with `b.b=3`
- **THEN** each line gives `constfrac`, and the executable is the same as with the warning disabled

#### Scenario: No fraction cut
- **WHEN** a source evaluates `r.l=b LSL 2.0`, `s.l=1.5 LSL b` and `t.l=b AND q` with a Quick variable `q`
- **THEN** no warning is given

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `r.l=b LSL 1.5` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Fraction of a constant discarded [constfrac]`

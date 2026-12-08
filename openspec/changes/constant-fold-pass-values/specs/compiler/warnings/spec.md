## ADDED Requirements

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

## MODIFIED Requirements

### Requirement: Where the type warnings are shown
In the editor, the warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac`, `quickwrap` and `constfrac` SHALL NOT be shown (no requester) until a non-blocking display of the compiler's warnings in the editor is specified. On the console every place SHALL be printed, as `SOURCE:LINE: warning: MESSAGE [NAME]`. A type warning that is an error (setting ERRORS, `-werr`) stops the compile in both.

#### Scenario: Many places in the editor
- **WHEN** a source with 10 places of `divfrac` is compiled in the editor with warnings on
- **THEN** no requester names a type warning and the executable is written

#### Scenario: Many places on the console
- **WHEN** the same source is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows 10 warning lines, the executable is written and the return code is 5

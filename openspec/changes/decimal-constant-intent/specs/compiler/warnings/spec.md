## ADDED Requirements

### Requirement: A decimal constant that wraps to 32 bits warns
A decimal calculation of whole constants whose value is beyond the Long range and that keeps its low 32 bits where a whole value is needed (requirement "A decimal constant calculation beyond the Long range keeps its exact value" of `compiler/expression-types`: a Long, Word or Byte destination or typed parameter, a `#` constant at its definition, the value of a `CNIF` condition, a `Dc` value, the count of `Dcb`, an operand of the inline assembler, a `~` constant, an array index, an array or field size, an operand of a shift or a bit operator, an operand beside a Byte, Word or Long under a whole destination) SHALL give the warning `decwrap` with the text `Decimal constant beyond the Long range wraps` (the user: "Low 32 bits + warning (Recommended)", "decwrap (Recommended)"). A calculation of `$` and `%` constants only (and `#` constants whose values come only from them) SHALL NOT give it, nor a calculation whose value is inside the Long range, nor one under a Quick destination (which gives `quickwrap`), nor a value known only at run time. An expression SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Whole destinations and a constant
- **WHEN** a source evaluates `l.l=2147483647+1`, `w.w=100000*100000` and `t.l=(2147483647+1) LSR 1` and defines `#c=65536*65536`
- **THEN** each line gives `decwrap`, and the executable is the same as with the warning disabled

#### Scenario: No warning
- **WHEN** a source evaluates `l.l=$7FFFFFFF+$1`, `m.l=2147483647+1-1`, `f.f=2147483647+1`, `n.l=(2147483647+1)/2` and `r.l=k+1` with a Long variable `k`
- **THEN** no warning is given

#### Scenario: A Quick destination gives quickwrap only
- **WHEN** a source evaluates `q.q=2147483647+1`
- **THEN** the line gives `quickwrap` and not `decwrap`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `l.l=2147483647+1` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant beyond the Long range wraps [decwrap]`

## MODIFIED Requirements

### Requirement: Where the type warnings are shown
In the editor, the warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac`, `quickwrap`, `constfrac` and `decwrap` SHALL NOT be shown (no requester) until a non-blocking display of the compiler's warnings in the editor is specified. On the console every place SHALL be printed, as `SOURCE:LINE: warning: MESSAGE [NAME]`. A type warning that is an error (setting ERRORS, `-werr`) stops the compile in both.

#### Scenario: Many places in the editor
- **WHEN** a source with 10 places of `divfrac` is compiled in the editor with warnings on
- **THEN** no requester names a type warning and the executable is written

#### Scenario: Many places on the console
- **WHEN** the same source is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows 10 warning lines, the executable is written and the return code is 5

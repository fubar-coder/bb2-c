## ADDED Requirements

### Requirement: A decimal constant that wraps to 32 bits warns
A decimal calculation of whole constants whose value is beyond the Long range and that keeps its low 32 bits where a whole value is needed (requirement "A decimal constant calculation beyond the Long range keeps its exact value" of `compiler/expression-types`: a Long, Word or Byte destination or typed parameter, a `#` constant at its definition, the value of a `CNIF` condition, a `Dc` value, the count of `Dcb`, an operand of the inline assembler, a `~` constant, an array index, an array or field size, an operand of a shift or a bit operator, an operand beside a Byte, Word or Long under a whole destination) SHALL give the warning `decwrap` with the text `Decimal constant beyond the Long range wraps` (the user: "Low 32 bits + warning (Recommended)", "decwrap (Recommended)"). A calculation with at least one number written with `$` or `%` (or a `#` constant defined from `$` and `%` numbers only; a `#` constant from a mixed definition: design Q20) SHALL NOT give it, nor a calculation whose value is inside the Long range, nor one under a Quick destination (which gives `quickwrap`), nor one that an equality or a `Case` reads as a bit pattern (which gives `decpattern`), nor a value known only at run time. An expression SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Whole destinations and a constant
- **WHEN** a source evaluates `l.l=2147483647+1`, `w.w=100000*100000` and `t.l=(2147483647+1) LSR 1` and defines `#c=65536*65536`
- **THEN** each line gives `decwrap`, and the executable is the same as with the warning disabled

#### Scenario: No warning
- **WHEN** a source with `#tag=$80080000` evaluates `l.l=$7FFFFFFF+$1`, `p.l=$7FFFFFFF+1`, `t.l=#tag+11`, `m.l=2147483647+1-1`, `f.f=2147483647+1`, `n.l=(2147483647+1)/2` and `r.l=k+1` with a Long variable `k`
- **THEN** no warning is given

#### Scenario: A Quick destination gives quickwrap only
- **WHEN** a source evaluates `q.q=2147483647+1`
- **THEN** the line gives `quickwrap` and not `decwrap`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `l.l=2147483647+1` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant beyond the Long range wraps [decwrap]`

### Requirement: A decimal constant compared as a bit pattern warns
A whole constant written in decimal (a literal, a whole value written with a point, a calculation of decimal numbers, or a `#` constant defined from decimal numbers only) that an equality (`=`, `<>`) with a Byte, Word or Long or the `Case` of a Byte, Word or Long `Select` takes as the bit pattern of that width (D-057, requirements "The notation of a whole constant decides only its type" and "A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for" of `compiler/expression-types` and their Byte and `Case` counterparts: a constant from 128 to 255 beside a Byte, 32768 to 65535 beside a Word, 2147483648 to 4294967295 beside a Long, is the value it stands for) SHALL give the warning `decpattern` with the text `Decimal constant compared as a bit pattern` (the user: "Q18: Ja, guter Vorschlag, dritte Variante", "decpattern (Recommended)"). A constant with a `$` or `%` number (also a mixed calculation such as `#tag+11`), a `#` constant of a resident (its notation is not stored), a constant inside the signed range of the width (`w=-28672`, `l=-1`), a constant outside the unsigned range of the width (compared exactly), an ordering comparison and a value known only at run time SHALL NOT give it. A comparison SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Decimal constants read as a bit pattern
- **WHEN** a source evaluates `r.l=(w=36864)` with a Word `w`, `r2.l=(l=4294967295)` and `r3.l=(l<>2147483647+1)` with a Long `l`, `r4.l=(a=200)` with a Byte `a`, `r5.l=(w=36864.0)`, and has `Select a`, `Case 200`
- **THEN** each of the six places gives `decpattern`, and the executable is the same as with the warning disabled

#### Scenario: No warning
- **WHEN** a source with `#tag=$80080000` evaluates `r.l=(w=$9000)`, `r2.l=(l=#tag+11)`, `r3.l=(w=-28672)`, `r4.l=(w<36864)`, `r5.l=(l=4294967296)` and `r6.l=(l=$FFFFFFFF)`
- **THEN** none of them gives `decpattern`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `If w=36864 Then NPrint "a"` with a Word `w` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant compared as a bit pattern [decpattern]`

## MODIFIED Requirements

### Requirement: Where the type warnings are shown
In the editor, the warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac`, `quickwrap`, `constfrac`, `decwrap` and `decpattern` SHALL NOT be shown (no requester) until a non-blocking display of the compiler's warnings in the editor is specified. On the console every place SHALL be printed, as `SOURCE:LINE: warning: MESSAGE [NAME]`. A type warning that is an error (setting ERRORS, `-werr`) stops the compile in both.

#### Scenario: Many places in the editor
- **WHEN** a source with 10 places of `divfrac` is compiled in the editor with warnings on
- **THEN** no requester names a type warning and the executable is written

#### Scenario: Many places on the console
- **WHEN** the same source is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows 10 warning lines, the executable is written and the return code is 5

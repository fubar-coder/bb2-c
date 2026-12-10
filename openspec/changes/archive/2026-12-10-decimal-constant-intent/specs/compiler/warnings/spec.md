## ADDED Requirements

### Requirement: A decimal constant that wraps to 32 bits warns
A decimal calculation of whole constants whose value is beyond the Long range and that keeps its low 32 bits where a whole value is needed, also a decimal calculation with a point whose exact value is a whole number beyond the Long range under a Byte, Word or Long destination or typed parameter or as an operand of a shift or a bit operator (`s.l=4294967295.5+0.5` as `s.l=4294967295+1`, `s.l=4294967296.0*1`, `r.l=1e5*1e5`, `t.l=(4294967295.5+0.5) LSR 1`; requirement "A decimal calculation with a point whose exact value is whole keeps its low 32 bits where a whole value is needed" of `compiler/expression-types`), and a decimal calculation of Quick class with a point beyond the Long range that is not whole under a Byte, Word or Long destination (`s.l=4294967295.5+0.25`, its value unchanged) (requirement "A decimal constant calculation beyond the Long range keeps its exact value" of `compiler/expression-types`: a Long, Word or Byte destination or typed parameter, a `#` constant at its definition, the value of a `CNIF` condition, a `Dc` value, the count of `Dcb`, an operand of the inline assembler, a `~` constant, an array index, an array or field size, an operand of a shift or a bit operator, an operand beside a Byte, Word or Long under a whole destination) SHALL give the warning `decwrap` with the text `Decimal constant beyond the Long range wraps` (the user: "Low 32 bits + warning (Recommended)", "decwrap (Recommended)"; for a calculation with a point, task 3.6: "Die kleineren Lücken kannst du gleich mit erledigen lassen."). A calculation with at least one number written with `$` or `%` (or a `#` constant whose definition has at least one such number or such a `#` constant, also a mixed definition such as `#x=$8000+12`: design Q20, "Hmmm, also ich tendiere zu Option 1.") SHALL NOT give it, nor a calculation whose value is inside the Long range, nor one under a Quick destination (which gives `quickwrap`), nor one that an equality or a `Case` reads as a bit pattern (which gives `decpattern`), nor a value known only at run time, nor a lone constant with a point or an exponent (`r.l=1e10`) or a calculation with a point that is not whole and of Float class (`s.l=4294967296.5*1`): these give `longwrap` (requirement "A Float conversion that wraps warns"). An expression SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Whole destinations and a constant
- **WHEN** a source evaluates `l.l=2147483647+1`, `w.w=100000*100000` and `t.l=(2147483647+1) LSR 1` and defines `#c=65536*65536`
- **THEN** each line gives `decwrap`, and the executable is the same as with the warning disabled

#### Scenario: A calculation with a point whose exact value is whole
- **WHEN** a source evaluates `s.l=4294967295.5+0.5`, `s.l=2147483647.5+0.5`, `s.l=4294967296.0*1`, `r.l=1e5*1e5` and `t.l=(4294967295.5+0.5) LSR 1`
- **THEN** each line gives `decwrap`, as `s.l=4294967295+1` (before task 3.6: `longwrap` for the third and fourth, no `decwrap` for the fifth)

#### Scenario: A calculation with a point that is not whole
- **WHEN** a source evaluates `s.l=4294967295.5+0.25`, `s2.l=4294967296.5*1` and `r.l=1e10`
- **THEN** the first line gives `decwrap` (before task 3.6: no warning) and s is -1, as before; the second and the third give `longwrap` and not `decwrap`

#### Scenario: No warning
- **WHEN** a source with `#tag=$80080000` and `#x=$8000+12` evaluates `l.l=$7FFFFFFF+$1`, `p.l=$7FFFFFFF+1`, `t.l=#tag+11`, `u.l=#x*100000`, `m.l=2147483647+1-1`, `f.f=2147483647+1`, `n.l=(2147483647+1)/2` and `r.l=k+1` with a Long variable `k`
- **THEN** no warning is given

#### Scenario: A Quick destination gives quickwrap only
- **WHEN** a source evaluates `q.q=2147483647+1`
- **THEN** the line gives `quickwrap` and not `decwrap`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `l.l=2147483647+1` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant beyond the Long range wraps [decwrap]`

### Requirement: A decimal constant compared as a bit pattern warns
A whole constant written in decimal (a literal, a whole value written with a point, a calculation of decimal numbers, also one with a point whose exact value is a whole number, its denominator 1 after the exact fold (`36863.5+0.5` is 36864, as `36864.0` and `36864`), or a `#` constant defined from decimal numbers only) that an equality (`=`, `<>`) with a Byte, Word or Long or the `Case` of a Byte, Word or Long `Select` takes as the bit pattern of that width (D-057, requirements "The notation of a whole constant decides only its type" and "A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for" of `compiler/expression-types` and their Byte and `Case` counterparts: a constant from 128 to 255 beside a Byte, 32768 to 65535 beside a Word, 2147483648 to 4294967295 beside a Long, is the value it stands for) SHALL give the warning `decpattern` with the text `Decimal constant compared as a bit pattern` (the user: "Q18: Ja, guter Vorschlag, dritte Variante", "decpattern (Recommended)"; for a calculation with a point: "`36863.5+0.5` ist doch `36864.0`? Also müsste sich das doch identisch verhalten?", and on "Dann müsste doch decpattern für alle Konstanten mit Nenner 1 greifen?": "Ja, genau so meine ich das"). A constant with a `$` or `%` number (also a mixed calculation such as `#tag+11`, and a `#` constant whose definition has such a number, also a mixed one such as `#x=$8000+12`), a `#` constant of a resident (its notation is not stored), a constant inside the signed range of the width (`w=-28672`, `l=-1`, `w=99.5+0.5`), a constant outside the unsigned range of the width (compared exactly), a constant that is not whole (`w=36864.5`), an ordering comparison and a value known only at run time SHALL NOT give it. A comparison SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Decimal constants read as a bit pattern
- **WHEN** a source evaluates `r.l=(w=36864)` with a Word `w`, `r2.l=(l=4294967295)` and `r3.l=(l<>2147483647+1)` with a Long `l`, `r4.l=(a=200)` with a Byte `a`, `r5.l=(w=36864.0)`, and has `Select a`, `Case 200`
- **THEN** each of the six places gives `decpattern`, and the executable is the same as with the warning disabled

#### Scenario: Calculations whose exact value is whole
- **WHEN** a source evaluates `r.l=(w=36863.5+0.5)`, `r2.l=(w<>36863.5+0.5)` and `r3.l=(w=40000-3136)` with a Word `w`, `r4.l=(a=199.5+0.5)` with a Byte `a`, and has `Select w`, `Case 36863.5+0.5` and `Select a`, `Case 199.5+0.5`
- **THEN** each of the six places gives `decpattern`, as `w=36864.0`, `w=36864` and `a=200`

#### Scenario: Calculations once compared as Floats and whole values with a point beside a Long
- **WHEN** a source evaluates `r.l=(w=36864.0+0)`, `r2.l=(w=73728.0/2)` and `r3.l=(w=36864.0*1)` with a Word `w`, `r4.l=(l=4294967294.0)` and `r5.l=(l=4294967293.5+0.5)` with a Long `l`, and has `Select l`, `Case 4294967294.0`
- **THEN** each of the six places gives `decpattern` (before task 3.6: none; the Word comparisons were in Float, the Long ones exact)

#### Scenario: No warning
- **WHEN** a source evaluates `r.l=(w=100)`, `r2.l=(w=-5)`, `r3.l=(w=99.5+0.5)`, `r4.l=(w=$8FFF+1)`, `r5.l=(w=70000)`, `r6.l=(w=4294967295)` and `r7.l=(w=36864.5)` with a Word `w`
- **THEN** none of them gives `decpattern`

#### Scenario: No warning for a pattern or outside the range
- **WHEN** a source with `#tag=$80080000` and `#x=$8000+12` evaluates `r.l=(w=$9000)`, `r2.l=(l=#tag+11)`, `r3.l=(w=-28672)`, `r4.l=(w<36864)`, `r5.l=(l=4294967296)`, `r6.l=(l=$FFFFFFFF)` and `r7.l=(w=#x)`
- **THEN** none of them gives `decpattern`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `If w=36864 Then NPrint "a"` with a Word `w` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant compared as a bit pattern [decpattern]`

## MODIFIED Requirements

### Requirement: A whole constant that wraps in a Quick warns
A whole constant expression converted to a Quick whose value loses bits in the wrap SHALL warn `quickwrap`, text `Whole constant wraps in a Quick`: a pattern only beyond -32768..65535, any other beyond -32768..32767. A constant, or a `#` constant by its definition, with a `$` or `%` number or a pattern `#` constant in it (also mixed: `$7FFF+1`) SHALL count as a pattern, any other as decimal (Q20: "Hmmm, also ich tendiere zu Option 1."). A value known only at run time SHALL NOT give it.

#### Scenario: A left shift at the top
- **WHEN** a source evaluates `y.q=1 LSL 16` and `y=w LSL 4` with a Word variable `w`
- **THEN** the first line gives `quickwrap` only, the second none

#### Scenario: `#` constants
- **WHEN** a source defines `#HIRES=$8000`, `#BIG=$10000`, `#D=40000` and `#M=$7FFF+1` and evaluates `fl.q=#HIRES`, `fl=#BIG`, `fl=#D` and `fl=#M`
- **THEN** the lines with `#HIRES` and `#M` give no warning, the lines with `#BIG` and `#D` each `quickwrap`

#### Scenario: `#` constants of a resident
- **WHEN** a resident defines `#HIRES=$8000`, `#BIG=$10000` and `#D=40000` and a source evaluates `fl.q=#HIRES`, `fl=#D` and `fl=#BIG`
- **THEN** the first two lines give no warning and the third `quickwrap`

#### Scenario: Constants that lose bits
- **WHEN** a source evaluates `fl.q=$10000`, `fl=40000` and `fl=32768`
- **THEN** each line gives `quickwrap`

#### Scenario: A mixed calculation is a pattern
- **WHEN** a source with `#M=$7FFF+1` evaluates `fl.q=$7FFF+1`, `fl=#M` and `fl=$FFFF+1`
- **THEN** the first two lines give no warning and the third `quickwrap`, and fl holds the same values as in the previous commit (32768 and 65536 wrapped modulo 65536)

#### Scenario: Patterns of 16 bits and run-time values
- **WHEN** a source evaluates `fl.q=$8000`, `fl=$FFFF` and `mx.q=w AND $fffc` with a Word variable `w`
- **THEN** no warning is given

### Requirement: Where the type warnings are shown
In the editor, the warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac`, `quickwrap`, `constfrac`, `decwrap` and `decpattern` SHALL NOT be shown (no requester) until a non-blocking display of the compiler's warnings in the editor is specified. On the console every place SHALL be printed, as `SOURCE:LINE: warning: MESSAGE [NAME]`. A type warning that is an error (setting ERRORS, `-werr`) stops the compile in both.

#### Scenario: Many places in the editor
- **WHEN** a source with 10 places of `divfrac` is compiled in the editor with warnings on
- **THEN** no requester names a type warning and the executable is written

#### Scenario: Many places on the console
- **WHEN** the same source is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows 10 warning lines, the executable is written and the return code is 5

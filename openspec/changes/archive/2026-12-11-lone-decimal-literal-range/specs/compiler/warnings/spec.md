## MODIFIED Requirements

### Requirement: A Float conversion that wraps warns
A conversion of a Float to a Long that the compiler can tell at compile time wraps beyond the Long range SHALL give the warning `longwrap` with the text `Float beyond the Long range wraps`; a conversion known only at run time SHALL NOT warn. A lone constant with a point whose written value is whole and beyond the Long range up to ±(2^47-1) SHALL give `decwrap` instead (#1328).

#### Scenario: A constant beyond the Long range
- **WHEN** a source evaluates `r.l=3000000000.5`, `r2.l=1e15` and `s.l=f` with a Float variable `f`
- **THEN** the first two lines give `longwrap`, the third gives none

#### Scenario: A whole constant with a point
- **WHEN** a source evaluates `r.l=1e10` and `r2.l=4294967297.0`
- **THEN** each line gives `decwrap` and not `longwrap` (before #1328: `longwrap`)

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

#### Scenario: A decimal literal beyond the Long range
- **WHEN** a source evaluates `fl.q=2147483648`, `fl=4294967295` and `fl=$FFFFFFFF`
- **THEN** the first two lines give `quickwrap` (before #1328: none, the literal was the Long of its bit pattern), the third none

#### Scenario: Patterns of 16 bits and run-time values
- **WHEN** a source evaluates `fl.q=$8000`, `fl=$FFFF` and `mx.q=w AND $fffc` with a Word variable `w`
- **THEN** no warning is given

### Requirement: A decimal constant that wraps to 32 bits warns
A decimal calculation of whole constants whose value is beyond the Long range and that keeps its low 32 bits where a whole value is needed, also a lone whole literal written in decimal there and as a `Data.l` value (`r.l=4294967295`, `Dc.l 3000000000`, `#k=2147483648`, `Data.l 4294967301`, `Data.l 1e10`; requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation" of `compiler/expression-types`, #1328), a lone constant with a point or an exponent whose written value is whole and beyond the Long range up to ±(2^47-1) there (`r.l=1e10`, `r.l=4294967297.0`; requirement "A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed", #1328; the user: "Zu 1: (b)", "C1-C5: OK"), also a decimal calculation with a point whose exact value is a whole number beyond the Long range under a Byte, Word or Long destination or typed parameter or as an operand of a shift or a bit operator (`s.l=4294967295.5+0.5` as `s.l=4294967295+1`, `s.l=4294967296.0*1`, `r.l=1e5*1e5`, `t.l=(4294967295.5+0.5) LSR 1`; requirement "A decimal calculation with a point whose exact value is whole keeps its low 32 bits where a whole value is needed" of `compiler/expression-types`), and a decimal calculation of Quick class with a point beyond the Long range that is not whole under a Byte, Word or Long destination (`s.l=4294967295.5+0.25`, its value unchanged), and a decimal calculation of Quick class with a point that is not whole and whose whole part, rounded down, is beyond the Long range as an operand of a bit operator or `NOT`, a bit number or a shift count, which loses both its fraction and its bits beyond 32 (`r.l=l AND (1073741824.5*4.5)`, `r.l=l LSL (1073741824.5*4.5)`; it gives `constfrac` as well, requirement "A fraction cut from a constant warns"; #1350, the user, 2026-12-10: "Zu 1 und 2: Wie empfohlen", on the recommendation constfrac and decwrap where both are lost), also one with a number written with `$` or `%` in it (`r.l=Not ($80000000-1.5)`, exact -2147483649.5, its whole part's low 32 bits 2147483646; the user, 2026-12-11: "Japp, aber es ist nicht eine \"$\"-Zahl, sondern auch eine Zahl mit Nachkommaanteil, die hier verwendet wird. [...] Ergo: Warnung vor Überlauf + Nachkommateil.") (requirement "A decimal constant calculation beyond the Long range keeps its exact value" of `compiler/expression-types`: a Long, Word or Byte destination or typed parameter, a `#` constant at its definition, the value of a `CNIF` condition, a `Dc` value, the count of `Dcb`, an operand of the inline assembler, a `~` constant, an array index, an array or field size, an operand of a shift or a bit operator, an operand beside a Byte, Word or Long under a whole destination) SHALL give the warning `decwrap` with the text `Decimal constant beyond the Long range wraps` (the user: "Low 32 bits + warning (Recommended)", "decwrap (Recommended)"; for a calculation with a point, task 3.6: "Die kleineren Lücken kannst du gleich mit erledigen lassen."). A calculation with at least one number written with `$` or `%` (or a `#` constant whose definition has at least one such number or such a `#` constant, also a mixed definition such as `#x=$8000+12`: design Q20, "Hmmm, also ich tendiere zu Option 1.") SHALL NOT give it, except the bit operand, `NOT` operand, bit number or shift count with a fraction above, nor a calculation whose value is inside the Long range, nor one under a Quick destination (which gives `quickwrap`), nor one that an equality or a `Case` reads as a bit pattern (which gives `decpattern`), nor a value known only at run time, nor a lone constant with a point or an exponent that is not whole (`r.l=3000000000.5`) or whose written value is beyond ±(2^47-1) (`r.l=1e15`), or a calculation with a point that is not whole and of Float class (`s.l=4294967296.5*1`): these give `longwrap`; nor a value whose sign makes it fit the Long range (`r.l=-2147483648`, `Data.l -2147483648`) (requirement "A Float conversion that wraps warns"). An expression SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Whole destinations and a constant
- **WHEN** a source evaluates `l.l=2147483647+1`, `w.w=100000*100000` and `t.l=(2147483647+1) LSR 1` and defines `#c=65536*65536`
- **THEN** each line gives `decwrap`, and the executable is the same as with the warning disabled

#### Scenario: A calculation with a point whose exact value is whole
- **WHEN** a source evaluates `s.l=4294967295.5+0.5`, `s.l=2147483647.5+0.5`, `s.l=4294967296.0*1`, `r.l=1e5*1e5` and `t.l=(4294967295.5+0.5) LSR 1`
- **THEN** each line gives `decwrap`, as `s.l=4294967295+1` (before task 3.6: `longwrap` for the third and fourth, no `decwrap` for the fifth)

#### Scenario: A calculation with a point that is not whole
- **WHEN** a source evaluates `s.l=4294967295.5+0.25`, `s2.l=4294967296.5*1` and `r.l=3000000000.5`
- **THEN** the first line gives `decwrap` (before task 3.6: no warning) and s is -1, as before; the second and the third give `longwrap` and not `decwrap`

#### Scenario: Lone literals
- **WHEN** a source evaluates `r.l=4294967295`, `w.w=3000000000`, `r2.l=4294967296`, `r3.l=1e10`, `t.l=1e10 LSR 1`, defines `#k=2147483648` and has `Dc.l 3000000000`, `Data.l 4294967301` and `Data.l 1e10`
- **THEN** each line gives `decwrap` once, and the executable is the same as with the warning disabled (before #1328: no warning for the first, the sixth and the seventh line, `longwrap` for the fourth, "Numeric Over Flow" for the third and the last, "Illegal Operator for Type" for the fifth)

#### Scenario: Lone literals without the warning
- **WHEN** a source evaluates `r.l=-2147483648`, `r2.l=$FFFFFFFF`, `f.f=3000000000`, `q.q=4294967295` and has `Data.l -2147483648` and `Data.f 3000000000`
- **THEN** none of the lines gives `decwrap` (the fourth gives `quickwrap`)

#### Scenario: A bit operand or shift count that loses its fraction and its bits beyond 32
- **WHEN** a source evaluates `r.l=l AND (1073741824.5*4.5)`, `r.l=l LSL (1073741824.5*4.5)`, `rf.f=l AND (30000.5*30000.5*30000.5)`, `r.l=Not ($80000000-1.5)` and `r.l=l AND (1073741824.5*1.5)` with a Long variable `l`
- **THEN** each of the first four lines gives `decwrap` and `constfrac` (before: `constfrac` only; the fourth has a `$` number and a number with a fraction, the user's decision of 2026-12-11); the fifth, whose whole part is inside the Long range, gives `constfrac` and not `decwrap`

#### Scenario: No warning
- **WHEN** a source with `#tag=$80080000` and `#x=$8000+12` evaluates `l.l=$7FFFFFFF+$1`, `p.l=$7FFFFFFF+1`, `t.l=#tag+11`, `u.l=#x*100000`, `m.l=2147483647+1-1`, `f.f=2147483647+1`, `n.l=(2147483647+1)/2` and `r.l=k+1` with a Long variable `k`
- **THEN** no warning is given

#### Scenario: A Quick destination gives quickwrap only
- **WHEN** a source evaluates `q.q=2147483647+1`
- **THEN** the line gives `quickwrap` and not `decwrap`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `l.l=2147483647+1` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant beyond the Long range wraps [decwrap]`


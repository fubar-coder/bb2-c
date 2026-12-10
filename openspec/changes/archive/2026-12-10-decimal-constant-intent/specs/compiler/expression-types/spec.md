## ADDED Requirements

### Requirement: A decimal constant calculation beyond the Long range keeps its exact value
A calculation of whole constants (`+`, `-`, `*`, `/`, `Mod` and the minus sign) in which every number is written in decimal or is a decimal `#` constant (requirement "The notation of a whole constant decides only its type"; no number written with `$` or `%`), and whose value or the value of a part of it is beyond the Long range (-2147483648 to 2147483647), SHALL be computed with its exact values: `/` and `Mod` SHALL be folded exactly as whole operations in 64 bits (a quotient rounded towards zero, a remainder with the divisor's sign; where a rule of whole division keeps the fraction, the fraction of the exact operands), and a result inside the Long range SHALL be a whole constant of that value. A result beyond the Long range SHALL be a 48.16 constant of its exact value in every consumer that does not need a whole value: beside a Quick or a Float; in an ordering comparison (`<`, `>`, `<=`, `=<`, `>=`, `=>`), also beside a Byte, Word or Long operand (compared exactly); under a Float destination; where no type is wanted (`NPrint`, `Str$`, untyped parameters; requirement "Without a destination a 48.16 value is a Quick, a Long or a Float"); as the condition of `If`, `While` or `Until` (the 48.16 value tested). In an equality (`=`, `<>`) with a Long operand and as the `Case` of a Long `Select`, a result from 2147483648 to 4294967295 SHALL be the Long of its bit pattern, the value of the originals (`l=2147483647+1` is true for `l.l=-2147483648`; D-057: `=`, `<>` and `Case` compare the bit pattern of the value's width). A result outside the unsigned range of the width (beside a Long below -2147483648 or beyond 4294967295, beside a Word or a Byte every result beyond the Long range) SHALL be compared exactly there too: `=` and the `Case` never match, `<>` is always true (`l=65536*65536` is false for every Long). The warning that such a comparison is always false or true is #1309's, not this requirement's; until it is fixed the comparison is computed at run time. An equality or a `Case` that takes such a result as the bit pattern SHALL give the warning of requirement "A decimal constant compared as a bit pattern warns" of `compiler/warnings`, not the warning of requirement "A decimal constant that wraps to 32 bits warns". Under a Quick destination it SHALL wrap as every whole value (requirement "The conversion of a whole value to a Quick wraps": the whole number modulo 65536), with the warning `quickwrap`, as before. Where a whole value is needed (a Long, Word or Byte destination or typed parameter, a `#` constant at its definition, the value of a `CNIF` condition, a `Dc` value, the count of `Dcb`, an operand of the inline assembler, a `~` constant, an array index, an array or field size, an operand of a shift or a bit operator, an operand beside a Byte, Word or Long under a whole destination) it SHALL keep its low 32 bits, the value of the originals, and SHALL give the warning of requirement "A decimal constant that wraps to 32 bits warns" of `compiler/warnings`. A calculation with at least one number written with `$` or `%`, or with a `#` constant whose definition has at least one such number or such a `#` constant (also a mixed definition such as `#x=$8000+12`), SHALL be a Long: it SHALL wrap to 32 bits as in the originals, without that warning, also when its other numbers are decimal (`#tag+11`, `#x*100000`). A decimal calculation whose value or the value of any part of it is beyond -(2^47-1) to 2^47-1 SHALL be refused with "Numeric Over Flow" at its line, in every consumer. An intended deviation from the originals, which wrap every such calculation silently (kind F, #1321; the user: "Die Dezimalzahl drückt eine Intention aus ud 2147483648 ist eben **nicht** -2147483648.", "Option 2, decimal everywhere (Recommended)", "Low 32 bits + warning (Recommended)", the round rule on the notation ("Ja, genau so meine ich das", "In decision-candidates.md (und auch für diese Runde)"; it replaces "Pattern only if all $/% (Recommended)"); on the open questions of this change: "Low 32 bits + warning (Recommended)" for a `#` constant, "Option 1, Wrap mit quickwrap" for a Quick destination, "/ Mod exact, shift/bit wrap+warn (Recommended)", "Numeric Over Flow everywhere (Recommended)", "By the value's use (Recommended)", and for a calculation beside a Byte, Word or Long "Ich bin für Option 1"; for the equality: "Bei `=`/`<>` gilt das Bitmuster, bei den anderen der exakte Vergleich.", "Yes, Case like = (Recommended)", D-057; outside the unsigned range of the width: "Bei \"einem Wert außerhalb des vorzeichenlosen Bereichs der Breite\": Warnung, ist immer false"; for the warning there: "decpattern (Recommended)"; for a `#` constant from a mixed definition: "Hmmm, also ich tendiere zu Option 1.").

#### Scenario: Beside a Quick
- **WHEN** a program evaluates `If q<2147483648+0` and `If q<2147483647+1` with `q.q=1`, `If q=65536*65536` with `q=0` and `r.l=q*(2147483647+1)` with `q=0.25`
- **THEN** both conditions of the first two are true, the third is false and r is 536870912 (before and in the originals: false, false, true and 0 or -536870912, the sum wrapped to -2147483648)

#### Scenario: Under a Float destination and beside a Float
- **WHEN** a program evaluates `f.f=2147483647+1`, `f2.f=65536*65536`, `f3.f=100000*100000` and `If g<2147483647+1` with `g.f=1`
- **THEN** f is 2147483648, f2 is 4294967296, f3 is 1E10 and the condition is true, the values of blitz2 1.95 and 2.10 (the port before: -2147483648, 0, 1410065408 and false)

#### Scenario: Where no type is wanted and as a condition
- **WHEN** a program executes `NPrint 100000*100000` and `If 65536*65536 Then NPrint "t"`
- **THEN** it prints 1E+10 and t (before and in the originals: 1410065408 and nothing)

#### Scenario: Beside a Byte, Word or Long in a comparison
- **WHEN** a program evaluates `If l<2147483647+1` with `l.l=1` and `If w>-2147483648-1` with `w.w=0`
- **THEN** both conditions are true (before and in the originals: false, the calculations wrapped to -2147483648 and 2147483647)

#### Scenario: An equality and a Case beside a Long
- **WHEN** a program evaluates `r.l=(l=2147483647+1)` and `r2.l=(l<>65536*32768)` with `l.l=-2147483648` and executes `Select l` with the same `l` and the cases `Case 2147483647+1` and `Default`
- **THEN** r is -1, r2 is 0 and it takes the case: the Long of the bit pattern, as before and in the originals (D-057); each of the three gives `decpattern` and not `decwrap`

#### Scenario: An equality and a Case outside the unsigned range of the width
- **WHEN** a program evaluates `r.l=(l=65536*65536)` and `r2.l=(l<>65536*65536)` with `l.l=0`, `r3.l=(w=2147483647+1)` with `w.w=0`, and executes `Select l` with `l.l=0` and the cases `Case 65536*65536` and `Default`
- **THEN** r is 0, r2 is -1, r3 is 0 and it takes `Default` (before and in the originals: -1, 0, 0 and the case, the calculations wrapped to 0 and -2147483648)

#### Scenario: A comparison in a constant evaluation
- **WHEN** a source has `CNIF 2147483647+1>0` around a line, and `CNIF 65536*65536` around another
- **THEN** the first condition is true and its line is compiled (before and in the originals: false); the second is the value's low 32 bits, 0, false as before, with the warning of a decimal constant that wraps to 32 bits

#### Scenario: Under a Quick destination
- **WHEN** a program evaluates `q.q=2147483647+1` and `q2.q=100000*100000`
- **THEN** q is 0 and q2 is -7168, the whole number modulo 65536, as before, and each line gives `quickwrap` and not the warning of a decimal constant that wraps to 32 bits

#### Scenario: Quotients and Mod
- **WHEN** a program evaluates `r.l=(2147483647+1)/2` and `s.l=65536*65536/2` and executes `NPrint (2147483647+1) Mod 3`
- **THEN** r is 1073741824 without a warning, s is -2147483648 (the low 32 bits of 2147483648) with the warning of a decimal constant that wraps to 32 bits, and it prints 2 (before and in the originals: -1073741824, 0 and 1)

#### Scenario: Shifts and bit operators
- **WHEN** a program evaluates `t.l=(2147483647+1) LSR 1` and `u.l=(65536*65536+5) AND 7`
- **THEN** t is 1073741824 and u is 5, the operands' low 32 bits as before, and each line gives the warning of a decimal constant that wraps to 32 bits

#### Scenario: Where a whole value is needed
- **WHEN** a source evaluates `l.l=2147483647+1`, `w.w=100000*100000`, `b.b=65536*65536+3`, defines `#c=2147483647+1`, calls a statement `s{p.l}` as `s{2147483647+1}`, has `Dim a.b(65536*65536+3)` and evaluates `r.l=k+(2147483647+1)` with `k.l=1`
- **THEN** l is -2147483648, w is -7168, b is 3, #c is -2147483648, p is -2147483648, the array has the size of `Dim a.b(3)` and r is -2147483647, as before and in the originals, and each line gives the warning of a decimal constant that wraps to 32 bits

#### Scenario: A bit pattern wraps
- **WHEN** a program evaluates `If q<$7FFFFFFF+$1` with `q.q=1`, `l.l=$10000*$10000` and `#h=%1111111111111111111111111111111+%1`
- **THEN** the condition is false (the Long -2147483648), l is 0 and #h is -2147483648, as before and in the originals, and none of the lines gives a warning

#### Scenario: A mixed calculation is a Long
- **WHEN** a program with `#tag=$80080000` evaluates `If q<$7FFFFFFF+1` with `q.q=1`, `r.l=#tag+11` and `If l<$7FFFFFFF+1` with `l.l=1`
- **THEN** the first condition is false (the Long -2147483648), r is -2146959349 and the last condition is false, as before and in the originals, and none of the lines gives a warning: one `$` or `%` number makes the calculation a Long

#### Scenario: A `#` constant from a mixed definition
- **WHEN** a program with `#x=$8000+12` evaluates `If q<#x*100000` with `q.q=1` and `r.l=#x*100000`
- **THEN** the condition is false and r is -1016967296 (3278000000 wrapped to the Long), as before and in the originals, and none of the lines gives a warning: a `#` constant whose definition has a `$` or `%` number counts as such a number (design Q20)

#### Scenario: Inside the Long range
- **WHEN** a program evaluates `l.l=2147483647+1-1` and `r.l=40000*40000`
- **THEN** l is 2147483647 and r is 1600000000, without a warning

#### Scenario: Beyond 2^47
- **WHEN** a source contains `x.q=q+65536*65536*65536`, another one `l.l=65536*65536*65536`, another one `NPrint 65536*65536*65536/65536`
- **THEN** compiling each gives "Numeric Over Flow" at its line (the third: its part `65536*65536*65536` is beyond 2^47-1)

### Requirement: A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value
A whole constant written in decimal, from 2147483648 up to 2^47-1 or from -2147483649 down to -(2^47-1), that is an operand of a comparison whose other operand is a Byte, Word or Long, or the `Case` of a Byte, Word or Long `Select`, SHALL be compared with its written value (with `l.l=1` `l<2147483648` is true for every Long), with one exception (D-057: `=`, `<>` and `Case` compare the bit pattern of the value's width; a constant from the unsigned range of that width is the value it stands for): in an equality (`=`, `<>`) with a Long and as the `Case` of a Long `Select`, a constant from 2147483648 to 4294967295 SHALL be the Long of its bit pattern, as before and in the originals (`l=4294967295` is true for `l.l=-1`), with the warning of requirement "A decimal constant compared as a bit pattern warns" of `compiler/warnings`. Every other such constant is outside the unsigned range of the other operand's width (a Long: beyond 4294967295 or below -2147483648; a Word or a Byte: every such constant), and an equality or a `Case` with it SHALL be compared exactly: `=` and the `Case` never match, `<>` is always true; a literal beyond 4294967295 there compiles (before: "Numeric Over Flow"). The ordering comparisons (`<`, `>`, `<=`, `=<`, `>=`, `=>`) SHALL compare the written value in the whole range. A constant written with `$` or `%`, and a `#` constant, SHALL stay the Long of their bit pattern. The warning that such a comparison is always true or false is #1309's, not this requirement's: until it is fixed the comparison is computed at run time. An intended deviation from the originals, which compare the constant's low 32 bits as a Long (kind F, #1327; the user: "Ich bin für Option 1, aber `If l<2147483648` sollte exakt geprüft werden", "Bei `=`/`<>` gilt das Bitmuster, bei den anderen der exakte Vergleich.", "Yes, Case like = (Recommended)", D-057, and "Bei \"einem Wert außerhalb des vorzeichenlosen Bereichs der Breite\": Warnung, ist immer false").

#### Scenario: An ordering comparison
- **WHEN** a program evaluates `If l<2147483648`, `If l<4294967296` and `If l>-2147483649` with `l.l=1`, `If w<2147483648` with `w.w=1` and `If a<2147483648` with `a.b=1`
- **THEN** each condition is true (before: false, `4294967296` refused with "Numeric Over Flow", false, false and false; the originals compare with the low 32 bits)

#### Scenario: Equality and a Case in the unsigned range of a Long
- **WHEN** a program evaluates `r.l=(l=4294967295)` and `r2.l=(l<>4294967295)` with `l.l=-1` and executes `Select l`, `Case 4294967295`, `Default` with the same `l`
- **THEN** r is -1, r2 is 0 and it takes the case, as before and in the originals: the constant is the Long -1 it stands for (D-057); each of the three gives `decpattern`

#### Scenario: Equality and a Case outside the unsigned range of the width
- **WHEN** a program evaluates `r.l=(l=4294967296)` and `r2.l=(l<>4294967296)` with `l.l=0`, `r3.l=(w=4294967295)` with `w.w=-1`, `r4.l=(a=4294967295)` with `a.b=-1`, and executes `Select w`, `Case 4294967295`, `Default` with the same `w`
- **THEN** r is 0, r2 is -1, r3 is 0, r4 is 0 and it takes `Default` (before: `4294967296` refused with "Numeric Over Flow"; for the Word and the Byte, expected from the constant's bit pattern -1 and checked by the bug-orig test of #1327: -1, -1 and the case; the originals compare with the low 32 bits)

#### Scenario: A bit pattern and a # constant stay
- **WHEN** a program with `#k=2147483648` evaluates `If l<$80000000` and `If l<#k` with `l.l=1`, and `r.l=(m=$FFFFFFFF)` with `m.l=-1`
- **THEN** both conditions are false and r is -1: the constants are the Long of their bit pattern, as before and in the originals

### Requirement: The notation of a whole constant decides only its type
The notation of a whole constant SHALL decide only its type: a constant written in decimal SHALL take the type of its value (Byte, Word or Long; beyond the Long range a 48.16 constant of its exact value where requirements "A decimal constant calculation beyond the Long range keeps its exact value", "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value" and "A whole constant beyond the Long range beside a Quick is a 48.16 constant" take it so); a constant written with `$` or `%` up to $7FFFFFFF SHALL be its positive value, from $80000000 to $FFFFFFFF the Long of its bit pattern (`$FFFFFFFF` is -1); a calculation with at least one number written with `$` or `%` (or a `#` constant whose definition has at least one such number or such a `#` constant, also a mixed definition such as `#x=$8000+12`) SHALL be a Long and SHALL wrap to 32 bits; a `#` constant whose definition has none of them is decimal. A comparison of a Byte, Word or Long with such a constant SHALL follow D-057: `=`, `<>` and `Case` the bit pattern of the width (a constant from the unsigned range of the width is the value it stands for; outside it compared exactly), the ordering comparisons (`<`, `>`, `<=`, `=<`, `>=`, `=>`) the constant's typed value, signed; no comparison SHALL be unsigned. For `$` and `%` constants this is the behaviour of the previous commit and of the originals. Whether a lone decimal constant beyond the Long range outside a comparison (`NPrint 2147483648`) is a 48.16 constant is not this requirement's: it is #1328, a change of its own right after this one (design Q21, "Own change after this (Recommended)"); until then requirement "A whole literal that does not fit a Long is refused". The rule of the round `first-release` (the user: "Die Hex-Repräsentation sollte also schon anders behandelt werden als die dezimale Darstellung, aber nur Einfluss haben auf den Typen.", "Ja, genau so meine ich das", "In decision-candidates.md (und auch für diese Runde)"; for the ordering comparisons rule A of design Q17; for a `#` constant from a mixed definition design Q20, "Hmmm, also ich tendiere zu Option 1.").

#### Scenario: The value of a $ constant
- **WHEN** a program executes `NPrint $FFFF`, `NPrint $7FFFFFFF` and `NPrint $FFFFFFFF`
- **THEN** it prints 65535, 2147483647 and -1, as before and in the originals

#### Scenario: Ordering comparisons with a $ constant are signed
- **WHEN** a program evaluates `If a>$90` with `a.b` from -128 to 127, `If w<$9000` with `w.w` from -32768 to 32767 and `If l<$80000000` with `l.l=1`
- **THEN** the first condition is false for every Byte (144), the second true for every Word (36864) and the third false (the Long -2147483648), as before and in the originals

#### Scenario: A mixed and a pattern calculation in an ordering comparison
- **WHEN** a program evaluates `If w<($9000+12)` with `w.w=$9000` and with `w.w=32767`, and `If w<($9000-$10000)` with `w.w=-30000` and with `w.w=$9000`
- **THEN** both conditions of the first are true (36876, a Long), the second is true for -30000 and false for $9000 (the Long -28672), as before and in the originals

#### Scenario: A decimal constant against a $ constant of the same bits
- **WHEN** a program evaluates `If l<2147483648` and `If l<$80000000` with `l.l=1`
- **THEN** the first is true (the decimal constant is its exact value, requirement "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value") and the second false (the Long -2147483648)

### Requirement: A whole number written with a point is its whole value where a whole value is taken
A constant with a point or an exponent whose written value is whole SHALL be that whole value wherever a whole value is taken from it: in a constant evaluation (a `#` constant, a `CNIF` condition, the count of `Dcb` or `Ds`, a `Dcb` value, an operand of the inline assembler, a `~` constant), in the `Case` of a Byte, Word or Long `Select`, under a Long, Word or Byte destination or parameter, and in the Long range check of a constant evaluation; the Float of the literal SHALL NOT decide its value there. Under a Word or Byte destination it SHALL keep the low 16 or 8 bits of that value. A Float destination, a Float operation and every place that reads it as a Float SHALL keep its Float. A fix of a bug of the port (#1325; the user: "Zu #1325: Ich habe aber auch gesagt, dass eine Zahl mit \".0\" auch als Ganzzahl betrachtet werden kann.", "Ok, dann Option 1").

#### Scenario: A constant evaluation
- **WHEN** a source has `#c=16777217.0`, `#d=-16777217.0`, `#e=100000001.0`, `MOVE.l #16777217.0,d0`, `Dcb.l 1,16777217.0` and `r.l=~33554435.0~`
- **THEN** #c is 16777217, #d is -16777217, #e is 100000001, the operand and the `Dcb` value are 16777217 and r is 33554435 (before: 16777218, -16777218, 100000000, 16777218, 16777218 and 33554436, the Float's values; the originals refuse each literal with "Numeric Over Flow")

#### Scenario: The Long range by the written value
- **WHEN** a source has `#c=2147483646.0`, `#d=2147483647.0`, another one `#k=2147483648.0`
- **THEN** #c is 2147483646 and #d is 2147483647 (before: "Numeric Over Flow", their Float is 2^31), and compiling the other gives "Numeric Over Flow" at its line, as before

#### Scenario: Whole destinations
- **WHEN** a program evaluates `l.l=16777217.0`, `w.w=16777217.0`, `b.b=16777217.0` and `m.l=2147483647.0`
- **THEN** l is 16777217, w is 1, b is 1 and m is 2147483647 (before: 16777218, 2, 2 and, without overflow checking, -2147483648)

#### Scenario: A Case of a Long Select
- **WHEN** a program executes `Select l` with `l.l=16777217` and the case `Case 16777217.0`
- **THEN** the case is taken (before: it matched 16777218, not 16777217)

#### Scenario: A Float keeps its Float
- **WHEN** a program evaluates `f.f=16777217.0` and `g.f=l` with `l.l=16777217`, and `r.l=k+16777217.0` with `k.l=1`
- **THEN** f equals g, as before, and r is the Float addition's value, as before

### Requirement: A decimal calculation with a point whose exact value is whole keeps its low 32 bits where a whole value is needed
A calculation of decimal numbers with a point (literals with a point or an exponent, decimal whole literals and decimal `#` constants; no number written with `$` or `%`, no `Pi`; the operators `+`, `-`, `*`, `/`, `Mod` and the minus sign) whose exact value after the fold has the denominator 1, is beyond the Long range and lies from -(2^47-1) to 2^47-1 SHALL be the whole constant of that value under a Byte, Word or Long destination or typed parameter and as an operand of a shift or a bit operator: it SHALL keep the low 32 bits of its exact value (under a Word or Byte destination the low 16 or 8 bits of these), as a decimal calculation of whole constants does there (requirement "A decimal constant calculation beyond the Long range keeps its exact value"), and SHALL give the warning of requirement "A decimal constant that wraps to 32 bits warns" of `compiler/warnings`. It SHALL NOT be converted from a Float there. Inside the Long range such a calculation already takes its exact value there (requirement "A whole number written with a point is its whole value where a whole value is taken", `#1326`). An intended deviation from the originals, which convert the Float (task 3.6, `#1334`; the user: "Ja, als Aufgabe 3.6 planen lassen. Wie würdest du denn die falschen Werte beheben? Mit der Verwendung von Quick 48.16 statt Float? Die kleineren Lücken kannst du gleich mit erledigen lassen.", and "`36863.5+0.5` ist doch `36864.0`? Also müsste sich das doch identisch verhalten?").

#### Scenario: Whole destinations beyond the Long range
- **WHEN** a program evaluates `s.l=4294967296.0*1`, `s2.l=4294967297.0*1`, `r.l=1e5*1e5` and `w.w=4294967297.0*1`
- **THEN** s is 0, s2 is 1, r is 1410065408 and w is 1, the low bits of the exact values, and each line gives `decwrap` (before: the Float's conversion, with `longwrap`)

#### Scenario: A shift operand
- **WHEN** a program evaluates `t.l=(4294967295.5+0.5) LSR 1`
- **THEN** t is 0, the low 32 bits of 4294967296 shifted, and the line gives `decwrap`

#### Scenario: Inside the Long range
- **WHEN** a program evaluates `w.w=36864.0+0`, `l.l=16777217.0+0` and `m.l=73728.0/2`
- **THEN** w is -28672, l is 16777217 and m is 36864, as before, without a warning

## MODIFIED Requirements

### Requirement: A constant expression is computed like its variable form
Folding SHALL type a constant expression by the same rules as its variable form (the same expression with each constant replaced by a variable of the constant's type: a whole constant its smallest type, a constant with a point by the requirement "A constant with a point is read by its operands"), independent of whether a constant is the left or the right operand, and SHALL compute and round it in the same way. A fold that computes with the exact written values (requirement "A Float-class constant expression is computed with the written decimal values") MAY differ from the variable form by the rounding of a written value to the variable's type. A decimal calculation of whole constants beyond the Long range SHALL keep its exact value (requirement "A decimal constant calculation beyond the Long range keeps its exact value"), where its variable form wraps. This is a direction, not an absolute limit: for a Float or a Quick small differences that do not show in practical use are allowed, also where the difference is more than the last bit of the destination type (`q.q=30000.3+0` against `f.f=30000.3 : q=f`).

#### Scenario: Division (#1225)
- **WHEN** a program evaluates `x.l=1-1.25/3` and `y.l=1-q/3` with `q=1.25`
- **THEN** x and y are both 0

#### Scenario: Mod over a division (#1229)
- **WHEN** a program evaluates `x.l=(7/-3) Mod 3` and `y.l=100 Mod (7/3)`
- **THEN** x is 1 and y is 0, as with variables

#### Scenario: Shifts (#1233, the constant shift beside a Quick)
- **WHEN** a program executes `NPrint (-8 ASR 40)+qh` and `NPrint (bn ASR b40)+qh` with `qh=0.5`, `bn.b=-8`, `b40.b=40`
- **THEN** both print -.5

#### Scenario: A shift of a constant with a point is folded like a Quick variable
- **WHEN** a program evaluates `rb.b=1.5 LSL 2`, `r.l=(1.5 LSL 2)+3` and `x.b=hq LSL 2` with `hq=1.5`, and contains `y.f=1/(0.5 LSL 1 - 1)`
- **THEN** rb is 6, r is 9 and x is 6, each folded to one constant where it is of constants only, and compiling the fourth gives "Division by Zero" at its line (before: it compiled and stopped at run time with the CPU's division trap)

#### Scenario: A folded byte-sized value
- **WHEN** a program evaluates `If a=$80+$10` with `a.b=$90`
- **THEN** the condition is true, as for `If a=$90` (requirement "A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for")

#### Scenario: A decimal product beyond the Long range
- **WHEN** a program evaluates `rf.f=100000*100000` and `sf.f=l*cl` with `l.l=100000`, `cl.l=100000`
- **THEN** rf is 1E10 (the exact product, the originals' value) and sf is 1410065408 (the Long product wrapped, as before)

### Requirement: A whole constant beyond the Long range beside a Quick is a 48.16 constant
A whole constant from 2147483648 up to 2^47-1 SHALL be a 48.16 constant of its written value where it is an operand beside a Quick-class operand of `+`, `-`, `*`, `/` or `Mod`, an operand of a comparison with one, or a `Case` of a 48.16 `Select` (an extension of the port, #1250). A decimal calculation of whole constants beyond the Long range SHALL be a 48.16 constant by requirement "A decimal constant calculation beyond the Long range keeps its exact value"; a decimal constant beyond the Long range compared with a Byte, Word or Long SHALL be compared with its written value by requirement "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value".

#### Scenario: A whole constant beyond the Long range beside a Quick
- **WHEN** a program evaluates `r.l=q*5368709117` with `q=0.25`, `r2.l=q*2147483648` with `q=0.25`, and `If l*q2*65536=4294967296` with `l.l=65536`, `q2=1`
- **THEN** r is 1342177279, r2 is 536870912 (before: -536870912) and the condition is true (before and in the original: the constants wrap or are refused)

#### Scenario: A whole constant beyond the Long range as a Case of a 48.16 Select
- **WHEN** a program executes `Select lb*q+k` with `lb.l=2147483647`, `q=2.5`, `k.l=0` and the cases `Case 5368709117.5` and `Case 5368709117`
- **THEN** the first case is taken (before: the whole constant wraps to 1073741821)

#### Scenario: A lone Quick compared with a whole constant beyond the Long range
- **WHEN** a program evaluates `If q<2147483648`, `If q<4294967296`, `If q>-2147483649` and `If q<2147483648+0` with `q.q=1`
- **THEN** each condition is true (before and in the original: the constant's low 32 bits as a Long, #1318; `2147483648+0` since #1321), while `If q<#k` with `#k=2147483648` stays false (the Long of the bit pattern); `If l<2147483648` with `l.l=1` is true (#1327)

### Requirement: A whole literal that does not fit a Long is refused
Where a whole constant is not a 48.16 constant and not compared with its written value (requirement "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value"), 2147483648 to 4294967295 SHALL be the Long of their bit pattern, as in the original, and a larger whole literal SHALL be refused with "Numeric Over Flow" at its line, in BB2 and AB3 mode (the original wraps the value when its reading carries: kind F, #1248). Beyond 2^47-1 a whole constant SHALL be refused everywhere.

#### Scenario: A whole constant beyond the Long range where a Long is wanted
- **WHEN** a program contains `r.l=5368709117`, another one `r.l=4294967296`, another one `Data.l 4294967301`, another one `#c=4294967297`
- **THEN** compiling each gives "Numeric Over Flow" at its line (before and in the original: refused, 0, 5 and 1)

#### Scenario: The bit patterns of a Long stay
- **WHEN** a program evaluates `r.l=4294967295` and `r2.l=-2147483648`
- **THEN** r is -1 and r2 is -2147483648, as in the original

#### Scenario: Beyond 48 bits
- **WHEN** a program contains `x.q=q+140737488355328`
- **THEN** compiling it gives "Numeric Over Flow" at its line

### Requirement: A constant is converted to its consumer when the program is compiled
A constant, a negated constant or a folded constant expression whose value goes to a destination, a parameter or an operand of another type SHALL be written as the value of that type when the program is compiled; the compiled program SHALL NOT convert or negate it at run time. The value SHALL be the one the run-time conversion of the previous compiler gave: a constant read by its digits (a Quick or 48.16 reading) converted from its digits, a constant read as a Float converted from its FFP value; a constant with a point whose written value is whole SHALL go to a whole destination or parameter as that whole value (requirement "A whole number written with a point is its whole value where a whole value is taken").

#### Scenario: A literal under a Quick destination
- **WHEN** a program evaluates `q.q=0.9`, `q2.q=30000.3` and `q3.q=32767.9999`
- **THEN** q is $0000E666, q2 is $75304CCC and q3 is $7FFFFFF9, and the code of each assignment calls no library routine

#### Scenario: A literal under a Float destination
- **WHEN** a program evaluates `f.f=0.5` and `g.f=-2.5`
- **THEN** f and g are the FFP values of 0.5 and -2.5 and the code of each assignment calls no library routine

#### Scenario: A literal with a point under a Long destination
- **WHEN** a program evaluates `l.l=1.9` and `m.l=-1.9`
- **THEN** l is 1 and m is -1, as before, and the code of each assignment calls no library routine

#### Scenario: A whole literal with a point under a Long destination
- **WHEN** a program evaluates `l.l=16777217.0`
- **THEN** l is 16777217 (before: 16777218, the value of its Float) and the code of the assignment calls no library routine

#### Scenario: A literal as a Quick parameter
- **WHEN** a program evaluates `q.q=QLimit(0.9,0,1)`
- **THEN** q is $0000E666 and the code passes the constant without a conversion routine

### Requirement: A constant evaluation keeps its values and errors
A constant evaluation (a `#` constant, a `CNIF` or `CSIF` condition, a `Data` value, an array or field size, the count of `Dcb` or `Ds`, an operand of the inline assembler, a `~` constant) SHALL give the value and the compile error, with its message and line, that the previous commit's compiler gives. It takes whole values only: a value that is not whole SHALL be refused with "Illegal Constant Expression", as the originals refuse it (#1297; the user: "Ablehnen wie das Original (Recommended)"), and a whole value SHALL be taken, also where a constant with a point leads to it, which the originals refuse (an intended deviation, kind B; the user: "Bleibt, als Abweichung erklärt (Recommended)"); a constant with a point whose written value is whole SHALL be taken by that value, not by its Float (#1325); a Float operation in it is refused, but a minus sign before a constant with a point is not a Float operation there (#1296; the user: "`#c=-2.0` soll nicht **als**, sondern **wie** `#c=2.0` angenommen werden", its value -2). A value with a point beyond the Long range by its written value SHALL be refused with "Numeric Over Flow" (#1300), the error the originals give for a literal with a point whose whole part is 8388608 or more. A decimal calculation of whole constants beyond the Long range that is the value taken SHALL keep its low 32 bits with a warning, a comparison in the evaluation SHALL compare its exact value, and beyond -(2^47-1) to 2^47-1 it SHALL be refused with "Numeric Over Flow" (requirement "A decimal constant calculation beyond the Long range keeps its exact value").

#### Scenario: A Float value beyond the Long range
- **WHEN** a source has `#c=5000000000000000000.0`, `#c=2147483648.0`, `#c=4294967296.0`, `#c=1E10`, `CNIF 5000000000000000000.0`, `MOVE.l #5000000000000000000.0,d0`, `Dcb.l 1,5000000000000000000.0` or `a.l=~5000000000000000000.0~`
- **THEN** the compile stops with "Numeric Over Flow" at that line (before: the value wrapped or 0, `#c=5000000000000000000.0` 0, `#c=2147483648.0` -2147483648, `#c=1E10` 1410065408); blitz2 1.95 and 2.10 give "Numeric Over Flow" for each but `4294967296.0` and `1E10`, which they refuse with "Illegal Constant Expression" as every Float there (measured with both, #1300)

#### Scenario: A whole value with a point inside the Long range whose Float is not
- **WHEN** a source has `#c=2147483646.0` or `#c=2147483647.0`
- **THEN** the constants are 2147483646 and 2147483647, their written values (before: "Numeric Over Flow", their Float is 2^31; #1325)

#### Scenario: Whole arithmetic beyond the Long range
- **WHEN** a source has `#c=2147483647+1` or `#c=65536*65536`
- **THEN** the constants are -2147483648 and 0, the value wrapped to 32 bits, as with the originals, and each line gives the warning of a decimal constant that wraps to 32 bits (#1321)

#### Scenario: A constant computed in Float
- **WHEN** a source has `#c=1.5*3`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: A value that is not whole
- **WHEN** a source has `#c=1.9`, `#c=Pi`, `#c=32767.9`, `#c=1.5 LSR 1`, `#c=3.5 ASR 1`, `#c=-(1.5 LSR 1)`, `MOVEQ #1.5,d0`, `Dcb.b 1.5,0` or `z.l=~1.5~`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as with the originals (before: 1, 3, 32767, 0, 1, -1, 1, 1 and 1)

#### Scenario: A negated value that is not whole
- **WHEN** a source has `#c=-1.5`, `#c=-Pi` or `MOVEQ #-1.5,d0`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as with the originals

#### Scenario: A written fraction the Float loses
- **WHEN** a source has `#k=-2147483648.5`, `#k=-2147483648.00002`, `#k=-2147483647.5`, `#k=-100000000.5` or `#k=100000000.5`
- **THEN** the compile stops with "Illegal Constant Expression" at that line: whether the value is whole and whether it is inside the Long range are decided by the written value (before #1319 the Float, which has no fraction from 2^23 on, was taken as the whole value, `#k=-2147483648.5` -2147483648)

#### Scenario: A whole value reached through a point
- **WHEN** a source has `#c=2.0`, `#c=1.5 LSL 1`, `#c=4 LSL 1.5` and `#c=2.5 AND 1`
- **THEN** the constants are 2, 3, 8 (with the warning `constfrac`) and 0 (with `constfrac`); the originals refuse all four ("Illegal Constant Expression" for `#c=2.0` and `#c=4 LSL 1.5`, "Illegal Operator for Type" for the others; measured with blitz2 1.95, task 7.4/#1297)

#### Scenario: A negated whole value reached through a point
- **WHEN** a source has `#c=-2.0`, `#c=-2147483648.0`, `#c=-1.5 LSL 1`, `CNIF -2.0` or `MOVEQ #-2.0,d0`
- **THEN** the constants are -2, -2147483648 and -3, the condition is true and the operand is -2, as for `#c=2.0` (before: "Illegal Constant Expression", as in the originals, #1296)

#### Scenario: A library that cannot be used in a constant
- **WHEN** a constant expression needs a library routine that the previous commit's compiler refuses in a constant
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: Division by zero of two constants
- **WHEN** a source has `x=1/(2-2)+nofunc{}`
- **THEN** the compile stops with the error the previous commit's compiler gives first, at that line

### Requirement: A library-dependent constant takes the port's rule
Where a constant's value depends on the library loaded (a `*` of `lmullib`, a `Mod` of `modlib`), the compiler SHALL fold it by the port's rule in C, the value of the port's libraries, also with another library set (the user's decisions of 2026-12-07). For a decimal calculation beyond the Long range (requirement "A decimal constant calculation beyond the Long range keeps its exact value") this holds only where a whole value is needed: there it is the low 32 bits, the port's lmullib product, with the warning of a decimal constant that wraps to 32 bits; every other consumer takes its exact value (the user, 2026-12-09: "Narrow the old rule (Recommended)").

#### Scenario: A constant product beyond 32 bits
- **WHEN** an operand of the inline assembler is `196608*30000`
- **THEN** its value is 1603272704, the product modulo 2^32, with the port's and with the CD's lmullib, and the line gives the warning of a decimal constant that wraps to 32 bits

#### Scenario: The same product where no type is wanted
- **WHEN** a program executes `NPrint 196608*30000`
- **THEN** it prints 5.89824E+9, the exact product (before: 1603272704)

### Requirement: A constant with a point is read by its operands
A constant with a point or an exponent SHALL be read by its operands. Beside a whole operand (a Byte, Word or Long value) in a comparison (`=`, `<>`, `<`, `>`, `<=`, `>=`, and the `Case` of a `Select`), a constant whose value is whole and lies from -(2^47-1) to 2^47-1 SHALL be the whole constant of that value (`w=36864.0` compares as `w=36864`, `3.6864E4` as `36864`, `l=4294967294.0` as `l=4294967294`), and so SHALL a calculation of decimal numbers with a point (literals with a point or an exponent, decimal whole literals and decimal `#` constants; no number written with `$` or `%`, no `Pi`; the operators `+`, `-`, `*`, `/`, `Mod` and the minus sign) whose exact value after the fold has the denominator 1 (`w=36864.0+0`, `w=73728.0/2` and `w=36863.5+0.5` compare as `w=36864`). `=`, `<>` and `Case` then take the bit pattern of the width as D-057 says: of a Byte or Word value as the requirements "A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for" and "A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for" say, beside a Long a value from 2147483648 to 4294967295 as the Long of its bit pattern (requirement "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value"), and a value outside the unsigned range of the width SHALL be compared exactly (`=` and `Case` never match, `<>` is always true); each such constant read as a bit pattern gives the warning of requirement "A decimal constant compared as a bit pattern warns" of `compiler/warnings`. `<`, `>`, `<=` and `>=` stay mathematical, comparing the value without a Float (`w<36864.0` is true for every word, as `w<36864`). Everywhere else (arithmetic, assignments, a Quick or Float operand, a constant that is not whole), except where requirements "A whole number written with a point is its whole value where a whole value is taken" and "A decimal calculation with a point whose exact value is whole keeps its low 32 bits where a whole value is needed" take its whole value, a constant with a point SHALL never be whole: it SHALL be a Quick when its value is exact in 16.16 or when a Quick is the other operand of the same operator, also with a unary minus before the constant; else the Float of the written value. Read as a Quick, it SHALL be its written value read from its digits, the magnitude cut down to 1/65536, a minus before it an operator (the original cuts its FFP value: kind F, #1250). A calculation and a value from 2147483648 up compared as a whole constant are task 3.6 of decimal-constant-intent (`#1334`), an intended deviation from the originals, which compare them as Floats and refuse a literal with a point from 8388608 up (the user: "`36863.5+0.5` ist doch `36864.0`? Also müsste sich das doch identisch verhalten?", "Ja, genau so meine ich das", "Ja, als Aufgabe 3.6 planen lassen. [...] Die kleineren Lücken kannst du gleich mit erledigen lassen.", D-057).

#### Scenario: A point and no fraction
- **WHEN** a program executes `NPrint 3/2.0` and `NPrint 7/2.0+0.5`
- **THEN** it prints 1.5 and 4 (before: 1 and 3.5; the original: 1 and 3; #1231)

#### Scenario: Beside a Quick
- **WHEN** a program evaluates `If q=0.1` with `q=0.1` and `x.q=(0.1=0.1)`, `y.q=(1.3<1.3)`
- **THEN** the condition is true, x is -1 and y is 0 (#1230)

#### Scenario: Under a unary minus and beyond the exact value
- **WHEN** a program evaluates `x.q=q+(-0.1)` with `q=3`, `y.q=q2+30000.3` with `q2=1` and executes `NPrint q3*(-0.3)` with `q3=157`
- **THEN** x is $0002E667, y is $75314CCC (before and in the original: $75314D00, the FFP value cut) and it prints -47.0981, as the original

#### Scenario: Beside whole numbers
- **WHEN** a program evaluates `r.l=l*0.5` with `l.l=-3`, `r2.l=l2*0.1` with `l2.l=100` and executes `NPrint l3*0.001` with `l3.l=1000000`
- **THEN** r is -2 (0.5 is exact: a Quick; before: -1), r2 is 10 and it prints 1000 (0.1 and 0.001 are not exact: Floats)

#### Scenario: Beside a Quick variable
- **WHEN** a program evaluates `x.q=q+0.1` with `q=1`
- **THEN** x is $00011999

#### Scenario: The written value, not the FFP value
- **WHEN** a program evaluates `x.q=30000.3`, `y.q=13333.2`, `z.q=128.1`, `w.q=q+32767.9999` with `q=0`, and reads `Data.q 30000.3` into `d.q`
- **THEN** x and d are $75304CCC, y is $34153333, z is $00801999 and w is $7FFFFFF9 (before: $75304D00, $34153340, $0080199A, and a Float operand for w)

#### Scenario: A whole value with a point beside a Word in a comparison
- **WHEN** a program evaluates `r.l=(w=36864.0)`, `r2.l=(w<36864.0)`, `r3.l=(w>=-32768.0)`, `r4.l=(w<40000.0)` and `r5.l=(w=3.6864E4)` with `w.w=$9000`
- **THEN** r is -1 (the whole constant 36864 as the bit pattern: `w=36864`), r2 is -1 (-28672 is less than 36864: `w<36864`), r3 is -1, r4 is -1 and r5 is -1; none is a Float comparison

#### Scenario: A whole value with a point beside a Byte or Long in a comparison
- **WHEN** a program evaluates `r.l=(a=144.0)`, `r2.l=(a<40000.0)` with `a.b=$90` and `r3.l=(l=100000.0)`, `r4.l=(l<100000.0)` with `l.l=100000`
- **THEN** r and r2 are -1, r3 is -1 (as `l=100000`) and r4 is 0 (as `l<100000`), both compared without a Float

#### Scenario: A value that is not whole, and arithmetic
- **WHEN** a program evaluates `r.l=(w=36864.5)` with `w.w=$9000` and `x.l=w+36864.0`
- **THEN** r is 0 (not whole: as before) and x is 8192: the constant keeps its value and is not whole in arithmetic


#### Scenario: A whole-valued calculation with a point beside a Word
- **WHEN** a program evaluates `r.l=(w=36864.0+0)`, `r2.l=(w=73728.0/2)`, `r3.l=(w=36864.0*1)`, `r4.l=(w<>36864.0+0)` and `r5.l=(w<36864.0*1)` with `w.w=-28672`, and executes `Select w` with the same `w` and the cases `Case 36864.0+0` and `Default`
- **THEN** r, r2 and r3 are -1, r4 is 0, r5 is -1 and it takes the case, as for `w=36864` (before: 0, 0, 0 and -1, compared as Floats; r5 and the case as now), and each equality and the case give `decpattern`

#### Scenario: A whole value with a point beside a Long from 2147483648 to 4294967295
- **WHEN** a program evaluates `r.l=(l=4294967294.0)`, `r2.l=(l=4294967293.5+0.5)` and `r3.l=(l<>4294967294.0)` with `l.l=-2`, `r4.l=(m=4294967294.5+0.5)` with `m.l=-1`, and executes `Select l` with `l.l=-2` and the cases `Case 4294967294.0` and `Default`, and `Select l` with the cases `Case 4294967293.5+0.5` and `Default`
- **THEN** r, r2 and r4 are -1, r3 is 0 and both `Select` take their case, as for `l=4294967294` (before: 0, 0, -1, 0 and `Default` twice), and each equality and case gives `decpattern`

#### Scenario: Outside the unsigned range and in an ordering comparison
- **WHEN** a program evaluates `r.l=(l=4294967296.0*1)` and `r2.l=(l<4294967296.0*1)` with `l.l=1`, and `r3.l=(w=73728.0+0)` with `w.w=8192`
- **THEN** r is 0, r2 is -1 and r3 is 0: compared exactly, without `decpattern`

#### Scenario: The exact value, not the Float
- **WHEN** a program evaluates `r.l=(l=16777217.0+0)` with `l.l=16777216` and `r2.l=(m=16777217.0+0)` with `m.l=16777217`
- **THEN** r is 0 and r2 is -1, the whole value 16777217 compared (before: compared as Floats, measured by task 3.6)

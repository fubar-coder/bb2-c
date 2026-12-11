## RENAMED Requirements

- FROM: `### Requirement: A whole literal that does not fit a Long is refused`
- TO: `### Requirement: A lone decimal whole literal beyond the Long range is read as its decimal calculation`

## MODIFIED Requirements

### Requirement: A lone decimal whole literal beyond the Long range is read as its decimal calculation
A whole literal written in decimal from 2147483648 up to 2^47-1, also under minus signs, SHALL be read as the decimal calculation of the same value (#1321) where no other requirement reads it: exact where no whole value is needed; modulo 65536 with `quickwrap` under a Quick destination; its low 32 bits with `decwrap` where a whole value is needed and as a `Data.l` value; `Data.f` takes it exact. Beyond ±(2^47-1) "Numeric Over Flow". Kind F, #1328 (the user: "Ich stimme zu", "Zu 2: OK", "C1-C5: OK", "Q0: OK").

#### Scenario: Where no whole value is needed
- **WHEN** a program executes `NPrint 2147483648`, `NPrint Str$(4294967296)`, `f.f=3000000000`, `g.f=h*2147483648` with `h.f=0.5`, `NPrint k+2147483648` with `k.l=1` and `If 4294967296 Then NPrint "t"`
- **THEN** it prints 2.147483E+9 and 4.294967E+9, f is 3E+9, g is 1.073741E+9, it prints 2.147483E+9 and t, the values of `2147483647+1` and `65536*65536` there (before: -2147483648, "Numeric Over Flow", -1.294967E+9, -1.073741E+9, -2147483647 and "Numeric Over Flow"; the originals: the Long of the low 32 bits)

#### Scenario: Comparisons that no other requirement reads
- **WHEN** a program evaluates `If g<2147483648` with `g.f=1`, and a source has `CNIF 2147483648>0` and `CNIF 4294967295=-1` around a line
- **THEN** the condition is true and the line is compiled, as for `2147483647+1`, and `CNIF 4294967295=-1` is false, the comparison being exact (before and in the originals: the Long -2147483648, so the first condition false and `CNIF 4294967295=-1` true); the user, 2026-12-11: "also exakter Vergleich. Option (a)"

#### Scenario: Under a Quick destination
- **WHEN** a program evaluates `q.q=2147483648`, `q2.q=4294967295` and `q3.q=10000000000`
- **THEN** q is 0, q2 is -1 and q3 is -7168, the whole number modulo 65536, and each line gives `quickwrap` (before: no warning for the first two, "Numeric Over Flow" for the third)

#### Scenario: A whole constant beyond the Long range where a Long is wanted
- **WHEN** a source evaluates `r.l=4294967295`, `l.l=2147483648`, `w.w=3000000000`, `r2.l=4294967296`, `r3.l=5368709117`, `r4.l=47244640255`, `b.b=4294967301`, defines `#c=4294967297` and `#k=2147483648`, calls a statement `s{p.l}` as `s{4294967296}`, has `Dc.l 3000000000`, `MOVE.l #4294967295,d0`, `Dim a.b(4294967299)` and evaluates `t.l=4294967296 LSR 1` and `u.l=k+4294967297` with `k.l=1`
- **THEN** r is -1, l is -2147483648, w is 24064, r2 is 0, r3 is 1073741821, r4 is -1, b is 5, #c is 1, #k is -2147483648, p is 0, the `Dc.l` value is -1294967296, the operand is -1, the array has the size of `Dim a.b(3)`, t is 0 and u is 2, and each line gives `decwrap` (before: the same values without a warning up to 4294967295, "Numeric Over Flow" from 4294967296; the originals: the same values without a warning where they accept the literal, "Numeric Over Flow" where the reading of a digit overflows, `reports/analysis.md` section 3)

#### Scenario: Data.l
- **WHEN** a program reads `Data.l 4294967301,2147483648,-2147483648` into Long variables
- **THEN** it reads 5, -2147483648 and -2147483648; the line gives `decwrap` once, for the first two values, and not for `-2147483648` (before: "Numeric Over Flow"; the original: the same values without a warning)

#### Scenario: Data.f
- **WHEN** a program reads `Data.f 3000000000,4294967296,-3000000000` into Float variables
- **THEN** it reads 3E+9, 4.294967E+9 and -3E+9, as `f.f=3000000000` and without a warning (before: the Float of the Long -1294967296 for the first, "Numeric Over Flow" for the second, by reading, probed by task 2.1; the originals: the Float of the low 32 bits); the user, 2026-12-11: "Q3: (a) für beide"

#### Scenario: The bit patterns of a Long stay
- **WHEN** a program evaluates `r.l=4294967295` and `r2.l=-2147483648`
- **THEN** r is -1 and r2 is -2147483648, as in the original; the first line gives `decwrap` (#1328), the second none

#### Scenario: The details of the reading
- **WHEN** a source has a whole literal written in decimal from 2147483648 up to 2^47-1 (also under minus signs) that requirements "A whole constant beyond the Long range beside a Quick is a 48.16 constant" and "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value" do not read
- **THEN** it is a 48.16 constant of its written value where requirement "A decimal constant calculation beyond the Long range keeps its exact value" makes the calculation one (`NPrint`, `Str$`, an untyped parameter, a Float destination or parameter, beside a Float, a comparison beside a Float and of two constants, also in a constant evaluation, a condition); its low 32 bits with `decwrap` where that requirement keeps the low 32 bits (a Byte, Word or Long destination or typed parameter, a `#` constant, `CNIF E`, `Dc`, `Dcb`, the inline assembler, `~E~`, an array index or size, a shift or bit operand, beside a whole value under a whole destination) and as a `Data.l` value; a value whose sign makes it fit the Long range (`-2147483648`, also in `Data.l`) is that Long without a warning; the originals take the low 32 bits as a Long without a warning and wrap 4294967296 and more silently or refuse it (the user, 2026-12-11, round `issues-2026-12`: "Ich stimme zu" for the whole uses, "Zu 2: OK" for a Quick destination, "Punkt 4, Option (b), C1-C5: OK" for the limit, #1248, `Data.l` and the new warnings; it replaces #1248's "Numeric Over Flow" from 4294967296 up to 2^47-1)

#### Scenario: Inside the Long range and patterns
- **WHEN** a source evaluates `r2.l=2147483647`, `r3.l=$FFFFFFFF` and `NPrint $FFFFFFFF`
- **THEN** r2 is 2147483647, r3 is -1 and it prints -1, as before, without a warning

#### Scenario: Beyond 48 bits
- **WHEN** a program contains `x.q=q+140737488355328`, another one `NPrint 140737488355328`, another one `r.l=-140737488355328`
- **THEN** compiling each gives "Numeric Over Flow" at its line, as before and in the originals

### Requirement: A whole constant takes its smallest type
A constant written without a point SHALL be a Byte from -128 to 127, a Word from -32768 to 32767, else a Long; `DEFTYPE` SHALL NOT change it. A `$` or `%` constant SHALL be whole. A minus before a constant SHALL be the unary minus, one step wider (`-8` a Word). A whole constant beyond the Long range SHALL be read as requirements "A whole constant beyond the Long range beside a Quick is a 48.16 constant" and "A lone decimal whole literal beyond the Long range is read as its decimal calculation" say.

#### Scenario: Constants in a sum
- **WHEN** a program executes `NPrint 100+100` and `NPrint 20000+20000`
- **THEN** it prints 200 and 40000

#### Scenario: A negated constant
- **WHEN** a program executes `NPrint -8 LSR 1`
- **THEN** it prints 2147483644, as the original (`-8` a Word, shifted as a Long; before: 32764)

#### Scenario: DEFTYPE has no influence
- **WHEN** a program with `DEFTYPE .f` evaluates `x.l=7/2`
- **THEN** x is 3

### Requirement: A number with a point or an exponent is read up to the range of a Float
A number written with a point or an exponent SHALL compile to its written value rounded to the nearest Float, whatever the number of its digits before and after the point; "Numeric Over Flow" SHALL be reported only when that value is above the largest Float, and a value below the smallest Float SHALL be 0. This holds for every such literal, also where the original's reader gives the neighbouring Float (`1.3`: $A6666641, the original $A6666741): a declared deviation, kind B, so that a lone literal and the same literal in a constant expression are equal. A literal that is exactly a Float (`1.5`, `.25`, `8388607.0`) is the same as in the original. An intended deviation from the original, which refuses a whole part or a fraction of 8388608 or more (kind F, #1239).

#### Scenario: A whole part of 2^23 and more
- **WHEN** a program evaluates `rf.f=8388608.0`, `rg.f=2147483647.0`, `rh.f=-2147483648.0` and `ri.f=9000000e1`
- **THEN** rf is 8388608, rg is 2^31 (`$80000060`), rh is -2^31 and ri is 90000000 (the original: "Numeric Over Flow" for each)

#### Scenario: A fraction of 8388608 and more
- **WHEN** a program evaluates `rf.f=3.14159265`, `rg.f=3.1415926535`, `rh.f=.123456789` and `ri.f=2.147483647e9`
- **THEN** rf and rg are `$C90FDB42`, rh is 0.123456789 rounded to the nearest Float and ri is 2^31 (the original: "Numeric Over Flow" for each)

#### Scenario: A whole part from 2^32
- **WHEN** a program evaluates `rf.f=4294967296.0` and `rg.f=5000000000.0`
- **THEN** rf is 2^32 (`$80000061`; before and in the original: 0, the whole part wrapped) and rg is 5000000000 (`$9502F961`; the original: "Numeric Over Flow")

#### Scenario: The largest Float and beyond
- **WHEN** a program contains `rf.f=9223371487098961920.0`, and another one `rg.f=10000000000000000000.0`
- **THEN** rf is the largest Float (`$FFFFFF7F`), and compiling the other gives "Numeric Over Flow" at its line

#### Scenario: A value between two Floats
- **WHEN** a program evaluates `rf.f=16777217.0` and `rg.f=l` with `l.l=16777217`
- **THEN** rf equals rg: a whole part above 2^24 is rounded as the conversion of a Long

#### Scenario: A fraction of 10 and more digits
- **WHEN** a program evaluates `rf.f=0.0000000001`
- **THEN** rf is 1e-10 rounded to the nearest Float (before and in the original: about 7.09e-10, the divisor 10^10 wrapped)

#### Scenario: Literals the original reads are unchanged
- **WHEN** a program contains `1.5`, `8388607.0` and `.25`
- **THEN** each compiles to the same FFP value as before this change

#### Scenario: A literal that is not exactly a Float
- **WHEN** a program evaluates `f.f=1.3` and `g.f=1.3+0`
- **THEN** f and g are both $A6666641 (before this change f was $A6666741, as the original); the other literals that are not exactly a Float (`0.1`, `1e10`, `1.0e5`, `32767.9999`) are their nearest Float, which can differ from the value before this change in the last bit

#### Scenario: A number without a point or an exponent
- **WHEN** a program contains `r.l=99999999999`, another one `r.l=999999999999999`
- **THEN** r is 1215752191, the low 32 bits of the written value, with `decwrap` (requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation"; before: "Numeric Over Flow"), and compiling the other, beyond 2^47-1, gives "Numeric Over Flow" at its line, as before

### Requirement: A constant evaluation keeps its values and errors
A constant evaluation (a `#` constant, a `CNIF` or `CSIF` condition, a `Data` value, an array or field size, the count of `Dcb` or `Ds`, an operand of the inline assembler, a `~` constant) SHALL give the value and the compile error, with its message and line, that the previous commit's compiler gives. It takes whole values only: a value that is not whole SHALL be refused with "Illegal Constant Expression", as the originals refuse it (#1297; the user: "Ablehnen wie das Original (Recommended)"), and a whole value SHALL be taken, also where a constant with a point leads to it, which the originals refuse (an intended deviation, kind B; the user: "Bleibt, als Abweichung erklärt (Recommended)"); a constant with a point whose written value is whole SHALL be taken by that value, not by its Float (#1325); a Float operation in it is refused, but a minus sign before a constant with a point is not a Float operation there (#1296; the user: "`#c=-2.0` soll nicht **als**, sondern **wie** `#c=2.0` angenommen werden", its value -2). A value with a point beyond -(2^47-1) to 2^47-1 by its written value SHALL be refused with "Numeric Over Flow" (#1300), the error the originals give for a literal with a point whose whole part is 8388608 or more; a lone constant with a point whose written value is whole and beyond the Long range inside that range SHALL keep the low 32 bits of its written value with a warning (requirement "A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed", #1328). A decimal calculation of whole constants beyond the Long range, and a lone whole literal written in decimal beyond the Long range (requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation", #1328), that is the value taken SHALL keep its low 32 bits with a warning, a comparison in the evaluation SHALL compare its exact value, and beyond -(2^47-1) to 2^47-1 it SHALL be refused with "Numeric Over Flow" (requirement "A decimal constant calculation beyond the Long range keeps its exact value").

#### Scenario: A Float value beyond the Long range
- **WHEN** a source has `#c=5000000000000000000.0`, `#c=2147483648.0`, `#c=4294967296.0`, `#c=1E10`, `CNIF 5000000000000000000.0`, `MOVE.l #5000000000000000000.0,d0`, `Dcb.l 1,5000000000000000000.0` or `a.l=~5000000000000000000.0~`
- **THEN** the compile stops with "Numeric Over Flow" at that line for each form with `5000000000000000000.0`, beyond 2^47-1, as before; `#c=2147483648.0`, `#c=4294967296.0` and `#c=1E10` are -2147483648, 0 and 1410065408, the low 32 bits of their written values, each with `decwrap` (#1328; before: "Numeric Over Flow", #1300; before #1300: the value wrapped or 0); blitz2 1.95 and 2.10 give "Numeric Over Flow" for each but `4294967296.0` and `1E10`, which they refuse with "Illegal Constant Expression" as every Float there (measured with both, #1300)

#### Scenario: A whole literal beyond the Long range
- **WHEN** a source has `#c=4294967297`, `#k=2147483648`, `CNIF 4294967296` around a line, `Dcb.l 1,3000000000` and `MOVE.l #4294967295,d0`
- **THEN** #c is 1, #k is -2147483648, the condition is false (0) and the line is not compiled, the `Dcb` value is -1294967296 and the operand -1, each line with `decwrap` (#1328; before: "Numeric Over Flow" for `4294967297` and `4294967296`, the others the same values without a warning)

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

### Requirement: The notation of a whole constant decides only its type
The notation of a whole constant SHALL decide only its type: a constant written in decimal SHALL take the type of its value (Byte, Word or Long; beyond the Long range a 48.16 constant of its exact value where requirements "A decimal constant calculation beyond the Long range keeps its exact value", "A lone decimal whole literal beyond the Long range is read as its decimal calculation", "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value" and "A whole constant beyond the Long range beside a Quick is a 48.16 constant" take it so); a constant written with `$` or `%` up to $7FFFFFFF SHALL be its positive value, from $80000000 to $FFFFFFFF the Long of its bit pattern (`$FFFFFFFF` is -1); a calculation with at least one number written with `$` or `%` (or a `#` constant whose definition has at least one such number or such a `#` constant, also a mixed definition such as `#x=$8000+12`) SHALL be a Long and SHALL wrap to 32 bits; a `#` constant whose definition has none of them is decimal. A comparison of a Byte, Word or Long with such a constant SHALL follow D-057: `=`, `<>` and `Case` the bit pattern of the width (a constant from the unsigned range of the width is the value it stands for; outside it compared exactly), the ordering comparisons (`<`, `>`, `<=`, `=<`, `>=`, `=>`) the constant's typed value, signed; no comparison SHALL be unsigned. For `$` and `%` constants this is the behaviour of the previous commit and of the originals. A lone decimal constant beyond the Long range outside those comparisons (`NPrint 2147483648`) SHALL be read as its decimal calculation (requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation", #1328). The rule of the round `first-release` (the user: "Die Hex-Repräsentation sollte also schon anders behandelt werden als die dezimale Darstellung, aber nur Einfluss haben auf den Typen.", "Ja, genau so meine ich das", "In decision-candidates.md (und auch für diese Runde)"; for the ordering comparisons rule A of design Q17; for a `#` constant from a mixed definition design Q20, "Hmmm, also ich tendiere zu Option 1.").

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
A constant with a point or an exponent whose written value is whole SHALL be that whole value wherever a whole value is taken from it: in a constant evaluation (a `#` constant, a `CNIF` condition, the count of `Dcb` or `Ds`, a `Dcb` value, an operand of the inline assembler, a `~` constant), in the `Case` of a Byte, Word or Long `Select`, under a Long, Word or Byte destination or parameter, and in the Long range check of a constant evaluation; the Float of the literal SHALL NOT decide its value there. Beyond the Long range such a lone constant SHALL keep the low 32 bits of its written value there (requirement "A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed", #1328). Under a Word or Byte destination it SHALL keep the low 16 or 8 bits of that value. A Float destination, a Float operation and every place that reads it as a Float SHALL keep its Float. A fix of a bug of the port (#1325; the user: "Zu #1325: Ich habe aber auch gesagt, dass eine Zahl mit \".0\" auch als Ganzzahl betrachtet werden kann.", "Ok, dann Option 1").

#### Scenario: A constant evaluation
- **WHEN** a source has `#c=16777217.0`, `#d=-16777217.0`, `#e=100000001.0`, `MOVE.l #16777217.0,d0`, `Dcb.l 1,16777217.0` and `r.l=~33554435.0~`
- **THEN** #c is 16777217, #d is -16777217, #e is 100000001, the operand and the `Dcb` value are 16777217 and r is 33554435 (before: 16777218, -16777218, 100000000, 16777218, 16777218 and 33554436, the Float's values; the originals refuse each literal with "Numeric Over Flow")

#### Scenario: The Long range by the written value
- **WHEN** a source has `#c=2147483646.0`, `#d=2147483647.0`, another one `#k=2147483648.0`
- **THEN** #c is 2147483646 and #d is 2147483647 (before: "Numeric Over Flow", their Float is 2^31), and #k is -2147483648, the low 32 bits of its written value, with `decwrap` (#1328; before: "Numeric Over Flow")

#### Scenario: Whole destinations
- **WHEN** a program evaluates `l.l=16777217.0`, `w.w=16777217.0`, `b.b=16777217.0` and `m.l=2147483647.0`
- **THEN** l is 16777217, w is 1, b is 1 and m is 2147483647 (before: 16777218, 2, 2 and, without overflow checking, -2147483648)

#### Scenario: A Case of a Long Select
- **WHEN** a program executes `Select l` with `l.l=16777217` and the case `Case 16777217.0`
- **THEN** the case is taken (before: it matched 16777218, not 16777217)

#### Scenario: A Float keeps its Float
- **WHEN** a program evaluates `f.f=16777217.0` and `g.f=l` with `l.l=16777217`, and `r.l=k+16777217.0` with `k.l=1`
- **THEN** f equals g, as before, and r is the Float addition's value, as before

## ADDED Requirements

### Requirement: A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed
A lone constant with a point or an exponent whose written value is whole and beyond the Long range, up to ±(2^47-1), SHALL take the low 32 bits of its written value wherever a whole value is needed (the places of the calculation `E*1`), the low 16 or 8 bits of these under a Word or Byte destination, with the warning `decwrap`. Kind F, #1328 (the user, 2026-12-11: "Zu 1: (b)", "C1-C5: OK").

#### Scenario: Whole destinations
- **WHEN** a program evaluates `r.l=1e10`, `r2.l=4294967297.0`, `r3.l=-1e10`, `w.w=1e10` and `b.b=1e10`
- **THEN** r is 1410065408, r2 is 1, r3 is -1410065408, w is -7168 and b is 0, the low bits of the written values as for `1e10*1` and `4294967297.0*1`, and each line gives `decwrap` (before: the same values but r2 0, the Float's, with `longwrap` for the Long destinations and without a warning for the Word and the Byte)

#### Scenario: A constant evaluation and the inline assembler
- **WHEN** a source has `#c=1e10`, `Dc.l 1e10`, `MOVE.l #1e10,d0` and `Data.l 1e10` read into a Long variable
- **THEN** the constant, the `Dc.l` value, the operand and the `Data.l` value are 1410065408, each line with `decwrap` (before: "Numeric Over Flow", "Bad Data" for `Data.l`; the user, 2026-12-11: "Q3: (a) für beide", `Data.l` with a point as `Dc.l 1e10`)

#### Scenario: A shift and a bit operand
- **WHEN** a program evaluates `t.l=1e10 LSR 1` and `u.l=k AND 1e10` with `k.l=-1`
- **THEN** t is 705032704 and u is 1410065408, as for `(1e10*1) LSR 1`, each line with `decwrap` (before: "Illegal Operator for Type")

#### Scenario: A value that is not whole and the Float readings
- **WHEN** a program evaluates `r.l=3000000000.5`, `f.f=1e10`, `q.q=1e10` and executes `NPrint 1e10`
- **THEN** r is -1294967296 with `longwrap`, f is 1E+10, q saturates and it prints 1E+10, as before

#### Scenario: Beyond 2^47
- **WHEN** a program evaluates `r.l=1e15`, and a source has `#c=1e15`
- **THEN** r is -1543503872, the Float's conversion, with `longwrap`, and compiling the other gives "Numeric Over Flow" at its line, as before and as the calculation `1e15*1` (design Q2)

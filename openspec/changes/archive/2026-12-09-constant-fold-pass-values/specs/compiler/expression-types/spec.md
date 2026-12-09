## RENAMED Requirements

- FROM: `### Requirement: A constant expression gives the value of its variable form`
- TO: `### Requirement: A constant expression is computed like its variable form`

## MODIFIED Requirements

### Requirement: A constant expression is computed like its variable form
Folding SHALL type a constant expression by the same rules as its variable form (the same expression with each constant replaced by a variable of the constant's type: a whole constant its smallest type, a constant with a point by the requirement "A constant with a point is read by its operands"), independent of whether a constant is the left or the right operand, and SHALL compute and round it in the same way. A fold that computes with the exact written values (requirement "A Float-class constant expression is computed with the written decimal values") MAY differ from the variable form by the rounding of a written value to the variable's type. This is a direction, not an absolute limit: for a Float or a Quick small differences that do not show in practical use are allowed, also where the difference is more than the last bit of the destination type (`q.q=30000.3+0` against `f.f=30000.3 : q=f`).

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

### Requirement: Only the Float reading of a constant takes its FFP value
A constant with a point SHALL be read from its digits in every reading but the Float one: as a Quick, as a 48.16 constant, in the test whether it is whole (the Byte sizing of a constant) and by `Data.q` and `Data.b` (#1250). Read as a Float it SHALL be the nearest FFP value of its decimal text, a lone constant as well as a constant inside an expression (not the FFP value the original's reader gives where that is the neighbour: a declared deviation, kind B). Inside a constant expression of Float class it is its exact written decimal value (requirement "A Float-class constant expression is computed with the written decimal values"), so `f.f=1.3` and `f.f=1.3+0` are equal.

#### Scenario: A Float keeps its FFP value
- **WHEN** a program evaluates `f.f=30000.3 : x.q=f` and `g.f=1.3`
- **THEN** f is the nearest FFP value of 30000.3 and x is $75304D00: the Float is read as a Float, the conversion is that of a Float; g is $A6666641, the nearest FFP value of 1.3 (the original's reader: $A6666741)

#### Scenario: Exact by its digits
- **WHEN** a program evaluates `r.l=w AND 0.0000152587890625` with `w.w=5` and `r2.l=l/0.0000152587890625` with `l.l=3`
- **THEN** the constant (1/65536, 16 fraction digits) is exact in 16.16, a Quick also beside a whole operand: r is 0 (its whole part 0) and r2 is 196608, computed in 48.16 (before: a Float, which `AND` refused; the original refuses the literal, #1239)

#### Scenario: Inside a Float-class constant expression
- **WHEN** a program evaluates `q.q=30000.3+0`
- **THEN** q is $75304CCC (300003/10 cut), not the FFP value of 30000.3 cut ($75304D00)

## ADDED Requirements

### Requirement: A Float-class constant expression is computed with the written decimal values
A constant expression of Float class SHALL take each constant with a point at its exact written decimal value, be computed exactly, and be converted once at its destination: to a Float the nearest Float, to a Quick cut towards zero to 1/65536, to a whole number cut towards zero. Its value can differ from its variable form by the rounding of a written value to the variable's type, and a comparison of such constants can decide differently from its variable form (an intended deviation from the originals).

#### Scenario: A Float-class constant under a Quick destination
- **WHEN** a program evaluates `q1.q=0.1*3`, `q2.q=0.7*10`, `q3.q=1-32767.9999`, `q4.q=30000.3+0` and `q5.q=100.3*2`
- **THEN** q1 is $00004CCC, q2 is $00070000, q3 is $80010007, q4 is $75304CCC and q5 is $00C89999: the exact decimal value cut towards zero (the originals: $4CCB, $6FFFE, $80010000, $75304D00, $C8999A)

#### Scenario: A Float-class product inside a Quick division
- **WHEN** a program evaluates `z.q=352/(260*0.05)`
- **THEN** z is $001B13B1, 352/13 cut (the originals: $001B1562)

#### Scenario: Float operations of constants
- **WHEN** a program evaluates `f.f=0.1*3*10` and `g.f=a*b*c` with `a.f=0.1`, `b.b=3`, `c.b=10`
- **THEN** f is 3.0 ($C0000042), and g is the variable form's value ($C0000142 on the Kickstart ROM's mathffp, the originals' value of both)

#### Scenario: A lone constant and the same constant in a fold
- **WHEN** a program evaluates `f.f=1.3` and `g.f=1.3+0` and executes `If f=1.3+0 Then NPrint "a"`
- **THEN** f and g are both $A6666641, the nearest Float of 1.3 (the original's reader gives f $A6666741), and it prints a

#### Scenario: A comparison of Float-class constants
- **WHEN** a program executes `If 0.1*3=0.3 Then NPrint "a"` and `If x*3=0.3 Then NPrint "b"` with `x.f=0.1`
- **THEN** it prints a; whether it prints b is the comparison of the two Float values at run time

### Requirement: A constant with a point is never cut to a whole number before its operation
A constant with a point or an exponent SHALL keep its fraction in its operation, folded or not; only the destination's conversion SHALL cut the result.

#### Scenario: Never cut to a whole number before its operation
- **WHEN** a program evaluates `r.l=-1.3*l`, `w.w=-1.3*l` and `x.q=-1.3*l` with `l.l=10`, and `r2.l=-1.3*10`
- **THEN** r, w and r2 are -13 and x is $FFF30000, not -10 and $FFF60000 (the constant read as -1)

### Requirement: A constant beyond the exact arithmetic is still folded
A constant expression of Float class whose exact value the compiler cannot hold in 64-bit numerators and denominators SHALL still be folded to one constant: computed in Float one operation after the other in the order of its classes by the mathffp.library the compiler runs with, the value of its variable form.

#### Scenario: Products of small point constants
- **WHEN** a program evaluates `f.f=1E-6*1E-6*1E-6*1E-6` and `f2.f=a*a*a*a` with `a.f=1E-6`
- **THEN** f equals f2 when compiled on an Amiga or in the emulator, and the code of the first assignment is one move of a constant

#### Scenario: Within the exact arithmetic
- **WHEN** a program evaluates `f.f=0.1*0.1*0.1`
- **THEN** f is the nearest Float of 0.001 ($83126F37), written as one constant


## MODIFIED Requirements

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
- **WHEN** a program contains `r.l=99999999999`
- **THEN** compiling it gives "Numeric Over Flow" at its line, as before

### Requirement: Bit operators take the whole part of a fraction
`AND`, `OR`, `EOR`, `NOT`, `&`, `|` and `BitTst`, `BitSet`, `BitClr`, `BitChg` (either operand, the bit number too) SHALL accept a Quick operand or a constant with a point or a fraction on either side, under every wanted type, also a Float destination or parameter, and in an index, with its fraction cut (the whole part rounded down, as for a Quick under a Quick type so far). A constant with a point that is a Quick by the requirement "A constant with a point is read by its operands" (a constant expression of such constants too; the user: "Ja, auch Ausdrücke (Recommended)") SHALL be taken as a Quick variable of its value (the user: "Wie Quick-Variable. ABER: Wenn der Nachkommateil nicht 0 ist, dann soll eine Warnung ausgegeben werden"; for the bit-number operators: "Ja, mach beides so"); where the fraction it loses is not 0 the compiler SHALL give the warning `constfrac` (compiler/warnings). A constant that is a Float by that requirement (`0.1`, `30000.3`) and a Float variable SHALL be refused as before. The operands of a comparison that is an operand do not count, as its result is a whole boolean.

#### Scenario: A constant with a point in a comparison under a Float destination
- **WHEN** a program evaluates `rf.f=vw AND (vq>0.5)`, `rf.f=(0.5<vq) AND (1.5>vq)`, `rf.f=NOT (vq>0.5)` and `rf.f=vw AND (vq+0.5)` with `vw.w=3`, `vq.q=2.75`
- **THEN** rf is 3.0, 0.0, 0.0 and 3.0 (the Quick 3.25 cut to 3), as with a Quick variable in place of 0.5 (before: the fourth gave "Illegal Operator for Type", as in the original), and none gives `constfrac`: the 0.5 is not an operand of the operator

#### Scenario: A constant with a fraction as an operand under a Float destination
- **WHEN** a program evaluates `rf.f=vw AND 1.5` and `rf.f=Not 1.5` with `vw.w=3`
- **THEN** rf is 1.0 and -2.0 (before and in the original: "Illegal Operator for Type"), each line with the warning `constfrac`

#### Scenario: Both sides
- **WHEN** a program evaluates `rb.b=b AND 1.5`, `rb.b=1.5 AND b` and `rb.b=b AND 1` with `b.b=3`
- **THEN** all three give 1; the first two give `constfrac`, the third does not

#### Scenario: Other types and constants
- **WHEN** a program evaluates `x.w=w OR 2.5` with `w.w=4`, `r.l=2.5 EOR l` with `l.l=7`, `r.l=b AND -1.5` with `b.b=7`, `NPrint b AND 2.0` with `b.b=3` and `rb.b=Not 1.5`
- **THEN** it gets 6, 5, 6, 2 and -2, each but `b AND 2.0` with `constfrac` (a fraction of 0 is not cut)

#### Scenario: Constants only
- **WHEN** a program evaluates `rb.b=1.5 AND 3`, `NPrint 1.5 AND 3` and `r.l=(1.5 AND 3)+b` with `b.b=1`
- **THEN** it gets 1, 1 and 2, as `b AND 1.5` takes the fraction, each line with `constfrac`

#### Scenario: A bit number with a point
- **WHEN** a program evaluates `rl.l=a BitSet 1.5`, `rl.l=5 BitSet 1.5` and `rl.l=a BitSet qh` with `a.w=5`, `qh=1.5`, and `rl.l=5 BitTst 2.5`, `rl.l=5 BitClr 2.5`, `rl.l=5 BitChg 1.5` and `rl.l=1.5 BitSet 1`
- **THEN** rl is 7 three times (bit 1 set: the folded constant form gives the value of the variable form), then -1, 1, 7 and 3; each line with a constant with a fraction gives `constfrac`, the line with `qh` does not

#### Scenario: Later index
- **WHEN** a program compiled with and without runtime error checking contains `ja(1,vq AND 1.5)` with `vq.q=3`
- **THEN** it compiles and reads `ja(1,1)` in both builds

#### Scenario: Float variable
- **WHEN** a program contains `r.l=l AND f` with `f.f=1.5`, or `rb.b=Not 0.1` (a constant that is a Float)
- **THEN** compiling it gives "Illegal Operator for Type", as before

### Requirement: A shift count is a whole number
The count of `LSL`, `ASL`, `LSR` and `ASR` SHALL be whole: a Byte, Word, Long or Quick value (a Quick its whole part, rounded down), a Float refused. A constant with a point, or a constant expression that has a point, that is a Quick by the requirement "A constant with a point is read by its operands" SHALL be taken as a Quick variable of its value: its whole part, rounded down, and where the fraction is not 0 the warning `constfrac`. A count that is a Float by that requirement (`0.1`) SHALL be refused ("Illegal Operator for Type"; the user: "(a) ablehnen"). A count that is not constant and has a constant with a point in it SHALL be a Quick expression, also under a Float destination, rounded down at run time, without a warning (the user: "Ja, Quick, zur Laufzeit abgerundet (Recommended)"). A constant with a point as the shifted operand SHALL be a Quick of its value and be shifted with its fraction bits, also where the destination is a Float; where it is a Float by that requirement it is refused.

#### Scenario: A constant with a point as count
- **WHEN** a program executes `NPrint b LSL 2.0`, `NPrint b LSL 1.5` and `x.w=x LSL 2.0` with `b.b=3`, `x.w=3` and evaluates `rq.q=3 LSL 2.5`
- **THEN** it prints 12 and 6, x is 12 and rq is 12, the same as with a Quick variable in the place of the count, and `b LSL 1.5` and `3 LSL 2.5` give `constfrac` (before: "Illegal Operator for Type"; the original compiles it under a Byte or a Quick destination)

#### Scenario: A constant expression as count
- **WHEN** a program evaluates `r.l=l ASR (3/1.5)`, `r2.l=l ASR (3/2.0)` and `r.l=l LSL -(40000=1.5)` with `l.l=100000`
- **THEN** r is 25000, r2 is 50000 (the count 1.5 rounded down to 1, with `constfrac`; before: "Illegal Operator for Type", as in the original) and r is 100000

#### Scenario: A constant that is a Float as count
- **WHEN** a program contains `NPrint b LSL 0.1`
- **THEN** compiling it gives "Illegal Operator for Type"

#### Scenario: A constant with a point as the shifted operand
- **WHEN** a program evaluates `rb.b=1.5 LSL 2`, `r.l=1.5 LSL 2`, `NPrint 1.5 LSR 1`, `NPrint 2.0 LSL 1` and `NPrint 1.5 LSL qh` with `qh=2.5`
- **THEN** it gets 6, 6 (before: 4), .75, 4 and 6, none with `constfrac` (a shifted operand keeps its fraction bits)

#### Scenario: A count with a constant with a point in it
- **WHEN** a program evaluates `rf.f=q LSR (1.5*q)` and `rq.q=q LSR (1.5*q)` with `q=1.5`
- **THEN** rf is 0.375 and rq is 0.375 (the count 2.25 rounded down to 2 at run time, as `q LSR (qh*q)` with `qh=1.5`), no line gives `constfrac`, and neither is refused (before: the first gave "Illegal Operator for Type")

#### Scenario: Quick variables as count
- **WHEN** a program executes `NPrint x LSL q2`, `NPrint x LSL qh` and `NPrint x LSL qn` with `x.w=3`, `q2=2.0`, `qh=2.5`, `qn=2.99`
- **THEN** it prints 12, 12 and 12

#### Scenario: A Quick count beside a whole or Quick left operand
- **WHEN** a program executes `NPrint x LSR qh` with `x.w=3`, `qh=2.5` and evaluates `rl.l=q LSL qh` with `q=1.5`
- **THEN** it prints 0 (before: .75) and rl is 6 (before: 4)

### Requirement: A shift keeps the type of its left operand
A Quick left operand SHALL keep its fraction bits: `LSL`, `ASL`, `ASR` in 48.16, `LSR` on the 16.16 bits. A whole left operand (a Byte, Word or Long, a whole constant of any notation: decimal, `$`, `%`, a named constant, `On`/`True`) SHALL be converted to a Long and shifted in 32 bits by all four shifts, `LSL`, `ASL`, `LSR` and `ASR`, as the original; the result is a Long. The count SHALL be whole (a Quick, or a constant with a point as the Quick it is, rounded down) and SHALL NOT make the left operand fractional.

#### Scenario: A Quick under a Long
- **WHEN** a program evaluates `r.l=q LSL 2` with `q=1.5` and executes `NPrint q LSR 1` with `q=3`
- **THEN** r is 6 (before: 4) and it prints 1.5

#### Scenario: A whole shift beside a Quick
- **WHEN** a program executes `NPrint qa+3 LSR 3` and `NPrint qa+ba LSR bb` with `qa=1.25`, `ba.b=3`, `bb.b=3`, and evaluates `x.l=qa+3 LSR 3`
- **THEN** both print 1.25 and x is 1 (before: 1.625, 1.25 and 1)

#### Scenario: A Quick count
- **WHEN** a program executes `NPrint x LSR h` with `x.w=3`, `h=2.5`
- **THEN** it prints 0 (before and in the original: .75)

#### Scenario: The widths of whole shifts
- **WHEN** a program evaluates `x.w=w LSR 3` with `w.w=-3`, executes `NPrint b LSR 1` with `b.b=-8`, `NPrint w2 LSL 4` with `w2.w=$1000` and evaluates `r.l=1 LSL 17`
- **THEN** x is -1, it prints 2147483644 and 65536, and r is 131072, as the original (before: x 8191, it printed 124)

#### Scenario: Whole constants shifted right as a Long (#1244)
- **WHEN** a program evaluates `rl.l=$FFFFFFFF LSR 4`, `rl.l=-1 LSR 4`, `rl.l=On LSR 4`, `rl.l=#kn LSR 4` with `#kn=$FFFFFFFF`, `rl.l=($FFFFFFFF LSR 28)+vw` with `vw.w=3` and `rl.l=$FFFF0000 LSR 4`
- **THEN** rl is 268435455 four times, then 18 and 268431360, as the original (before: 15, 4095, 15, 15 and 3)

#### Scenario: ASR in any width
- **WHEN** a program executes `NPrint b ASR 1` with `b.b=-8` and evaluates `x.w=w ASR 1` with `w.w=-3`
- **THEN** it prints -4 and x is -2

#### Scenario: A Quick shifted in 48.16
- **WHEN** a program executes `NPrint q LSL 1` with `q=20000`
- **THEN** it prints 40000

#### Scenario: A shift under a Float destination
- **WHEN** a program evaluates `rf.f=b LSR 1` with `b.b=3`, `rf.f=q ASL 1` with `q=1.25`, `rf.f=3 LSL 2`, `rf.f=1.5 LSL b2` with `b2.b=2` and `rf.f=f LSR 1` with `f.f=1.5`
- **THEN** rf is 1.0, 2.5, 12.0 and 6.0, the shift converted to Float at the end (before and in the original: "Illegal Operator for Type"; for the fourth the port too), and the fifth gives "Illegal Operator for Type"

### Requirement: A constant evaluation keeps its values and errors
A constant evaluation (a `#` constant, a `CNIF` or `CSIF` condition, a `Data` value, an array or field size, the count of `Dcb` or `Ds`, an operand of the inline assembler, a `~` constant) SHALL give the value and the compile error, with its message and line, that the previous commit's compiler gives. It takes whole values only: a value that is not whole SHALL be refused with "Illegal Constant Expression", as the originals refuse it (#1297; the user: "Ablehnen wie das Original (Recommended)"), and a whole value SHALL be taken, also where a constant with a point leads to it, which the originals refuse (an intended deviation, kind B; the user: "Bleibt, als Abweichung erklärt (Recommended)"); a Float operation in it is refused.

#### Scenario: A constant computed in Float
- **WHEN** a source has `#c=1.5*3`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: A value that is not whole
- **WHEN** a source has `#c=1.9`, `#c=Pi`, `#c=32767.9`, `#c=1.5 LSR 1`, `#c=3.5 ASR 1`, `#c=-(1.5 LSR 1)`, `MOVEQ #1.5,d0`, `Dcb.b 1.5,0` or `z.l=~1.5~`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as with the originals (before: 1, 3, 32767, 0, 1, -1, 1, 1 and 1)

#### Scenario: A whole value reached through a point
- **WHEN** a source has `#c=2.0`, `#c=1.5 LSL 1`, `#c=4 LSL 1.5` and `#c=2.5 AND 1`
- **THEN** the constants are 2, 3, 8 (with the warning `constfrac`) and 0 (with `constfrac`); the originals refuse all four ("Illegal Constant Expression" for `#c=2.0` and `#c=4 LSL 1.5`, "Illegal Operator for Type" for the others; measured with blitz2 1.95, task 7.4/#1297)

#### Scenario: A library that cannot be used in a constant
- **WHEN** a constant expression needs a library routine that the previous commit's compiler refuses in a constant
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: Division by zero of two constants
- **WHEN** a source has `x=1/(2-2)+nofunc{}`
- **THEN** the compile stops with the error the previous commit's compiler gives first, at that line

## ADDED Requirements

### Requirement: A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for
In an equality comparison (`=`, `<>`) of a single Byte value and a single whole constant from 128 to 255 the constant SHALL be the byte it stands for, sign-extended like the byte; the constant may be a literal, a named constant, the value of a constant expression (`$80+$10`) or a whole value written with a point (`144.0`, `143.5+0.5`, `72*2.0`, `1.44E2`); the Byte value is a variable, array element, field, function value or `Peek.b` (not `a+0` or `-a`), and what surrounds the comparison (an assignment to a Long, Quick or Float, an `If`, a parameter) does not change it. Every other Byte context (`a.b=200`, arithmetic, `Case`) and the ordering comparisons SHALL keep the constant (an intended deviation from the original, kind F, #978).

#### Scenario: A literal and a folded value
- **WHEN** a program executes `If a=$90 Then NPrint "a"`, `If a=$80+$10 Then NPrint "b"` and `If $90=a Then NPrint "c"` with `a.b=$90`
- **THEN** it prints a, b and c (the original: nothing for the first and the third)

#### Scenario: A whole constant written with a point
- **WHEN** a program executes `If a=144.0 Then NPrint "f"`, `If 72*2.0=a Then NPrint "g"` and `If a=144.5 Then NPrint "h"` with `a.b=$90`
- **THEN** it prints f and g, not h (the original: nothing)

#### Scenario: Not equal and the ordering comparisons
- **WHEN** a program executes `If a<>$80+$10 Then NPrint "d"` and `If a<200 Then NPrint "e"` with `a.b=$90`
- **THEN** it prints e only

#### Scenario: Another Byte context
- **WHEN** a program evaluates `x.w=a+($80+$10)` with `a.b=$90`
- **THEN** x is -112+144 = 32: the constant keeps its value 144 in arithmetic

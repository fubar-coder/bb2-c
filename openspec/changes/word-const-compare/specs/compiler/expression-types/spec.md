## ADDED Requirements

### Requirement: A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for
In an equality comparison (`=`, `<>`) of one Word element (a variable, array element, field, function value or `Peek.w`) and one whole constant from 32768 to 65535 (a literal, named constant, constant expression or whole value with a point, by its value, also beyond the Quick range), the constant SHALL be the word it stands for, sign-extended, and the comparison SHALL be the comparison with that whole constant, not a Float comparison (the user: "Welchen Typen hat denn \"w\"? Falls Word, würde ich das genauso betrachten wie `If w=36864`, bzw. `If w=-28672`."). Arithmetic, assignments, the ordering comparisons (these compare the whole value, `w<36864`, without the word) and a Byte value SHALL keep the constant (kind F, #1298). The whole value with a point is the rule of the requirement "A constant with a point is read by its operands" (modified below), not an exception to it; "Comparisons compare the full value" is unchanged.

#### Scenario: A literal, a named constant and a folded value
- **WHEN** a program with `#k=$9000` executes `If w=$9000 Then NPrint "a"`, `If $9000=w Then NPrint "b"`, `If w=#k Then NPrint "c"` and `If w=$8000+$1000 Then NPrint "d"` with `w.w=$9000`
- **THEN** it prints a, b, c and d (the original, expected from its code: nothing)

#### Scenario: A whole constant written with a point
- **WHEN** a program executes `If w=36864.0 Then NPrint "e"`, `If w<>36864.0 Then NPrint "g"`, `If w=3.6864E4 Then NPrint "h"` and `If w=36864.5 Then NPrint "f"` with `w.w=$9000`
- **THEN** it prints e and h, not g and not f (the original: g only; `w=36864.0` behaves as `w=36864` and `w=-28672`); `w<40000.0` and `w<36864.0` are true for every word (the whole value, as `w<40000` and `w<36864`)

#### Scenario: Not equal and the ordering comparisons
- **WHEN** a program executes `If w<>$9000 Then NPrint "g"`, `If w<40000 Then NPrint "h"` and `If w<36864.0 Then NPrint "j"` with `w.w=$9000`
- **THEN** it prints h and j only: -28672 is less than 40000 and than 36864; the ordering comparisons are mathematical with the whole value, not the bit pattern, and the one with a point is not a Float comparison

#### Scenario: The surroundings and the element forms
- **WHEN** a program evaluates `r.l=(w=$9000)`, `rq.q=(w=$9000)`, `rf.f=($9000=w)` with `w.w=$9000`, and `(a(2)=$9000)`, `(t\x=$9000)`, `(fw{}=$9000)` and `(Peek.w(adr)=$9000)` with a Word array element, a Word field, a Word function value and a word in memory, each holding $9000
- **THEN** each comparison is -1

#### Scenario: Another Word context
- **WHEN** a program evaluates `x.l=w+$9000` with `w.w=$9000`
- **THEN** x is -28672+36864 = 8192: the constant keeps its value 36864 in arithmetic

#### Scenario: A Byte value and a Long value
- **WHEN** a program evaluates `r.l=(a=$FF90)` with `a.b=$90` and `r2.l=(l=$90000000)` with `l.l=$90000000`
- **THEN** r is 0 (the Byte rule takes only 128 to 255; the constant 65424 keeps its value) and r2 is -1 (the constant is the Long of its bit pattern), both as before

### Requirement: A Case constant under a Byte or Word Select is the byte or word it stands for
In a `Case` of a `Select` of a Byte value whose Case is a whole constant from 128 to 255, and of a Word value whose Case is a whole constant from 32768 to 65535 (a literal, a named constant, the value of a constant expression or a whole value written with a point, also beyond the Quick range), the constant SHALL be the byte or word it stands for, sign-extended like the Select's value, so that it matches as in blitz2 1.95 and 2.10 (each Case converted to the Select's type; #1302, a regression of the port from the fix of #1238). Every other Case SHALL stay compared exactly (#1238): `Case $FF90` under a Byte, a Case with a fraction (`144.5`, `36864.5`), `Case 65536` under a Word and a Long, Quick or Float Case.

#### Scenario: A Case under a Byte Select
- **WHEN** a program executes `Select a`, `Case $90 : NPrint "i"` with `a.b=$90`, and the same with `Case 200` and `b.b=200`, `Case $80+$10`, `Case 144.0`, and `Select b`, `Case 255`, `Case -1` with `b.b=-1`
- **THEN** each prints its match (the first Case that holds: 255 matches `b=-1` before `Case -1`), as the originals

#### Scenario: A Case under a Word Select
- **WHEN** a program executes `Select w`, `Case $9000 : NPrint "m"` with `w.w=$9000`, and the same with `Case 36864`, a named constant, `Case $8000+$1000` and `Case 36864.0`
- **THEN** each prints m

#### Scenario: The Cases that stay exact
- **WHEN** a program executes `Select a`, `Case $FF90`, `Case 144.5 ... Default` with `a.b=$90`, and `Select w`, `Case 36864.5`, `Case 65536 ... Default` with `w.w=$9000` and with `w.w=0`
- **THEN** it takes `Default` each time (the originals match them: #1238's fix of the original bug stays)

#### Scenario: A Case that matched before
- **WHEN** a program executes `Select a`, `Case -112` with `a.b=$90`, `Select w`, `Case -28672` with `w.w=$9000` and `Case 5` under a Byte `c.b=5`
- **THEN** each matches, as before

## MODIFIED Requirements

### Requirement: A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for
In an equality comparison (`=`, `<>`) of a single Byte value and a single whole constant from 128 to 255 the constant SHALL be the byte it stands for, sign-extended like the byte; the constant may be a literal, a named constant, the value of a constant expression (`$80+$10`) or a whole value written with a point (`144.0`, `143.5+0.5`, `72*2.0`, `1.44E2`); the Byte value is a variable, array element, field, function value or `Peek.b` (not `a+0` or `-a`), and what surrounds the comparison (an assignment to a Long, Quick or Float, an `If`, a parameter) does not change it. Every other Byte context (`a.b=200`, arithmetic) and the ordering comparisons SHALL keep the constant (an intended deviation from the original, kind F, #978); the `Case` of a `Select` is the requirement "A Case constant under a Byte or Word Select is the byte or word it stands for".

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

### Requirement: A constant with a point is read by its operands
A constant with a point or an exponent SHALL be read by its operands. Beside a whole operand (a Byte, Word or Long value) in a comparison (`=`, `<>`, `<`, `>`, `<=`, `>=`, and the `Case` of a `Select`), a constant whose value is whole and fits a Long SHALL be the whole constant of that value (`w=36864.0` compares as `w=36864`, `3.6864E4` as `36864`); `=`, `<>` and `Case` then take the bit pattern of a Byte or Word value as the requirements "A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for" and "A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for" say, and `<`, `>`, `<=` and `>=` stay mathematical, comparing the value without a Float (`w<36864.0` is true for every word, as `w<36864`). Everywhere else (arithmetic, assignments, a Quick or Float operand, a constant that is not whole) a constant with a point SHALL never be whole: it SHALL be a Quick when its value is exact in 16.16 or when a Quick is the other operand of the same operator, also with a unary minus before the constant; else the Float of the written value. Read as a Quick, it SHALL be its written value read from its digits, the magnitude cut down to 1/65536, a minus before it an operator (the original cuts its FFP value: kind F, #1250).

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

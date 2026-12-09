## ADDED Requirements

### Requirement: A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for
In an equality comparison (`=`, `<>`) of one Word element (a variable, array element, field, function value or `Peek.w`) and one whole constant from 32768 to 65535 (a literal, named constant, constant expression or whole value with a point, by its value, also beyond the Quick range), the constant SHALL be the word it stands for, sign-extended, and the comparison SHALL be the comparison with that whole constant, not a Float comparison (the user: "Welchen Typen hat denn \"w\"? Falls Word, würde ich das genauso betrachten wie `If w=36864`, bzw. `If w=-28672`."). Arithmetic, assignments, the ordering comparisons and a Byte value SHALL keep the constant (kind F, #1298). This is an exception beside the requirements "A constant with a point is read by its operands" and "Comparisons compare the full value", as #978's is.

#### Scenario: A literal, a named constant and a folded value
- **WHEN** a program with `#k=$9000` executes `If w=$9000 Then NPrint "a"`, `If $9000=w Then NPrint "b"`, `If w=#k Then NPrint "c"` and `If w=$8000+$1000 Then NPrint "d"` with `w.w=$9000`
- **THEN** it prints a, b, c and d (the original, expected from its code: nothing)

#### Scenario: A whole constant written with a point
- **WHEN** a program executes `If w=36864.0 Then NPrint "e"`, `If w<>36864.0 Then NPrint "g"`, `If w=3.6864E4 Then NPrint "h"` and `If w=36864.5 Then NPrint "f"` with `w.w=$9000`
- **THEN** it prints e and h, not g and not f (the original: g only; `w=36864.0` behaves as `w=36864` and `w=-28672`); `w<40000.0` stays true

#### Scenario: Not equal and the ordering comparisons
- **WHEN** a program executes `If w<>$9000 Then NPrint "g"` and `If w<40000 Then NPrint "h"` with `w.w=$9000`
- **THEN** it prints h only: -28672 is less than 40000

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

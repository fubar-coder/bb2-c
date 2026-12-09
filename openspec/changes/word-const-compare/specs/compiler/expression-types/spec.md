## ADDED Requirements

### Requirement: A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for
In an equality comparison (`=`, `<>`) of one Word element (a variable, array element, field, function value or `Peek.w`) and one whole constant from 32768 to 65535 (a literal, named constant, constant expression or whole value with a point) the constant SHALL be the word it stands for, sign-extended like the Word, whatever surrounds the comparison. Other Word contexts, the ordering comparisons and a Byte value SHALL keep the constant (kind F, #1298).

#### Scenario: A literal, a named constant and a folded value
- **WHEN** a program with `#k=$9000` executes `If w=$9000 Then NPrint "a"`, `If $9000=w Then NPrint "b"`, `If w=#k Then NPrint "c"` and `If w=$8000+$1000 Then NPrint "d"` with `w.w=$9000`
- **THEN** it prints a, b, c and d (the original, expected from its code: nothing)

#### Scenario: A whole constant written with a point
- **WHEN** a program executes `If w=36864.0 Then NPrint "e"` and `If w=36864.5 Then NPrint "f"` with `w.w=$9000`
- **THEN** it prints e, not f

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

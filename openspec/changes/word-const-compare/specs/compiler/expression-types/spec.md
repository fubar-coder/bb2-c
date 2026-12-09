## ADDED Requirements

### Requirement: A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for
In an equality comparison (`=`, `<>`) of one Word element (a variable, array element, field, function value or `Peek.w`) and one whole constant from 32768 to 65535 (a literal, named constant, constant expression or whole value with a point, by its value), and in a `Case` of a Word `Select` with such a constant, the constant SHALL be the word it stands for, sign-extended. Arithmetic, assignments, the ordering comparisons and a Byte value SHALL keep the constant (kind F, #1298).

#### Scenario: A literal, a named constant and a folded value
- **WHEN** a program with `#k=$9000` executes `If w=$9000 Then NPrint "a"`, `If $9000=w Then NPrint "b"`, `If w=#k Then NPrint "c"` and `If w=$8000+$1000 Then NPrint "d"` with `w.w=$9000`
- **THEN** it prints a, b, c and d (the original, expected from its code: nothing)

#### Scenario: A whole constant written with a point
- **WHEN** a program executes `If w=36864.0 Then NPrint "e"` and `If w=36864.5 Then NPrint "f"` with `w.w=$9000`
- **THEN** it prints e, not f

#### Scenario: A Case of a Select
- **WHEN** a program executes `Select w`, `Case $9000 : NPrint "m"` with `w.w=$9000`, and `Select w`, `Case 36864.0 : NPrint "n"`, and `Select w`, `Case 36864.5 : NPrint "o"` `Default : NPrint "p"`
- **THEN** it prints m, n and p (the original, expected from its code: nothing for the first two); `Case 65536` does not match either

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

## MODIFIED Requirements

### Requirement: A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for
In an equality comparison (`=`, `<>`) of a single Byte value and a single whole constant from 128 to 255, and in a `Case` of a `Select` of a Byte value whose Case is such a constant, the constant SHALL be the byte it stands for, sign-extended like the byte; the constant may be a literal, a named constant, the value of a constant expression (`$80+$10`) or a whole value written with a point (`144.0`, `143.5+0.5`, `72*2.0`, `1.44E2`); the Byte value is a variable, array element, field, function value or `Peek.b` (not `a+0` or `-a`), and what surrounds the comparison (an assignment to a Long, Quick or Float, an `If`, a parameter) does not change it. Every other Byte context (`a.b=200`, arithmetic) and the ordering comparisons SHALL keep the constant (an intended deviation from the original, kind F, #978; the `Case` of a `Select` joins the rule by the extension of #1298).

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

#### Scenario: A Case of a Select
- **WHEN** a program executes `Select a`, `Case $90 : NPrint "i"` with `a.b=$90`, and `Select a`, `Case 144.0 : NPrint "j"`, and `Select a`, `Case 144.5 : NPrint "k"` `Default : NPrint "l"`
- **THEN** it prints i, j and l (the original: nothing for the first two); `Case $FF90` does not match either

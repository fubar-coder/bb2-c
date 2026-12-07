## MODIFIED Requirements

### Requirement: A constant expression gives the value of its variable form
Folding SHALL give for every operator, operand order and destination the value of the same expression with each constant replaced by a variable of the constant's type (a whole constant its smallest type, a constant with a point by the requirement "A constant with a point is read by its operands").

#### Scenario: Division (#1225)
- **WHEN** a program evaluates `x.l=1-1.25/3` and `y.l=1-q/3` with `q=1.25`
- **THEN** x and y are both 0

#### Scenario: Mod over a division (#1229)
- **WHEN** a program evaluates `x.l=(7/-3) Mod 3` and `y.l=100 Mod (7/3)`
- **THEN** x is 1 and y is 0, as with variables

#### Scenario: Shifts (#1233, the constant shift beside a Quick)
- **WHEN** a program executes `NPrint (-8 ASR 40)+qh` and `NPrint (bn ASR b40)+qh` with `qh=0.5`, `bn.b=-8`, `b40.b=40`
- **THEN** both print -.5

#### Scenario: A Float-class constant under a Quick destination
- **WHEN** a program evaluates `q1.q=0.1*3`, `q2.q=0.7*10` and `q3.q=1-32767.9999`, and the same expressions with `f.f=0.1`, `g.f=0.7`, `h.f=32767.9999` for the point constants and Byte or Word variables for the whole ones
- **THEN** q1 is $00004CCC, q2 is $00070000 and q3 is $80010000, and each equals its variable form (the originals: $4CCB, $6FFFE, $80010000)

#### Scenario: A Float-class product inside a Quick division
- **WHEN** a program evaluates `z.q=352/(260*0.05)`
- **THEN** z is $001B13B1, the value of its variable form (the originals: $001B1562)

#### Scenario: Float operations of constants
- **WHEN** a program evaluates `f.f=0.1*3*10` and `g.f=a*b*c` with `a.f=0.1`, `b.b=3`, `c.b=10`
- **THEN** f and g have the same FFP value

## ADDED Requirements

### Requirement: A Float fold does not depend on the mathffp the compiler runs with
A folded operation of Float class SHALL give the FFP value the Kickstart ROM's mathffp.library gives for the same operations in the same order, whichever mathffp.library the compiler finds when it runs; the compiler SHALL NOT call a library to fold a constant.

#### Scenario: The same executable on the host and on an Amiga
- **WHEN** a source with `f.f=0.1*3*10` and `g.f=1.0/3.0/7.0` is compiled once by the compiler on an Amiga with the ROM's mathffp and once under volamos with its built-in mathffp
- **THEN** both executables are byte-identical, and f and g hold the values the ROM's routines give for these operations in this order

### Requirement: A constant beyond the exact arithmetic is still folded
A constant expression of Float class whose exact value has more digits than the compiler's exact arithmetic holds (a product of several point constants, a literal from 2^60 on) SHALL be folded to one constant with the value of its variable form, without a library call at run time.

#### Scenario: Products of small point constants
- **WHEN** a program evaluates `f.f=0.1*0.1*0.1` and `g.f=0.001*0.001`, and `f2.f=a*a*a`, `g2.f=b*b` with `a.f=0.1`, `b.f=0.001`
- **THEN** f equals f2, g equals g2, and the code of the first two assignments is one move of a constant each

#### Scenario: A large literal in a sum
- **WHEN** a program evaluates `x.f=5000000000000000000.0+1`
- **THEN** x is the FFP value of the sum, written as one constant
